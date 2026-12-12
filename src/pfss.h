#ifndef PFSS_H
#define PFSS_H
#include "engine/math/hcFunction.h"

#ifdef GUI
#include "engine/hcScene3D.h"
#include "engine/overlay.h"
#endif

#include "src/synPhotMagfield.h"
#include "engine/math/hcVec.h"
#include <GL/glew.h>
#include "engine/hcConstants.h"

#include <memory>
#include <string>
#include <vector>

/*!	\file
 * 	\brief the potential field source surface (PFSS) model solved by spherical harmonics: the coefficients from a
 * 	synoptic magnetogram or a coefficient file, the field they give; the CSSS model's coefficients; a dipole's field;
 * 	and a 3D visualization of a solution
 *
 * 	Positions are spherical (r in m, theta the colatitude, phi the longitude, both in rad), the field returned is
 * 	(B_r, B_theta, B_phi) in the magnetogram's unit, which is Gauss for the project's magnetograms. Live: PFSSsolution
 * 	computes, exports, imports and evaluates PFSSsolution_SHC_sun; SphericalGrid::evaluateCSSS evaluates a CSSS file.
 * 	Parked: PFSSsolution_SHC_hoek, the dipoles and PFSS_visualization are used nowhere. The plan and the report are
 * 	under refactor/units/src/pfss/.
 */

/*!	\brief a dipole's field: a dipole at the origin along the z axis
 *
 * 	B_r = 2 d cos(theta) / r^3 and B_theta = d sin(theta) / r^3, r in r_sol (physicsinsights.org's dipole_field_1).
 * 	Parked: used nowhere.
 * 	\param	pos		the position, spherical
 * 	\param	dipole	the dipole moment d, in the field's unit times r_sol^3
 * 	\param	debug	whether to print r, theta and the field's terms to stdout
 * 	\return	the field, spherical; B_phi 0
 */
Vec3D getDipoleField(Vec3D pos, hcFloat dipole, bool debug=false);

/*!	\brief a dipole's field with a current sheet in the equatorial plane, after Veselovsky and Panasenco ("The Model
 * 	Magnetic Configuration of the Extended Corona in the Solar Wind Formation Region")
 *
 * 	Their B0 = -1E-8 at r0 = 2.5, mu = 4 pi 1E-7 d. Parked: used nowhere.
 * 	\param	pos		the position, spherical
 * 	\param	dipole	the dipole moment d
 * 	\param	debug	whether to print the terms to stdout
 * 	\return	the field, spherical; B_phi 0
 */
Vec3D getDipoleCurrentField(Vec3D pos, hcFloat dipole, bool debug=false);


/*!	\brief a solution of the PFSS model as spherical harmonic coefficients (SHC): the base, whose field the two
 * 	formulations evaluate
 *
 * 	The coefficients g_lm and h_lm, 0 <= m <= l <= coeffOrder, in the magnetogram's unit, with the Schmidt
 * 	semi-normalised associated Legendre functions P_lm of Xudong Sun's convention for WSO data to evaluate them; the
 * 	source surface at sourceSurfaceFactor r_sol. A coefficient file holds per order l a line "l c_l0 ... c_ll" for the
 * 	g's, a blank line, the h's the same way, the first line of each block marked "g's" and "h's".
 *
 * 	A value type: copies and moves are the solution's; a default one is of order 0, its coefficients empty. Public
 * 	data, set by init() and the readers. Not thread-safe.
 */
class PFSSsolution_SHC{
public:
    std::vector<std::vector<AssocLegendrePoly_sun>> assLegPoly;	/*!< \brief P_lm, assLegPoly[l][m], for 0 <= m <= l <= coeffOrder		*/
    uint coeffOrder = 0;    				/*!< \brief the highest order l of the coefficients								*/
    std::vector<std::vector<hcFloat>> g;	/*!< \brief the g coefficients, g[l][m]; empty for a default solution			*/
    std::vector<std::vector<hcFloat>> h;	/*!< \brief the h coefficients, h[l][m]; h[l][0] is 0 for a magnetogram's		*/
    hcFloat sourceSurfaceFactor = 2.5; 		/*!< \brief the source surface's radius in r_sol								*/

	PFSSsolution_SHC() = default;										/*!< \brief order 0, no coefficients, the source surface at 2.5 r_sol	*/
	PFSSsolution_SHC(const PFSSsolution_SHC &other)				= default;	/*!< \brief the solution's copy \param other the solution	*/
	PFSSsolution_SHC(PFSSsolution_SHC &&other) noexcept			= default;	/*!< \brief takes the solution over \param other the solution	*/
	virtual ~PFSSsolution_SHC()									= default;	/*!< \brief virtual: the two formulations derive			*/
	PFSSsolution_SHC &operator=(const PFSSsolution_SHC &other)		= default;	/*!< \brief the solution's copy \param other the solution \return this	*/
	PFSSsolution_SHC &operator=(PFSSsolution_SHC &&other) noexcept	= default;	/*!< \brief takes the solution over \param other the solution \return this */

	/*!	\brief a solution of an order whose coefficients are 0: the polynomials, the coefficients' rows
	 * 	\param	order	the highest order l
	 * 	\param	r_ss	the source surface's radius, in m
	 */
	void init(uint order, hcFloat r_ss);

	/*!	\brief the field at a position, below the source surface
	 * 	\param	pos		the position, spherical
	 * 	\param	result	the field, spherical, in the coefficients' unit
	 */
    virtual void eval(const Vec3D &pos, Vec3D &result) const = 0;

	/*!	\brief reads a coefficient file, its order the highest l of its g block
	 *
	 * 	A missing file is reported and leaves a solution of order 0, its coefficient 0, its source surface at
	 * 	2.5 r_sol. A line without an order up to the g block's highest, or with fewer than l+1 values, is reported and
	 * 	skipped, the rest read.
	 * 	\param	filename	the file
	 * 	\param	WSOfile		whether the file is the Wilcox Solar Observatory's: its coefficients are in microtesla, and
	 * 						are divided by 100 into Gauss
	 * 	\param	r_ss		the source surface's radius, in m
	 * 	\return	whether the file was there and every line read
	 */
    bool importCoefficients(const std::string &filename, bool WSOfile, hcFloat r_ss);

	/*!	\brief writes the coefficients as importCoefficients() reads them, with six decimals
	 * 	\param	filename	the file, overwritten
	 */
    void exportCoefficients(const char *filename) const;

	/*!	\brief computes the coefficients from a synoptic magnetogram in sine latitude
	 *
	 * 	Xudong Sun's sums over the pixels' centres: g_lm, h_lm = (2l+1) / (width height) sum B / sin(theta)
	 * 	P_lm(cos theta) (cos, sin)(m phi), the magnetogram's line-of-sight field taken as radial. The magnetogram is not
	 * 	changed; it is taken non-const because hcImage has no const pixel access.
	 * 	\param	order			the highest order l
	 * 	\param	r_ss			the source surface's radius, in m
	 * 	\param	photMagfield	the magnetogram, its bounds in sine latitude its instrument's
	 */
    void determineCoefficientsFromPhotMagfield(uint order, hcFloat r_ss, SynPhotMagfield &photMagfield);
};

/*!	\brief the PFSS field after Xudong Sun's equations 16 to 18 ("Notes on PFSS Extrapolation") - the solution
 * 	PFSSsolution computes
 *
 * 	A value type, as its base.
 */
class PFSSsolution_SHC_sun : public PFSSsolution_SHC{
public:

	/*!	\brief per coefficient the smaller relative difference to another solution, |a - b| / max(|a|, |b|), 0 where this
	 * 	solution's coefficient is 0
	 * 	\param	other	the solution of the same order and source surface
	 * 	\return	the differences; if the orders or source surfaces differ, reported, a solution of order 0, its
	 * 			coefficient 0
	 */
	PFSSsolution_SHC_sun operator-(const PFSSsolution_SHC_sun &other) const;

	/*!	\brief the field at a position, below the source surface: Sun's equations 16 to 18
	 * 	\param	pos		the position, spherical
	 * 	\param	result	the field, spherical
	 */
	void eval(const Vec3D &pos, Vec3D &result) const override;
};

/*!	\brief the PFSS field in a second formulation: the source surface's term with c = -(r_sol / r_ss)^(l+2), B_phi
 * 	divided by sin(theta)
 *
 * 	Parked: used nowhere. A value type, as its base.
 */
class PFSSsolution_SHC_hoek : public PFSSsolution_SHC{
public:

	/*!	\brief per coefficient the relative difference to another solution, (a - b) / a, 0 where a is 0
	 * 	\param	other	the solution of the same order
	 * 	\return	the differences; if the orders differ, reported, a solution of order 0, its coefficient 0
	 */
	PFSSsolution_SHC_hoek operator-(const PFSSsolution_SHC_hoek &other) const;

	/*!	\brief the field at a position, below the source surface
	 * 	\param	pos		the position, spherical
	 * 	\param	result	the field, spherical
	 */
	void eval(const Vec3D &pos, Vec3D &result) const override;
};

/*! \brief the coefficients of the current-sheet source surface (CSSS) model, read from a file, and the field they give
 *
 *  Not the CSSS model's field: eval() is the PFSS formula of PFSSsolution_SHC_sun, in double, with the source surface
 *  at 2.5 r_sol. A file holds comment lines beginning with '#', a line whose last digits (three, two or one in a row)
 *  give the order, then lines "l m g h". SphericalGrid::evaluateCSSS evaluates one on its grid.
 *
 *  A value type: copies and moves are the coefficients'. Public data. Not thread-safe.
 */
class CSSS_magfield{
public:
    std::vector<std::vector<AssocLegendrePoly_sun>> assLegPoly; /*!< \brief P_lm, assLegPoly[l][m], for 0 <= m <= l <= order	*/
    uint order = 0;    						/*!< \brief the highest order l									*/
    std::vector<std::vector<double>> g;		/*!< \brief the g coefficients, g[l][m]; empty without a file		*/
    std::vector<std::vector<double>> h;		/*!< \brief the h coefficients, h[l][m]							*/
    double sourceSurfaceFactor = 2.5; 		/*!< \brief the source surface's radius in r_sol				*/

    CSSS_magfield() = default;				/*!< \brief order 0, no coefficients								*/

    /*!	\brief the coefficients of a file, load()'s - an error reported if it cannot be read
     * 	\param	filename	the file
     */
    explicit CSSS_magfield(const char *filename);

    /*!	\brief coefficients of an order that are 0: the polynomials, the coefficients' rows
     * 	\param	highestOrder	the highest order l
     */
    void init(uint highestOrder);

	/*!	\brief the field at a position, below the source surface - the PFSS formula of PFSSsolution_SHC_sun
	 * 	\param	pos		the position, spherical
	 * 	\param	result	the field, spherical
	 */
    void eval(const Vec3D &pos, Vec3D &result) const;

    /*!	\brief reads a CSSS file: its order, then its coefficients; those it does not give are 0
     * 	\param	filename	the file
     * 	\return	false for a missing file, a first line that is no comment and gives no order, or an l beyond the order
     * 			or an m beyond its l (reported; the coefficients before it read)
     */
    [[nodiscard]] bool load(const char *filename);

	/*!	\brief writes the coefficients as PFSSsolution_SHC::exportCoefficients() does: per order l a line of the g's,
	 * 	a blank line, the h's
	 * 	\param	filename	the file, overwritten
	 */
    void exportCoefficients(const char *filename) const;
    // parked (kept at the gate): CSSS's coefficients from a FITS magnetogram, commented out in the source too
    //void determineCoefficientsFromFITSsineLat(uint order, const char *FITS_filename, double maxSinLat, double minSinLat, bool accountForMissingFlux = PFSS_MISSINGFLUX);  /*!< computes coefficients g, h for potential function with no source surface (source surf->inf)*/

    void dump() const;						/*!< \brief prints the order and every coefficient, by its l and m, to stdout	*/
};

#ifdef GUI
/*! \brief a 3D scene of a PFSS solution: the sun, the source surface, field lines; or an animation of precomputed ones
 *
 *  Drawn in units of 1.5 r_sol: the sun a sphere of radius r_sol, textured with the magnetogram or a photograph, the
 *  source surface a translucent white sphere. The field lines start on the sun at 11 colatitudes from pole to pole
 *  (the poles once) and 20 longitudes, and are traced along the field in steps of 0.01 units, at most 1000. A line is
 *  drawn when it leaves the shell between the sun (less 1E7 m) and the source surface: red for a field pointing down
 *  at its start, green for up, each a fragment of magLines[0]. An animation (loadAnimation()) holds one object of
 *  field lines per frame and three overlay screens.
 *
 *  Parked: made nowhere, and nothing plays the animation - animationPlaying, animPointer, fps and accumulatedTimediff
 *  are only set. Not copyable: it owns its field lines. Needs the GL context.
 */
class PFSS_visualization : public hcScene3D{
public:

    hcDObject3D sun;						/*!< \brief the sun, a sphere of radius r_sol									*/
    hcDObject3D sources;					/*!< \brief the source surface, a translucent sphere								*/

    Overlay overlay;						/*!< \brief the animation's three screens										*/
    PFSSsolution_SHC_sun magfield;			/*!< \brief the solution drawn													*/
    std::unique_ptr<hcDObject3D[]> magLines;	/*!< \brief the field lines: one object for a solution, one per frame for an animation	*/
    double drawScale = 0.0;					/*!< \brief draw units per m: 1 / (1.5 r_sol) once init()'d						*/

    uint numFrames = 0;     		/*!< \brief the animation's frames, config.cfg's numFrames									*/
    double lowerSS = 0.0;     		/*!< \brief the source surface of the animation's first frame, in r_sol						*/
    double upperSS = 0.0;     		/*!< \brief the source surface of its last frame; 0 for an animation over the orders		*/
    uint lowerOrder = 0;			/*!< \brief the order of the animation's first frame										*/
    uint upperOrder = 0;			/*!< \brief the order of its last frame														*/
    bool animationPlaying = false;	/*!< \brief whether the animation plays; set, played nowhere								*/
    uint animPointer = 0;   		/*!< \brief the frame shown; played nowhere													*/
    uint fps = 0;           		/*!< \brief the animation's frames per second, config.cfg's fps								*/
    double accumulatedTimediff = 0.0;	/*!< \brief the time since the frame changed, in s; played nowhere						*/
    int ssAnimScreenID = 0; 		/*!< \brief the overlay screen of the frames' ssmagfield<i>.fits.contour.BMP				*/
    int textScreenID = 0;  			/*!< \brief the overlay screen of the frames' labels: the order or the source surface		*/
    int contourProjScreenID = 0;	/*!< \brief the overlay screen of the frames' magfield25<i>.fits.contour.BMP				*/

    /*!	\brief the scene of a WSO coefficient file, initFromCoeffFile()'s
     * 	\param	filename	the file
     */
    explicit PFSS_visualization(const char *filename);
    PFSS_visualization() = default;	/*!< \brief nothing drawn, no solution													*/

    void init();					/*!< \brief the scene anew: its field lines gone, the sun and the source surface sized	*/
    void clear();					/*!< \brief the field lines gone														*/

    /*!	\brief the scene of a synoptic magnetogram: the coefficients computed from it, the sun textured with it, the
     * 	field lines traced; a magnetogram that cannot be loaded is reported, the solution left as it was
     * 	\param	order		the coefficients' highest order l
     * 	\param	filename	the magnetogram, a FITS file of an instrument SynPhotMagfield knows
     */
    void initFromSynopticFITSsineLat(uint order, const char *filename);

    /*!	\brief the scene of a WSO synoptic file: its rows converted to "<filename>.FITS", that magnetogram's scene
     *
     * 	The file: two header lines, then up to 73 rows of a label beginning "CT" and 30 values. A row of another label,
     * 	or a 74th, is reported, and nothing written or drawn.
     * 	\param	order		the coefficients' highest order l
     * 	\param	filename	the file
     */
    void initFromSynopticWSO(uint order, const char *filename);

    /*!	\brief the scene of a WSO coefficient file: its coefficients (microtesla into Gauss), the sun a photograph
     * 	\param	filename	the file, as PFSSsolution_SHC::importCoefficients() reads it
     */
    void initFromCoeffFile(const char* filename);

    /*!	\brief compares two coefficient files: per coefficient |b - a| / |a|, the g block, a blank line, the h block,
     * 	then their sums, NaN left out
     *
     * 	A file that cannot be read, or orders that differ, are reported, and nothing written.
     * 	\param	infile1		the reference a
     * 	\param	infile2		the deviation b
     * 	\param	outfile		the comparison, overwritten
     */
    static void compareCoeffFiles(const char *infile1, const char *infile2, const char *outfile);

    // parked (kept at the gate): a contour map as WSO draws them - a free function in engine/hcImageFITS
    //void createWSOlikeContourMap(char *filename, bool microTesla, uint mapNo = 0);

    void initScene();				/*!< \brief appends the sun, traces magfield's field lines, appends them and the source surface	*/

    /*!	\brief loads a precomputed animation of several solutions
     *
     * 	The directory holds config.cfg (lines "option value": numFrames, lowerSS, upperSS, fps, lowerOrder,
     * 	upperOrder), and per frame i maglines<i>.obj, ssmagfield<i>.fits.contour.BMP and magfield25<i>.fits.contour.BMP.
     * 	The labels are printed with ../data/Roboto-Regular.ttf.
     * 	\param	path	the directory, ending in '/'
     * 	\return	1
     */
    int loadAnimation(const char *path);
    // parked (kept at the gate): the field at the source surface to a FITS file, defined nowhere
    //void exportMagfieldAtSS(const char *filenameSS); /*!< \brief exports the coronal magnetic field at the source surface to FITS file */

    /*!	\brief writes B_r at a height to an 800 x 200 FITS image, the first row the south pole, the first column phi 0
     * 	\param	r			the height, in m
     * 	\param	filename	the file
     */
    void exportRadialMagfieldAtHeight(float r, const char *filename) const;

    /*!	\brief writes B_r at the source surface, scaled by (r_ss / r)^2 out to a height, to an 800 x 200 FITS image
     * 	\param	r			the height, in m
     * 	\param	filename	the file
     */
    void exportRadialProjectedMagfieldAtHeight(float r, const char *filename) const;

    /*!	\brief draws the scene and the overlay
     * 	\param	programID	the shader program
     */
    void draw(GLuint programID) override;
};
#endif

#endif // PFSS_H
