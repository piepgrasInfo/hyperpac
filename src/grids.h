#ifndef GRIDS_H
#define GRIDS_H

/*!	\file
 * 	\brief the PFSS solver's grid: shells, latitudes and longitudes between the photosphere and the source surface
 *
 * 	SphericalGrid holds the points the Laplace solver (src/laplaceSolver.h) iterates on and the field it computes
 * 	there; EllipticalGrid (src/ellipticalGrid.h) is the same in elliptical coordinates. The solver iterates on the
 * 	host or, through the grid's device copy (src/cuda_grids.cu), in src/cuda_laplaceSolver.cu's kernels. The PFSS
 * 	solutions write a grid to a file and read it back (src/pfssSolution.cpp). The unit's plan and report, for this
 * 	pair, ellipticalGrid and cuda_grids, are under refactor/units/src/grids/.
 */

#include "engine/hcHostDevice.h"
#include "engine/math/hcVec.h"
#include "engine/math/hcMatrix.h"

#include <array>
#include <cstdio>
#include <string>
#include <vector>

class PFSSsolution_SHC;

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Spherical Grid - declaration
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

/*! \brief the grid of a potential-field source-surface solution, in spherical coordinates (r, theta, phi)
 *
 * 	**Points.** numR shells from lowerR (the photosphere) to upperR (the source surface), each spacing
 * 	geometricFactor times the one below; numTheta latitudes spaced evenly in sin(latitude), from maxSinLat in the
 * 	north to minSinLat in the south, whatever sinLatGrid says; numPhi longitudes from 0, 2 pi / numPhi apart. Point
 * 	(i, j, k) - shell, latitude, longitude - is at index k numR numTheta + j numR + i (getIndex()). Metres and radians;
 * 	the metric is in solar radii (the build's RSCALE).
 *
 * 	**Per point:** its position, the field B, the potential psi the solver solves for, its next value temp and the
 * 	relative change relError; the metric g, its inverse h, p = h sqrt(det g) and p's derivatives; and the solver's
 * 	stencil, s_ijk and the factors of the point's 18 neighbours: s_ijk psi_ijk + the sum of each factor times its
 * 	neighbour's psi is zero for a solution of Laplace's equation (laplaceSolver.cpp, iterateElliptic_gridPoint()).
 *
 * 	**Ownership.** The grid owns its arrays, in three blocks. The public pointers are views into them: null when
 * 	the grid is empty, valid until the next init() or the grid's end. They are public because the kernels and the
 * 	solver, field lines, maps and instruments index them; a const grid does not make them const.
 *
 * 	**The device copy** (pushToGPU()): the object, its views bound to the device's blocks, then the blocks, in the
 * 	host's layout. The solver's kernels take it as a SphericalGrid and call only the device-callable members;
 * 	pullFromGPU() takes back what they change.
 *
 * 	**Lifetime.** Polymorphic: the solver chooses SphericalGrid or EllipticalGrid, then builds it with init(). Neither
 * 	copied nor moved - a grid of 35 shells holds hundreds of MB, and the solver, its device copy and the field lines
 * 	hold its address. Not synchronised: the solver's threads write distinct points.
 */
class SphericalGrid {
public:

	uint sizeofFloat = 0;		/*!< \brief bytes per float of the positions and fields: sizeof(hcFloat), or what importEntireGrid() read (4 or 8); 0 when empty	*/

    uint numR = 0;              /*!< \brief the shells													*/
    uint numTheta = 0;          /*!< \brief the latitudes												*/
    uint numPhi = 0;            /*!< \brief the longitudes												*/

    uint numGridPoints = 0;     /*!< \brief numR numTheta numPhi										*/

    bool sinLatGrid = false;    /*!< \brief stored for the solution: whether its latitudes are spaced in sin(latitude); init() spaces them so either way	*/
    hcFloat maxSinLat = 0.0;	/*!< \brief sin(latitude) of the first, northernmost latitude			*/
    hcFloat minSinLat = 0.0;	/*!< \brief sin(latitude) of the last, southernmost latitude				*/

    hcFloat lowerR = 0.0;		/*!< \brief the lowest shell's radius, the photosphere, m				*/
    hcFloat upperR = 0.0;		/*!< \brief the uppermost shell's radius, the source surface, m			*/
    hcFloat geometricFactor = 1.0;	/*!< \brief each radial spacing over the one below it					*/

    SphericalGrid() = default;										/*!< \brief an empty grid: no points, nothing on the device	*/
    SphericalGrid(const SphericalGrid &other) = delete;				/*!< \brief not copied: hundreds of MB						*/
    SphericalGrid(SphericalGrid &&other) = delete;					/*!< \brief not moved: the solver and kernels hold its address	*/
    SphericalGrid &operator=(const SphericalGrid &other) = delete;	/*!< \brief not copied										*/
    SphericalGrid &operator=(SphericalGrid &&other) = delete;		/*!< \brief not moved										*/
    virtual ~SphericalGrid();										/*!< \brief frees the arrays and the device copy, reporting a failure	*/

    /*!	\brief builds the grid anew, its dimensions from getOptimalGridParameters(); drops the device copy
     * 	\param	sinLatSpacing	stored as sinLatGrid
     * 	\param	maxSinLatitude	sin(latitude) of the first latitude
     * 	\param	minSinLatitude	sin(latitude) of the last latitude
     * 	\param	innerR			the lowest shell's radius, m
     * 	\param	outerR			the uppermost shell's radius, m
     * 	\param	shells			the shells: three or more, for the radial differences
     * 	\param	ellipticity		an EllipticalGrid's parameter; a spherical grid has none
     * 	\return	false, reported and the grid left empty, when it cannot be built
     */
    [[nodiscard]] virtual bool init(bool sinLatSpacing, hcFloat maxSinLatitude, hcFloat minSinLatitude,
            		  hcFloat innerR, hcFloat outerR, uint shells, hcFloat ellipticity = 1.0);

    /*!	\brief the latitudes, longitudes and radial factor that make the spacings alike in each direction
     * 	\param	shells	the shells
     * 	\param	innerR	the lowest shell's radius
     * 	\param	outerR	the uppermost shell's radius
     * 	\param	factor	(out) the first step of 1e-6 above 1 at which factor^(shells - 2) reaches outerR / innerR: the
     * 					spacing over the radius alike at both ends
     * 	\param	numT	(out) the latitudes: 2.5 shells; with \p high, the latitude spacing at innerR equals the first
     * 					shell's spacing over innerR
     * 	\param	numP	(out) the longitudes: 5 shells; with \p high, 2 numT
     * 	\param	high	the second rule, finer at the photosphere
     */
    static void getOptimalGridParameters(uint shells, hcFloat innerR, hcFloat outerR, hcFloat &factor, uint &numT, uint &numP, bool high=false);

    void clearValues();		/*!< \brief psi, relError and temp zero; the positions, fields and metric stay			*/

#ifdef CUDA

    SphericalGrid *d_memStruct = nullptr;	/*!< \brief the device copy - the object, then its blocks - or nullptr; the solver's device copy points at it	*/

    bool onDevice = false;		/*!< \brief whether the device copy holds the grid						*/

    void clear_GPU();			/*!< \brief frees the device copy; a failure is reported, never thrown	*/

    /*!	\brief copies the grid to a new device copy, freeing the one before
     * 	\return	false for an empty grid, reported
     * 	\throws	std::runtime_error when CUDA fails (checkCUDAerror())
     */
    bool pushToGPU();

    /*!	\brief takes back what a kernel changes - pos, B, psi, relError, temp - into this grid, as it is
     * 	\return	false when nothing is on the device
     * 	\throws	std::runtime_error when CUDA fails
     */
    bool pullFromGPU();

    void extract_relError();	/*!< \brief takes back relError only; reported when nothing is on the device; throws as pullFromGPU()	*/

#endif

    /*!	\brief psi becomes |psi - other's psi|, point by point
     * 	\param	other	a grid of the same dimensions, unchanged; another's is reported and nothing changes
     */
    void diff(const SphericalGrid &other);

    /*!	\brief the largest distance between radial neighbours
     * 	\param	index	(out) a point of it
     * 	\return	the distance, m, cartesian; 0 for an empty grid
     */
    [[nodiscard]] hcFloat maxSpacingR(uint &index) const;

    /*!	\brief the largest distance between neighbouring latitudes
     * 	\param	index	(out) a point of it
     * 	\return	the distance, m, cartesian
     */
    [[nodiscard]] hcFloat maxSpacingTheta(uint &index) const;

    /*!	\brief the largest distance between neighbouring longitudes, around the circle
     * 	\param	index	(out) a point of it
     * 	\return	the distance, m, cartesian
     */
    [[nodiscard]] hcFloat maxSpacingPhi(uint &index) const;

    /*!	\brief whether it is an EllipticalGrid
     * 	\return	false; an EllipticalGrid's true	*/
    [[nodiscard]] virtual bool isElliptical() const;

    /*!	\brief a point's position
     * 	\param	index			the point
     * 	\param	ellipticCoords	an EllipticalGrid's choice of coordinates; a spherical grid's are spherical
     * 	\return	(r, theta, phi); the zero vector, reported, out of range
     */
    [[nodiscard]] virtual Vec3D getPos(uint index, bool ellipticCoords) const;

    /*!	\brief a point's field
     * 	\param	index			the point
     * 	\param	ellipticCoords	an EllipticalGrid's choice of basis
     * 	\return	the field in the grid's basis; the zero vector, reported, out of range
     */
	[[nodiscard]] virtual Vec3D getB(uint index, bool ellipticCoords = false) const;

    /*!	\brief sets a point's field
     * 	\param	index			the point; out of range is reported
     * 	\param	value			the field
     * 	\param	ellipticCoords	an EllipticalGrid's choice of basis
     */
	virtual void setB(uint index, const Vec3D &value, bool ellipticCoords = false);

    /*!	\brief prints index, (i, j, k), the position and its cartesian one, point by point, to stdout
     * 	\param	fixed			0 every point; only the first shell (1), latitude (2), longitude (3), or the last shell (4)
     * 	\param	ellipticCoords	unused: the positions as stored
     */
	virtual void dumpCoords(uint fixed = 0, bool ellipticCoords = false) const;

    /*!	\brief one step of the solver at a point: temp from its neighbours by the stencil, relError the change
     * 	\param	i	the shell
     * 	\param	j	the latitude
     * 	\param	k	the longitude
     * 	\return	false when temp came out NaN or infinite - the solve fails (it called exit(1))
     * 	\note	Defined with the solver, in src/laplaceSolver.cpp.
     */
	[[nodiscard]] bool iterateElliptic_gridPoint(uint i, uint j, uint k);

	/*!	\brief a point's potential; device-callable
	 * 	\param	index	the point
	 * 	\return	psi there; 0 out of range, reported on stdout
	 */
	[[nodiscard]] HC_HOST_DEVICE hcFloat getPsi(uint index) const;

	/*!	\brief sets a point's potential; device-callable
	 * 	\param	index	the point; out of range is reported on stdout
	 * 	\param	value	the potential
	 */
	HC_HOST_DEVICE void setPsi(uint index, hcFloat value);

	/*!	\brief sets a point's relative change; device-callable
	 * 	\param	index	the point; out of range is reported on stdout
	 * 	\param	value	the change
	 */
	HC_HOST_DEVICE void setRelError(uint index, hcFloat value);

	/*!	\brief a point's next potential; device-callable
	 * 	\param	index	the point
	 * 	\return	temp there; 0 out of range, reported on stdout
	 */
	[[nodiscard]] HC_HOST_DEVICE hcFloat getTemp(uint index) const;

	/*!	\brief sets a point's next potential; device-callable
	 * 	\param	index	the point; out of range is reported on stdout
	 * 	\param	value	the potential
	 */
	HC_HOST_DEVICE void setTemp(uint index, hcFloat value);

	/*!	\brief a point's relative change
	 * 	\param	index	the point
	 * 	\return	relError there; 0 out of range, reported
	 */
    [[nodiscard]] hcFloat getRelError(uint index) const;

	/*!	\brief the potential; device-callable
	 * 	\return	psi, the view	*/
	[[nodiscard]] HC_HOST_DEVICE hcFloat* getPsiArray() const;
	/*!	\brief the relative changes
	 * 	\return	relError, the view	*/
	[[nodiscard]] hcFloat* getRelErrorArray() const;
	/*!	\brief the positions; device-callable
	 * 	\return	pos, the view	*/
	[[nodiscard]] HC_HOST_DEVICE Vec3D* getPosArray() const;
	/*!	\brief the fields
	 * 	\return	B, the view	*/
    [[nodiscard]] Vec3D* getBArray() const;
	/*!	\brief the next potentials
	 * 	\return	temp, the view	*/
    [[nodiscard]] hcFloat* getTempArray() const;

    PFSSsolution_SHC *harmSolution = nullptr;
    	/*!< \brief a spherical-harmonic solution whose field getInterpolatedB() returns instead, when set; not owned, it must outlive its use	*/

    /*!	\brief the step for following the field through the grid: a tenth of the first radial spacing
     * 	\return	the step, m
     */
    [[nodiscard]] HC_HOST_DEVICE HC_FORCEINLINE float getStepSize() const;

    /*!	\brief a point's index, k numR numTheta + j numR + i; device-callable
     * 	\param	i	the shell
     * 	\param	j	the latitude
     * 	\param	k	the longitude
     * 	\return	the index; out of range it is reported on stdout and returned as computed
     */
    [[nodiscard]] HC_HOST_DEVICE inline uint getIndex(uint i, uint j, uint k) const;

    /*!	\brief the next longitude's point, around the circle
     * 	\param	ind	the point
     * 	\return	its index
     */
    [[nodiscard]] uint getIndexPhiPlus(uint ind) const;

    /*!	\brief the shell, latitude and longitude of a point; the inverse of getIndex(); device-callable
     * 	\param	ind	the point
     * 	\param	i	(out) the shell
     * 	\param	j	(out) the latitude
     * 	\param	k	(out) the longitude
     */
    HC_HOST_DEVICE HC_FORCEINLINE void getIndicesFromIndex(uint ind, uint &i, uint  &j, uint &k) const;

    /*!	\brief prints a point's index, shell, latitude and longitude to stdout
     * 	\param	ind	the point
     */
    void printGridIndicesFromIndex(uint ind) const;

    /*!	\brief declared, defined nowhere: kept as decided (the solver computes the boundary on the device)
     * 	\param	image	the photospheric field
     */
    void computeLowerBoundaryPsi(float *image);

    /*!	\brief the eight points around a position
     * 	\param	position	(in/out) the position in the grid's computational coordinates; phi taken into [0, 2 pi), theta
     * 					beyond a pole reflected over it
     * 	\param	indices	(out) the points (m: the shell, latitude or longitude below, p: above): 0 (rm, tm, pm),
     * 					1 (rp, tm, pm), 2 (rm, tp, pm), 3 (rp, tp, pm), 4 (rm, tm, pp), 5 (rp, tm, pp), 6 (rm, tp, pp),
     * 					7 (rp, tp, pp); beyond the outermost latitude the pole's longitudes are taken; set only inside
     * 					the shells
     * 	\return	flags: 1 below the lowest shell, 2 above the uppermost, 4 north of the first latitude, 8 south of the
     * 			last, 128 a theta below -pi or from 2 pi on
     */
    [[nodiscard]] virtual unsigned char getNearestNeighbors(Vec3D &position, std::array<uint, 8> &indices) const;

    /*!	\brief the field at a position, interpolated trilinearly - r, theta, phi - from its eight points' cartesian fields
     * 	\param	B_out		(out) the field, in the grid's basis at the position
     * 	\param	position	(in/out) the position, computational coordinates; normalised as getNearestNeighbors() does
     * 	\param	error	(out) getNearestNeighbors()' flags, those of the poles cleared: beyond the outermost latitudes the
     * 					field is interpolated through the pole, its value the average over the pole's longitudes
     * 	\param	debug	prints the position and the result to stdout
     * 	\return	whether a field was found: not below or above the shells, nor for an invalid position (reported)
     */
    virtual bool getInterpolatedB(Vec3D &B_out, Vec3D &position, unsigned char &error, bool debug=false) const;

    /*!	\brief the field at a point from the potential: minus its gradient, by second-order differences
     * 	\param	r	the shell; one-sided at the lowest and uppermost
     * 	\param	t	the latitude; beyond the outermost, the pole's average
     * 	\param	p	the longitude, around the circle
     * 	\return	(-dpsi/dr, -dpsi/dtheta, -dpsi/dphi), r in solar radii; in unit vectors with SPHERICUNITVEC for a
     * 			spherical grid
     */
    [[nodiscard]] Vec3D getBFromPsi(uint r, uint t, uint p) const;

    /*!	\brief writes the positions and fields to a file
     * 	\param	filename	the file; its folders are made
     * 	\return	false, reported and the file untouched, for an empty grid or one read in another precision; false,
     * 			reported, when the write fails
     *
     * 	The format: the float size, a 4-byte unsigned int (4 or 8); the numGridPoints positions; the numGridPoints
     * 	fields - three floats each, the machine's byte order. No dimensions: a grid of the same size reads it.
     */
    bool exportEntireGrid(const std::string &filename) const;

    /*!	\brief reads the positions and fields exportEntireGrid() wrote, converting another precision
     * 	\param	filename	the file
     * 	\return	false, reported and sizeofFloat unchanged, for a missing file, a float size not 4 or 8, a size not this
     * 			grid's, or a failed read
     */
    [[nodiscard]] bool importEntireGrid(const std::string &filename);

    /*!	\brief the field of a current-sheet source-surface model at every point
     * 	\param	filename	the model's coefficients (CSSS_magfield)
     * 	\return	true
     */
    bool evaluateCSSS(const std::string &filename);

    virtual void dump() const;		/*!< \brief prints the dimensions to stdout							*/

    Vec3D *pos = nullptr;		/*!< \brief the positions: (r, theta, phi), m and rad; an EllipticalGrid's elliptical		*/
	Vec3D *B = nullptr;			/*!< \brief the fields, in the grid's basis								*/
	hcFloat *psi = nullptr;		/*!< \brief the potential, the solver's unknown							*/

	hcFloat *relError = nullptr;	/*!< \brief the relative change of psi in the solver's last step		*/
	hcFloat *temp = nullptr;		/*!< \brief the solver's next psi										*/

	Matrix3x3 *g = nullptr;		/*!< \brief the metric													*/
	Matrix3x3 *h = nullptr;		/*!< \brief the inverse metric											*/
	Matrix3x3 *p = nullptr;		/*!< \brief h sqrt(det g)												*/
	Matrix3x3 *p_r = nullptr;	/*!< \brief d p / dr, r in solar radii									*/
	Matrix3x3 *p_t = nullptr;	/*!< \brief d p / dtheta												*/
	Matrix3x3 *p_p = nullptr;	/*!< \brief d p / dphi													*/

	// the solver's stencil at inner shells: s_ijk is the point's factor, the others its neighbours' - m one below,
	// p one above, in i (the shell), j (the latitude), k (the longitude)
	hcFloat *s_ijk = nullptr;		/*!< \brief the stencil: the point's own factor								*/
	hcFloat *s_imjk = nullptr;		/*!< \brief the stencil: shell below									*/
	hcFloat *s_ipjk = nullptr;		/*!< \brief the stencil: shell above									*/

	hcFloat *s_ijmk = nullptr;		/*!< \brief the stencil: latitude below								*/
	hcFloat *s_ijpk = nullptr;		/*!< \brief the stencil: latitude above								*/

	hcFloat *s_ijkm = nullptr;		/*!< \brief the stencil: longitude below								*/
	hcFloat *s_ijkp = nullptr;		/*!< \brief the stencil: longitude above								*/

	hcFloat *s_imjmk = nullptr;		/*!< \brief the stencil: shell below, latitude below					*/
	hcFloat *s_imjpk = nullptr;		/*!< \brief the stencil: shell below, latitude above					*/
	hcFloat *s_ipjmk = nullptr;		/*!< \brief the stencil: shell above, latitude below					*/
	hcFloat *s_ipjpk = nullptr;		/*!< \brief the stencil: shell above, latitude above					*/

	hcFloat *s_imjkm = nullptr;		/*!< \brief the stencil: shell below, longitude below					*/
	hcFloat *s_imjkp = nullptr;		/*!< \brief the stencil: shell below, longitude above					*/
	hcFloat *s_ipjkm = nullptr;		/*!< \brief the stencil: shell above, longitude below					*/
	hcFloat *s_ipjkp = nullptr;		/*!< \brief the stencil: shell above, longitude above					*/

	hcFloat *s_ijmkm = nullptr;		/*!< \brief the stencil: latitude below, longitude below				*/
	hcFloat *s_ijmkp = nullptr;		/*!< \brief the stencil: latitude below, longitude above				*/
	hcFloat *s_ijpkm = nullptr;		/*!< \brief the stencil: latitude above, longitude below				*/
	hcFloat *s_ijpkp = nullptr;		/*!< \brief the stencil: latitude above, longitude above				*/

	// ten more of a wider stencil, never allocated: kept, as decided, null
	hcFloat *s_ijmmk = nullptr;		/*!< \brief unused, null: two latitudes below						*/
	hcFloat *s_imjmmk = nullptr;	/*!< \brief unused, null: shell below, two latitudes below			*/
	hcFloat *s_ipjmmk = nullptr;	/*!< \brief unused, null: shell above, two latitudes below			*/
	hcFloat *s_ijmmkm = nullptr;	/*!< \brief unused, null: two latitudes below, longitude below		*/
	hcFloat *s_ijmmkp = nullptr;	/*!< \brief unused, null: two latitudes below, longitude above		*/

	hcFloat *s_ijppk = nullptr;		/*!< \brief unused, null: two latitudes above							*/
	hcFloat *s_imjppk = nullptr;	/*!< \brief unused, null: shell below, two latitudes above			*/
	hcFloat *s_ipjppk = nullptr;	/*!< \brief unused, null: shell above, two latitudes above			*/
	hcFloat *s_ijppkm = nullptr;	/*!< \brief unused, null: two latitudes above, longitude below		*/
	hcFloat *s_ijppkp = nullptr;	/*!< \brief unused, null: two latitudes above, longitude above		*/

protected:

    /*!	\brief points the views into three blocks laid out as the storage: the host's, or the device's for its copy
     * 	\param	vectors		pos, then B
     * 	\param	scalars		psi, relError, temp, then the stencil from s_ijk to s_ijpkp
     * 	\param	matrices	g, h, p, p_r, p_t, p_p
     */
    void bindViews(Vec3D *vectors, hcFloat *scalars, Matrix3x3 *matrices);

    virtual void release();		/*!< \brief the empty grid of the default constructor: no arrays, no device copy	*/

    /*!	\brief the dimensions and the zeroed storage
     * 	\param	shells			numR
     * 	\param	latitudes		numTheta
     * 	\param	longitudes		numPhi
     * 	\param	sinLatSpacing	sinLatGrid
     * 	\param	maxSinLatitude	maxSinLat
     * 	\param	minSinLatitude	minSinLat
     * 	\param	innerR			lowerR
     * 	\param	outerR			upperR
     */
    void initMembers(uint shells, uint latitudes, uint longitudes, bool sinLatSpacing,
    		hcFloat maxSinLatitude, hcFloat minSinLatitude, hcFloat innerR, hcFloat outerR);

    void computeScalingFactors();	/*!< \brief the stencil, from the positions and p's derivatives, at the inner shells	*/

    /*!	\brief the derivative in r of a matrix per point, three-point differences, one-sided at the boundary shells
     * 	\param	arr		the matrices
     * 	\param	deriv	(out) the derivatives, r in solar radii
     */
    void compDerivR(const Matrix3x3 *arr, Matrix3x3 *deriv);

    /*!	\brief the derivative in theta, three-point differences; beyond the outermost latitudes the pole's average
     * 	\param	arr		the matrices
     * 	\param	deriv	(out) the derivatives
     */
    void compDerivT(const Matrix3x3 *arr, Matrix3x3 *deriv);

    /*!	\brief the derivative in phi, three-point differences around the circle
     * 	\param	arr		the matrices
     * 	\param	deriv	(out) the derivatives
     */
    void compDerivP(const Matrix3x3 *arr, Matrix3x3 *deriv);

private:

    std::vector<Vec3D> vectorStorage;		/*!< \brief pos, then B: numGridPoints each							*/
    std::vector<hcFloat> scalarStorage;		/*!< \brief psi, relError, temp, then the stencil from s_ijk to s_ijpkp	*/
    std::vector<Matrix3x3> matrixStorage;	/*!< \brief g, h, p, p_r, p_t, p_p										*/
};



//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          SphericalGrid - inline implementation
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

inline float SphericalGrid::getStepSize() const
{
    const uint ind0 = getIndex(0,0,0);
    const uint ind1 = getIndex(1,0,0);
    return static_cast<float>((pos[ind1][0]-pos[ind0][0]) / 10);
}

inline uint SphericalGrid::getIndex(uint i, uint j, uint k) const
{
	if(i >= numR || j >= numTheta || k >=numPhi)
		printf("SphericalGrid::getIndex out of bounds! i:%u/%u j: %u/%u k: %u/%u\n", i,numR,j,numTheta,k,numPhi);

    return k * numR * numTheta + j * numR + i;
}

inline void SphericalGrid::getIndicesFromIndex(uint ind, uint &i, uint  &j, uint &k) const
{
    i=ind%numR;
    const uint ind1 = (ind-i)/numR;

    j = ind1%numTheta;
    k = (ind1-j)/numTheta;
}

inline hcFloat* SphericalGrid::getPsiArray() const
{
	return psi;
}

inline Vec3D* SphericalGrid::getPosArray() const
{
	return pos;
}

inline hcFloat SphericalGrid::getPsi(uint index) const
{
	if (index < numGridPoints)
		return psi[index];

	printf("index %u out of bounds %u\n", index, numGridPoints);
	return 0.0;
}

inline void SphericalGrid::setPsi(uint index, hcFloat value)
{
	if (index < numGridPoints)
		psi[index] = value;
	else
		printf("index %u out of bounds (%u)\n", index, numGridPoints);
}

inline void SphericalGrid::setRelError(uint index, hcFloat value)
{
	if (index < numGridPoints)
		relError[index] = value;
	else
		printf("index %u out of bounds %u\n", index, numGridPoints);
}

inline hcFloat SphericalGrid::getTemp(uint index) const
{
	if (index < numGridPoints)
	    return temp[index];

	printf("index %u out of bounds %u\n", index, numGridPoints);
	return 0.0;
}

inline void SphericalGrid::setTemp(uint index, hcFloat value)
{
	if (index < numGridPoints)
		temp[index] = value;
	else
		printf("index %u out of bounds %u\n", index, numGridPoints);
}

#endif // GRIDS_H
