#ifndef HCSPHERE_H
#define HCSPHERE_H

/*!	\file
 * 	\brief spheres in n dimensions: an hcCircle under the name the sphere intersections take
 */

#include "engine/hcHostDevice.h"
#include "engine/math/hcCircle.h"
#include "engine/math/hcVec.h"

#include <cstdio>

/*!	\brief a sphere: a centre and a radius
 * 	\tparam	dim		the dimension of the space
 *
 * 	Adds nothing to hcCircle but its name, which is what hcLine3D::intersectsSphere3D() and
 * 	hcLine3D::getIntersectionsWithSphere() take. A value type: rule of zero, trivially copyable; the
 * 	radius is a float (see engine/math/hcCircle.h).
 */
template<uint dim>
class hcSphere : public hcCircle<dim>{
public:

      hcSphere() = default;					/*!< \brief radius 0 at the origin		*/

      /*!	\brief a sphere from centre and radius
       * 	\param	centre	the centre
       * 	\param	r		the radius
       */
      HC_HOST_DEVICE hcSphere(const Vec<dim, hcFloat> &centre, float r);

      /*!	\brief sets centre and radius
       * 	\param	centre	the centre
       * 	\param	r		the radius
       */
      HC_HOST_DEVICE void init(const Vec<dim, hcFloat> &centre, float r);

      /*!	\brief prints "Dumping hcSphere:", then centre and radius, to stdout	*/
      HC_HOST_DEVICE void dump() const;
};

template<uint dim>
hcSphere<dim>::hcSphere(const Vec<dim, hcFloat> &centre, float r) :
    hcCircle<dim>(centre, r)
{}

template<uint dim>
void hcSphere<dim>::init(const Vec<dim, hcFloat> &centre, float r){

    hcCircle<dim>::init(centre, r);
}

template<uint dim>
void hcSphere<dim>::dump() const{

    printf("Dumping hcSphere:\n");
    hcCircle<dim>::dump();
}

#endif
