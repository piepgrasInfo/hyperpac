#ifndef DELAUNAYSTEREOGRAPHIC_H
#define DELAUNAYSTEREOGRAPHIC_H

/*!	\file
 * 	\brief the spherical Delaunay triangulation in one include: the triangulation, its points and its triangles
 *
 * 	An umbrella header - it declares nothing of its own, the three includes are its purpose: SphericalDelaunyTriangulation
 * 	and MaglineTriangulation, DelPoint and its payloads, DelVert and its payloads. Parked: nothing includes it, and its
 * 	.cpp is not built; tests/test_delaunayStereographic.cpp compiles it, alone, so it stays self-contained. The plan
 * 	and the report are under refactor/units/src/delaunayStereographic/.
 */
#include "src/delaunayTriangulationSpherical.h"
#include "src/delaunayTriangulationUtils.h"
#include "src/delaunayVertex.h"

#endif // DELAUNAYSTEREOGRAPHIC_H
