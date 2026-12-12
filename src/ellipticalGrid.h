#ifndef ELLIPTICALGRID_H
#define ELLIPTICALGRID_H

/*!	\file
 * 	\brief the PFSS solver's grid in elliptical coordinates, and the conversions to and from them
 *
 * 	EllipticalGrid is a SphericalGrid (src/grids.h) whose shells are ellipsoids of revolution; the solver builds one
 * 	for an ellipticity other than 1 (src/laplaceSolver.cpp). The free functions convert points and vectors between
 * 	cartesian, spherical and a grid's elliptical coordinates; the field lines, maps and instruments use them. The
 * 	unit's plan and report are under refactor/units/src/grids/.
 */

#include "engine/math/hcVec.h"
#include "src/grids.h"

#include <vector>

class MagMapping;

/*!	\brief a grid whose shells are ellipsoids of revolution about the z axis, oblate or prolate
 *
 * 	**Coordinates.** A point's elliptical coordinates are the spherical coordinates of the point with its
 * 	ellipsoid squashed back into a sphere: x and y divided by the ellipsoid's parameter when the grid is oblate, z
 * 	when prolate. The parameter grows with the squared radius, 2 alpha + as r^2 (r in solar radii), from 1 at the
 * 	lowest shell - the photosphere stays a sphere - to the ellipticity at the uppermost; between the shells it is
 * 	interpolated (getEllParamsFromPos()).
 *
 * 	**What it stores:** the positions in elliptical coordinates and the fields in the elliptical basis - the
 * 	gradients of the coordinates, getGradientVectors() - with the elliptical metric from both bases. getPos(),
 * 	getB() and setB() convert on request. Otherwise a SphericalGrid: neither copied nor moved; its device copy is the
 * 	spherical part, all a kernel reads.
 */
class EllipticalGrid : public SphericalGrid {
public:

	bool prolate = false;		/*!< \brief whether the ellipsoids are prolate (z stretched), not oblate (x and y)	*/

	/*!	\brief whether it is an EllipticalGrid
	 * 	\return	true	*/
	[[nodiscard]] bool isElliptical() const override;

    /*!	\brief a point's position
     * 	\param	index			the point
     * 	\param	ellipticCoords	its elliptical coordinates, as stored; else spherical, by its shell's parameter
     * 	\return	the position; the zero vector, reported, out of range
     */
    [[nodiscard]] Vec3D getPos(uint index, bool ellipticCoords = false) const override;

    /*!	\brief a point's field
     * 	\param	index			the point
     * 	\param	ellipticCoords	in the elliptical basis, as stored; else in the spherical one
     * 	\return	the field; the zero vector, reported, out of range
     */
	[[nodiscard]] Vec3D getB(uint index, bool ellipticCoords = false) const override;

    /*!	\brief sets a point's field
     * 	\param	index			the point; out of range is reported
     * 	\param	value			the field
     * 	\param	ellipticCoords	given in the elliptical basis; else in the spherical one, converted
     */
	void setB(uint index, const Vec3D &value, bool ellipticCoords = false) override;

    /*!	\brief a point's position in spherical coordinates, through cartesian ones with the interpolated parameter
     * 	\param	index	the point
     * 	\return	(r, theta, phi)
     */
    [[nodiscard]] Vec3D getSphericalPos(uint index) const;

	/*!	\brief the shells' parameters
	 * 	\return	numR of them; nullptr when empty	*/
	[[nodiscard]] const hcFloat* getEllAArray() const;

	/*!	\brief a shell's parameter
	 * 	\param	index	the shell
	 * 	\return	its parameter; 0 out of range, reported
	 */
	[[nodiscard]] hcFloat getEllA(uint index) const;

    EllipticalGrid() = default;		/*!< \brief an empty grid: no points, nothing on the device			*/

    void dump() const override;		/*!< \brief prints the dimensions, the orientation and the top's parameter	*/

    /*!	\brief the parameter at a position: the bottom's below the lowest shell, the top's above the uppermost, between
     * 			the shells linear in r
     * 	\param	position	the position
     * 	\param	posElliptic	given in elliptical coordinates; else spherical
     * 	\return	the parameter
     */
    [[nodiscard]] hcFloat getEllParamsFromPos(const Vec3D &position, bool posElliptic) const;

    /*!	\brief converts a magnetic map traced on this grid to spherical coordinates: its footpoints, its field lines'
     * 			positions and fields
     * 	\param	map	the map, converted in place: once, a second call would convert spherical coordinates again
     */
    void convertMagMapping(MagMapping &map) const;

    /*!	\brief builds the grid as SphericalGrid::init() does, then its parameters and elliptical metric
     * 	\param	sinLatSpacing	stored as sinLatGrid
     * 	\param	maxSinLatitude	sin(latitude) of the first latitude
     * 	\param	minSinLatitude	sin(latitude) of the last latitude
     * 	\param	innerR			the lowest shell's radius, m
     * 	\param	outerR			the uppermost shell's radius, m
     * 	\param	shells			the shells: three or more
     * 	\param	ellipticity		the uppermost shell's parameter, above 0: below 1, a prolate grid of its inverse
     * 	\return	false, reported and the grid left empty, for an ellipticity not above 0, fewer than three shells, or
     * 			shells that do not grow
     */
    [[nodiscard]] bool init(bool sinLatSpacing, hcFloat maxSinLatitude, hcFloat minSinLatitude, hcFloat innerR,
    				hcFloat outerR, uint shells, hcFloat ellipticity = 1.0) override;

    /*!	\brief the elliptical (contravariant) basis at a point: the gradients of the elliptical coordinates
     * 	\param	cartPos		the point, cartesian
     * 	\param	er			(out) the gradient of r
     * 	\param	et			(out) of theta; unit x on the axis or at the origin
     * 	\param	ep			(out) of phi; unit y on the axis or at the origin
     * 	\param	isProlate	the orientation: the callers pass prolate
     * 	\return	true
     */
    bool getGradientVectors(const Vec3D &cartPos, Vec3D &er, Vec3D &et, Vec3D &ep, bool isProlate) const;

    /*!	\brief the tangent (covariant) basis at a point: the derivatives of the position in the elliptical coordinates
     * 	\param	cartPos		the point, cartesian
     * 	\param	er			(out) by r
     * 	\param	et			(out) by theta
     * 	\param	ep			(out) by phi
     * 	\param	isProlate	the orientation: the callers pass prolate
     * 	\return	true
     */
    bool getTangentVectors(const Vec3D &cartPos, Vec3D &er, Vec3D &et, Vec3D &ep, bool isProlate) const;

protected:

    void release() override;		/*!< \brief the base's, the parameters and the orientation			*/

    std::vector<hcFloat> a;			/*!< \brief the shells' parameters, numR of them					*/
};

/*!	\brief a cartesian point in the elliptical coordinates of a grid
 * 	\param	cartPos	the point, cartesian
 * 	\param	grid	the grid, whose ellipsoid parameter at this position is used
 * 	\return the spherical coordinates of the point with the grid's ellipsoid squashed back to a sphere
 */
[[nodiscard]] Vec3D convCoordCart2Ell(const Vec3D &cartPos, const EllipticalGrid &grid);

/*!	\brief a point in a grid's elliptical coordinates in cartesian ones; inverse of convCoordCart2Ell()
 * 	\param	ellPos	the point, elliptical
 * 	\param	grid	the grid
 * 	\return (x, y, z)
 */
[[nodiscard]] Vec3D convCoordEll2Cart(const Vec3D &ellPos, const EllipticalGrid &grid);

/*!	\brief spherical to elliptical coordinates, through cartesian ones
 * 	\param	spherPos	the point, spherical
 * 	\param	grid		the grid
 * 	\return the elliptical coordinates
 */
[[nodiscard]] Vec3D convCoordSpher2Ell(const Vec3D &spherPos, const EllipticalGrid &grid);

/*!	\brief elliptical to spherical coordinates, through cartesian ones
 * 	\param	ellPos	the point, elliptical
 * 	\param	grid	the grid
 * 	\return the spherical coordinates
 */
[[nodiscard]] Vec3D convCoordEll2Spher(const Vec3D &ellPos, const EllipticalGrid &grid);

/*!	\brief a vector from the spherical basis to a grid's elliptical basis, at a point
 * 	\param	vec			the vector, spherical components
 * 	\param	posSpher	the point, spherical
 * 	\param	grid		the grid
 * 	\return the components in the elliptical basis
 */
[[nodiscard]] Vec3D convVecSpher2Ell(const Vec3D &vec, const Vec3D &posSpher, const EllipticalGrid &grid);

/*!	\brief a vector from a grid's elliptical basis to the spherical one, at a point
 * 	\param	vec		the vector, elliptical components
 * 	\param	posEll	the point, elliptical
 * 	\param	grid	the grid
 * 	\return the components in the spherical basis
 */
[[nodiscard]] Vec3D convVecEll2Spher(const Vec3D &vec, const Vec3D &posEll, const EllipticalGrid &grid);

/*!	\brief a vector from a grid's elliptical basis to cartesian components, at a point
 * 	\param	vec		the vector, elliptical components
 * 	\param	cartPos	the point, cartesian
 * 	\param	grid	the grid, which supplies the basis
 * 	\return the cartesian components
 */
[[nodiscard]] Vec3D convVecEll2Cart(const Vec3D &vec, const Vec3D &cartPos, const EllipticalGrid &grid);

/*!	\brief a cartesian vector in a grid's elliptical basis, at a point; inverse of convVecEll2Cart()
 * 	\param	vec		the vector, cartesian
 * 	\param	cartPos	the point, cartesian
 * 	\param	grid	the grid
 * 	\return the elliptical components
 */
[[nodiscard]] Vec3D convVecCart2Ell(const Vec3D &vec, const Vec3D &cartPos, const EllipticalGrid &grid);

#endif
