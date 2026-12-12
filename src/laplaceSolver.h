#ifndef LAPLACESOLVER_H
#define LAPLACESOLVER_H

#include "engine/hcSet.h"
#include "engine/hcImageFITS.h"

#include "src/grids.h"

#ifdef GUI
#include "src/sourceSurfShape.h"
#endif

#include <cstddef>
#include <vector>

class hcProgress;

/*!	\file
 * 	\brief the PFSS model's potential: Laplace's equation solved by finite differences on a spherical or elliptical
 * 	grid, on the GPU (cuda_laplaceSolver.cu) or the CPU
 *
 * 	Live: PFSSsolution owns a solver and computes with it; the magnetic mappings and the visualizations read its grid.
 * 	The plan, the report and the deferred findings' write-up (gpu-memory-and-downcast.pdf) are under
 * 	refactor/units/src/laplaceSolver/.
 */

/*!	\brief how far a solve has converged, estimated for a progress bar from the largest relative changes its checks
 * 	measured
 *
 * 	The change falls roughly exponentially with the sweeps, but scattered over two decades from check to check - it
 * 	is a maximum over the grid, and relative to potentials that pass through zero. So the estimate takes the median of
 * 	the last nine checks on a logarithmic scale, and the share of the way it has gone from the first nine checks'
 * 	median to the end. The end is not the threshold itself: the solve stops at the first check below it, which the
 * 	scatter reaches while the median is still about 2.5 times above. Measured on one solve - SOHO/MDI's map of
 * 	Carrington rotation 2066 on the 35 x 87 x 175 grid, 17 500 sweeps - the estimate stays within a tenth of the share
 * 	of the sweeps done. An estimate: the bar may stand still for a while, and the solve may end before it is full.
 */
class ConvergenceEstimate{
public:

	static constexpr std::size_t window = 9;	/*!< \brief the checks the median is taken over						*/

	/*!	\brief an estimate for a solve that is converged below a threshold
	 * 	\param	convergedBelow	the threshold: the largest relative change of a converged solution
	 */
	explicit ConvergenceEstimate(hcFloat convergedBelow);

	/*!	\brief takes a check's change
	 * 	\param	change	the largest relative change the check measured; one that is not positive and finite is left out
	 * 	\return	the share of the way, 0 to 1: 0 until nine checks are in, 1 for a change below the threshold
	 */
	double add(hcFloat change);

private:

	double logEnd = 0.0;					// the median's logarithm at which the solve is expected to end
	double logThreshold = 0.0;
	double logStart = 0.0;					// the first window's median, once \c started
	bool started = false;
	std::vector<double> logChanges;			// the last \c window changes' logarithms, oldest first
};

/*!	\brief a solver of the PFSS model's potential on the grid it owns
 *
 * 	**The scheme.** Jacobi sweeps of the grid's finite-difference stencil (SphericalGrid::iterateElliptic_gridPoint):
 * 	each inner point's next potential from its 18 neighbours, all points from the same sweep's values. The
 * 	photosphere's field fixes the lower shell after every sweep - the line-of-sight field taken as radial,
 * 	B_r = B_l / sin(theta), and psi_0 from psi_1, psi_2 and B_r by a one-sided second-order difference; the source
 * 	surface keeps psi = 0. Every 100 sweeps the largest relative change is compared with the threshold. Distances in
 * 	solar radii (the build's RSCALE): psi in the boundary's unit times r_sol, B = -grad psi in the boundary's unit.
 *
 * 	**GPU and CPU.** A build with CUDA solves on the GPU; the CPU solver, the same scheme, is public beside it. They
 * 	agree to 1E-12. The GPU's kernels read a byte copy of this object on the device (pushToDevice()), the grid through
 * 	its pointer.
 *
 * 	**Ownership.** The solver owns its grid - a raw pointer, because the device copy carries it (a unique_ptr is part
 * 	of LS2's solution) - and its device allocations. Not copied: the grid is not (LS1); moved, the other left without
 * 	grid and device state. Public data. Not thread-safe; the CPU sweep runs NUMTHREADS threads of its own.
 *
 * 	**Deferred** (gpu-memory-and-downcast.pdf): every GPU solve leaks its device copy and the boundary's host copy, and
 * 	copies 8 bytes from a 4-byte variable (LS2); the CPU lower boundary downcasts every grid to EllipticalGrid (LS3).
 */
class LaplaceSolver {
public:
	SphericalGrid *grid = nullptr;		/*!< \brief the grid, owned: an EllipticalGrid for an ellipticity other than 1; null before init()	*/
    bool solutionComputed = false;		/*!< \brief whether a solve finished: psi and B on the grid are its					*/

    LaplaceSolver() = default;			/*!< \brief no grid, no solution													*/
    LaplaceSolver(const LaplaceSolver &solver) = delete;			/*!< \brief not copied: the grid is not (LS1)		*/

    /*!	\brief takes another solver's grid, solution and device state over, leaving it without them
     * 	\param	other	the solver
     */
    LaplaceSolver(LaplaceSolver &&other) noexcept;

    ~LaplaceSolver();					/*!< \brief frees the grid and what is on the device; a CUDA error is reported, never thrown (LS4)	*/

    LaplaceSolver &operator=(const LaplaceSolver &other) = delete;	/*!< \brief not copied (LS1)							*/

    /*!	\brief frees this solver's grid and device state, then takes the other's over
     * 	\param	other	the solver, left without them
     * 	\return	this solver
     */
    LaplaceSolver &operator=(LaplaceSolver &&other) noexcept;

    /*!	\brief a new grid, the old one freed: numR shells from the photosphere to the source surface, the latitudes and
     * 	longitudes the grid's own for that many shells; no solution
     * 	\param	sinLatGrid	whether the latitudes are spaced equally in their sine
     * 	\param	maxSinLat	the sine of the highest latitude, north and south
     * 	\param	r_ss		the source surface's radius, in m
     * 	\param	numR		the shells
     * 	\param	ell			the source surface's ellipticity: 1 a sphere, 0 refused (reported, no grid)
     * 	\return	whether the grid was built
     */
    bool init(bool sinLatGrid, hcFloat maxSinLat, hcFloat r_ss, uint numR, hcFloat ell);

    /*!	\brief parked (SPHERICUNITVEC, off in the Makefile): a sweep in spherical unit vectors, temp copied to psi
     * 	\return	true - it never checked for NaN
     */
    [[nodiscard]] bool iterateSpheric();

    /*!	\brief one sweep's next potentials into temp, on NUMTHREADS threads, each over a range of grid points
     * 	\return	whether every one came out finite
     */
    [[nodiscard]] bool iterateElliptic_MT();

    /*!	\brief one sweep's next potentials into temp, on this thread; the same values as iterateElliptic_MT()'s
     * 	\return	whether every one came out finite
     */
    [[nodiscard]] bool iterateElliptic_ST();

    /*!	\brief one sweep (on threads when NUMTHREADS > 1), then temp copied to the inner shells' psi
     * 	\return	whether every potential came out finite; if not, psi is left as it was
     */
    [[nodiscard]] bool iterateElliptic();

    /*!	\brief one sweep of the CPU solver: the spheric one with SPHERICUNITVEC on a spherical grid, else iterateElliptic()
     * 	\return	whether every potential came out finite
     */
    [[nodiscard]] bool iterate_CPU();

    /*!	\brief solves for the potential and the field on the GPU (a build with CUDA) or the CPU: at most 10^6 sweeps,
     * 	until the largest relative change is below 1E-2; reports the time taken
     * 	\param	photBoundary	the photosphere's line-of-sight field, numPhi x numTheta pixels, the first row the
     * 							southernmost latitude
     * 	\param	progress		told how far the solve has converged, every 100 sweeps, and asked before every sweep
     * 							whether to stop; none: not reported, not stopped
     * 	\return	the sweeps done, or -1 for a failed or a stopped solve - no solution then
     */
    int computeSolution(hcImageFITS &photBoundary, hcProgress *progress = nullptr);

    /*!	\brief tells a progress how far a solve is: the estimate's share with the check's change added, and a line
     * 	with the sweep and the changes
     * 	\param	progress	whom to tell; none: nothing, the estimate left as it is
     * 	\param	estimate	the solve's estimate, which takes the change
     * 	\param	sweep		the sweeps done
     * 	\param	change		the largest relative change the check measured
     * 	\param	threshold	the change of a converged solution
     */
    static void reportConvergence(hcProgress *progress, ConvergenceEstimate &estimate, uint sweep, hcFloat change,
    							  hcFloat threshold);

    /*!	\brief solves on the CPU: sweeps until the largest relative change, checked every 100, is below the threshold,
     * 	then B from psi
     * 	\param	maxNumIterations	the sweeps at most
     * 	\param	threshold			the largest relative change of a converged solution
     * 	\param	photBoundary		the photosphere's line-of-sight field, as computeSolution() takes it
     * 	\param	progress			as computeSolution() takes it
     * 	\return	the sweeps done; -1 when a sweep came out NaN or infinite, reported, or the solve was stopped: no
     * 			solution
     */
    int computeSolution_CPU(uint maxNumIterations, hcFloat threshold, hcImageFITS &photBoundary,
    						hcProgress *progress = nullptr);

#ifdef CUDA
    LaplaceSolver *d_solver = nullptr;		/*!< \brief the solver's byte copy on the device, the kernels' argument; never freed (LS2)	*/
    SphericalGrid *d_grid = nullptr;		/*!< \brief parked: never set - the kernels reach the grid through d_solver's grid		*/
    hcFloat *d_image = nullptr;				/*!< \brief the boundary on the device, numPhi x numTheta, row by row from the south	*/
    int *d_surfaceShapeLookup = nullptr;	/*!< \brief parked: a source surface's shape on the device, never allocated				*/
    bool onDevice = false;					/*!< \brief parked: set by pushToDevice(), cleared by clear_GPU(), read by nothing		*/

    void clear_GPU();		/*!< \brief frees the boundary and the grid's copy on the device; a failure reported, not thrown (LS4); d_solver stays (LS2)	*/

    /*!	\brief the device state for a solve: the solver's byte copy, the boundary, the grid's device copy, the copy's
     * 	pointers set to them; what was on the device freed first
     * 	\param	photBoundary	the photosphere's line-of-sight field, as computeSolution() takes it
     * 	\return	true; a CUDA error is thrown by the check at its end (cuda_interface)
     */
    [[nodiscard]] bool pushToDevice(hcImageFITS &photBoundary);

    /*!	\brief solves on the GPU, as computeSolution_CPU() on the CPU; the grid pulled back, B computed on the host, the
     * 	device state freed
     * 	\param	maxNumIterations	the sweeps at most
     * 	\param	errorThreshold		the largest relative change of a converged solution
     * 	\param	photBoundary		the photosphere's line-of-sight field, as computeSolution() takes it
     * 	\param	verbose				unused: a build with VERBOSE prints the progress
     * 	\param	progress			as computeSolution() takes it
     * 	\return	the sweeps done; -1 if pushToDevice() said false - it throws instead - or the solve was stopped, the
     * 			device state freed: no solution
     */
    int computeSolution_GPU(uint maxNumIterations, float errorThreshold, hcImageFITS &photBoundary, bool verbose=false,
    						hcProgress *progress = nullptr);

    void computeLowerBoundaryPsi_GPU();	/*!< \brief the lower shell's psi from the boundary on the device, as the CPU's		*/
    void iterate_GPU();					/*!< \brief one sweep on the device, then temp copied to psi below the source surface	*/
#endif

    void dump() const;					/*!< \brief prints whether it is solved and its grid - or that it has none - to stdout	*/

private:

    void clear();						/*!< \brief frees the device state and the grid							*/
    void clear_CPU();					/*!< \brief frees the grid; no solution									*/

    /*!	\brief the lower shell's psi from the boundary
     * 	\param	boundary	the photosphere's line-of-sight field, as computeSolution() takes it
     */
    void computeLowerBoundary_CPU(hcImageFITS &boundary);

    /*!	\brief the largest relative change of the last sweep, above the photosphere
     * 	\return	it
     */
    [[nodiscard]] hcFloat getMaxIncrement() const;
};

#endif // LAPLACESOLVER_H
