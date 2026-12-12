#ifndef SOURCESURFSHAPE_H
#define SOURCESURFSHAPE_H

#include "engine/hcDObject3D.h"

#include "src/grids.h"
#include "engine/math/hcVec.h"

#include <string>
#include <vector>

/*!	\file
 * 	\brief a source surface's shape drawn on a computational grid by marching cubes: an ellipsoid or a sphere is
 * 	evaluated at every grid point, and the cubes its boundary crosses become triangles
 *
 * 	Parked: the shapes are made nowhere, and DPFSSsolution's PFSS_surfaceShape is never set up. The plan and the report
 * 	are under refactor/units/src/sourceSurfShape/.
 */

/*!	\brief a shape on a SphericalGrid and its drawing: the base, whose shape is empty
 *
 * 	The lookup holds, per grid point in the grid's index order (SphericalGrid::getIndex()), 1 inside the shape and 0
 * 	outside. The drawing (this hcDObject3D's one fragment) is Paul Bourke's marching cubes over it: per cube the boundary
 * 	crosses, its twelve edge vertices - each the mean of its ends' spherical coordinates, phi unwrapped across 2 pi - in
 * 	units of 1.5 r_sol, coloured (20, 200, 20, 100), each with the normalised sum of its triangles' faces, lighting off.
 *
 * 	The grid is not owned and must outlive the shape. Copies are the shape as it is - its lookup and its drawing, whose
 * 	fragment gets GL objects of its own, so a drawn shape copies only with the GL context current. Public data, set
 * 	by the constructors. Not thread-safe.
 */
class PFSS_surfaceShape : public hcDObject3D{
public:

    uint shapeID = 0;						/*!< \brief what shape it is: 0 the base's, 1 an ellipsoid, 2 a sphere	*/
    std::vector<uint> surfaceShapeLookup;	/*!< \brief per grid point, 1 inside the shape and 0 outside; empty without a grid	*/
    SphericalGrid *grid = nullptr;			/*!< \brief the grid it is evaluated on; not owned, null for none			*/

    /*!	\brief whether a grid point is inside the shape; the base's shape is empty
     * 	\param	index	the point, SphericalGrid::getIndex()'s
     * 	\return	false
     */
    [[nodiscard]] virtual bool isInside([[maybe_unused]] uint index) const {return false;}

    PFSS_surfaceShape() = default;			/*!< \brief no grid, no lookup, nothing drawn								*/

    /*!	\brief the base's empty shape on a grid, evaluated and drawn \param onGrid the grid, not owned	*/
    explicit PFSS_surfaceShape(SphericalGrid *onGrid);

    /*!	\brief an edge's vertex: the mean of its two grid points' spherical coordinates, phi unwrapped across 2 pi,
     * 	cartesian, in units of 1.5 r_sol
     * 	\param	ind1	one end, a grid index
     * 	\param	ind2	the other
     * 	\return	the vertex
     */
    [[nodiscard]] Vec3D interpolateVertexPositionOnEdge(uint ind1, uint ind2) const;

    void create3Dmodel();					/*!< \brief draws the lookup anew: the marching cubes over it, one fragment	*/

    /*!	\brief draws a lookup - the marching cubes over it, one fragment, replacing what was drawn
     * 	\param	lu	per grid point 1 inside and 0 outside, numGridPoints entries
     */
    void create3Dmodel(const uint *lu);

    virtual void dump() const;				/*!< \brief prints the shape to stdout: its id, its grid, the points inside	*/

protected:

    /*!	\brief a shape of an id, on no grid \param id its id	*/
    explicit PFSS_surfaceShape(uint id);

    /*!	\brief evaluates the shape on a grid and draws it; the shape's parameters must be set
     * 	\param	onGrid	the grid, not owned
     */
    void compute(SphericalGrid *onGrid);

    /*!	\brief the lines every shape's dump has: its id, its grid, the points inside \return the lines	*/
    [[nodiscard]] std::string dumpBase() const;

private:

    void determineSurfaceShapeLookup();		/*!< \brief the lookup anew from isInside(), and drawn					*/
};

/*!	\brief an ellipsoid about the grid's centre, its semi-axes along the grid's x, y and z	*/
class PFSS_ellipsoidShape : public PFSS_surfaceShape{
public:

    double a2 = 0.0;						/*!< \brief the semi-axis along x, squared (m^2)							*/
    double b2 = 0.0;						/*!< \brief the semi-axis along y, squared (m^2)							*/
    double c2 = 0.0;						/*!< \brief the semi-axis along z, squared (m^2)							*/

    PFSS_ellipsoidShape();					/*!< \brief no grid, no axes												*/

    /*!	\brief an ellipsoid on a grid, evaluated and drawn
     * 	\param	onGrid	the grid, not owned
     * 	\param	a		the semi-axis along x (m)
     * 	\param	b		along y (m)
     * 	\param	c		along z (m)
     */
    PFSS_ellipsoidShape(SphericalGrid *onGrid, double a, double b, double c);

    /*!	\brief whether a grid point is inside or on the ellipsoid: x^2/a^2 + y^2/b^2 + z^2/c^2 <= 1
     * 	\param	index	the point, SphericalGrid::getIndex()'s
     * 	\return	whether it is
     */
    [[nodiscard]] bool isInside(uint index) const override;

    void dump() const override;				/*!< \brief the base's lines, then the semi-axes in r_sol					*/
};

/*!	\brief a sphere about the grid's centre	*/
class PFSS_sphericalShape : public PFSS_surfaceShape{
public:

    double radius = 0.0;					/*!< \brief its radius (m)													*/

    PFSS_sphericalShape();					/*!< \brief no grid, no radius												*/

    /*!	\brief a sphere on a grid, evaluated and drawn
     * 	\param	onGrid			the grid, not owned
     * 	\param	sphereRadius	its radius (m)
     */
    PFSS_sphericalShape(SphericalGrid *onGrid, double sphereRadius);

    /*!	\brief whether a grid point is inside the sphere, its radius below the sphere's
     * 	\param	index	the point, SphericalGrid::getIndex()'s
     * 	\return	whether it is
     */
    [[nodiscard]] bool isInside(uint index) const override;

    void dump() const override;				/*!< \brief the base's lines, then the radius in r_sol						*/
};

#endif // SOURCESURFSHAPE_H
