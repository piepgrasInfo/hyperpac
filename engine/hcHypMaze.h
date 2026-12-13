#ifndef HCHYPMAZE_H
#define HCHYPMAZE_H

/*!	\file
 * 	\brief a maze in the hyperbolic plane: the {4,5} tiling it is cut from, the maze's floor and walls, and the walls
 * 		   as curves and areas of the plane
 *
 * 	**The tiling** is {4,5}: squares, five about each vertex. A square of the hyperbolic plane with corners of 72°
 * 	instead of 90°: its inradius r has cosh r = cos(pi/5) / sin(pi/4), r = 0.5306; its corners lie at R with cosh R =
 * 	cot(pi/4) cot(pi/5), R = 0.8425; its edges are 1.2537 long; a step from one centre to the next is 2r = 1.0613. A
 * 	path from centre to centre across opposite edges is a geodesic, and a walk round a vertex closes after five
 * 	quarter turns, not four: the plane's curvature, seen in the tiles.
 *
 * 	**The maze** is cut from the tiles within a radius of the central tile, the hunters' house of the game
 * 	(hcMazeChase). Every tile is floor or wall, and the floor keeps three rules: at every corner the walls are one
 * 	contiguous run and not none - so a corridor is one tile wide (with five tiles about a corner there is no second
 * 	lane beside it) and two walls never touch at a corner only, which would leave a gap that looks passable and is
 * 	not; every floor tile has two floor neighbours or more - no dead ends; the floor is connected. A corridor that turns
 * 	round the corner of a wall passes four of the five tiles about it: this is where the plane shows in the maze, and
 * 	no rule can forbid it - a wall block whose corners each had two of its tiles would have no end.
 *
 * 	**How it is made** (carve()): solid wall within the radius, the ring of floor about the house, and then corridors
 * 	carved from floor through the wall to other floor, by the shortest way the rules allow, each with its three
 * 	images under the quarter turns about the house - the maze is symmetric. The same parameters make the same maze:
 * 	the random numbers are the unit's own.
 *
 * 	**What is drawn of the walls** are curves at a distance from the floor, inside the walls (outlines()): along an edge
 * 	an equidistant curve of its geodesic - a hypercycle, not a geodesic itself -, about a corner of the floor an arc of
 * 	a hyperbolic circle; found as the boundary of the floor's neighbourhood of that radius, they are true curves of the
 * 	plane wherever they are drawn. The area inside them, near the floor, comes as fans of triangles (wallFills()).
 */

#include "engine/math/hcHyperbolic.h"

#include <array>
#include <cstdint>
#include <unordered_map>
#include <vector>

/*!	\brief a square of the {4,5} tiling
 *
 * 	Edge j lies across the direction j pi/2 of the tile's frame, its midpoint at the inradius; vertex k at pi/4 + k pi/2,
 * 	between edge k and edge k + 1: edge j runs from vertex j - 1 to vertex j, anticlockwise about the centre.
 */
struct hcHypTile{
    hcHypIsometry frame;                        /*!< \brief carries the tile about the origin, edge for edge, to this one	*/
    hcHypPoint centre;                          /*!< \brief its centre: frame's image of the origin							*/
    std::array<int, 4> neighbour{-1, -1, -1, -1};      /*!< \brief the tile across each edge; -1 where none was made			*/
    std::array<int, 4> neighbourEdge{-1, -1, -1, -1};  /*!< \brief that tile's edge which is the shared one					*/
    std::array<int, 4> vertex{-1, -1, -1, -1};         /*!< \brief its corners, as indices of hcHypTiling::vertices			*/
};

/*!	\brief a vertex of the tiling: where five tiles meet	*/
struct hcHypVertex{
    hcHypPoint pos;                             /*!< \brief where it is														*/
    std::vector<int> tiles;                     /*!< \brief the tiles about it, anticlockwise; fewer than five at the
                                                 *          rim of what was made									*/
};

/*!	\brief the {4,5} tiling within a radius of the origin, with its tiles' neighbours and vertices
 *
 * 	Tile 0 lies about the origin, with the identity as its frame; the rest follow breadth first. Made once; a value
 * 	type that is copied rarely.
 */
class hcHypTiling{
public:

    static constexpr int sides      = 4;        /*!< \brief a tile's edges												*/
    static constexpr int perVertex  = 5;        /*!< \brief the tiles about a vertex										*/

    std::vector<hcHypTile> tiles;               /*!< \brief the tiles, tile 0 about the origin							*/
    std::vector<hcHypVertex> vertices;          /*!< \brief their corners													*/

    /*!	\brief the tiling about the origin
     * 	\param	radius	every tile whose centre lies this near the origin is made
     */
    explicit hcHypTiling(double radius);

    static double inradius();                   /*!< \brief from a centre to an edge's midpoint: 0.5306				*/
    static double circumradius();               /*!< \brief from a centre to a corner: 0.8425							*/
    static double edgeLength();                 /*!< \brief an edge: 1.2537												*/
    static double step();                       /*!< \brief from a centre to a neighbour's, twice the inradius: 1.0613	*/

    /*!	\brief the midpoint of an edge
     * 	\param	tile	the tile
     * 	\param	edge	its edge, 0 to 3
     * 	\return	the point
     */
    [[nodiscard]] hcHypPoint edgeMidpoint(int tile, int edge) const;

    /*!	\brief the tile a point lies in: the one whose centre is nearest, found walking from a tile nearby
     * 	\param	p		the point
     * 	\param	hint	where the walk starts; any tile does, a near one is quicker
     * 	\return	the tile; -1 when the nearest centre lies beyond what was made
     */
    [[nodiscard]] int tileAt(const hcHypPoint &p, int hint = 0) const;

    /*!	\brief the tile whose centre is at a point
     * 	\param	p	the point
     * 	\return	the tile; -1 if none was made there
     */
    [[nodiscard]] int tileWithCentre(const hcHypPoint &p) const;

    /*!	\brief a tile's image under the quarter turn about the origin
     * 	\param	tile	the tile
     * 	\return	the image's index; -1 if it was not made
     */
    [[nodiscard]] int quarterTurned(int tile) const;

private:

    std::unordered_map<std::int64_t, std::vector<int>> tileCells;      // tiles by the cell of their centre
    std::unordered_map<std::int64_t, std::vector<int>> vertexCells;    // vertices by theirs

    static std::int64_t cellOf(const hcHypPoint &p, int dx = 0, int dy = 0);
    int find(const std::unordered_map<std::int64_t, std::vector<int>> &cells, const hcHypPoint &p, bool vertex) const;
};

/*!	\brief what a tile of the maze is	*/
enum class hcMazeCell : std::uint8_t{
    outside,    /*!< \brief beyond the maze: wall all the way							*/
    floor,      /*!< \brief a corridor: the player and the hunters move here			*/
    wall,       /*!< \brief a wall inside the maze										*/
    house       /*!< \brief the hunters' house at the centre: wall, with a door			*/
};

/*!	\brief a maze cut from the {4,5} tiling (file documentation)	*/
class hcHypMaze{
public:

    /*!	\brief what the maze is made from	*/
    struct Parameters{
        double radius       = 5.0;      /*!< \brief the maze's radius about the house; a corridor from the ring and
                                         *          back is ten tiles long, and fits from 4.5 on						*/
        std::uint32_t seed  = 1;        /*!< \brief the first seed tried: the first that makes a maze that keeps the
                                         *          rules and has \c minimumFloor tiles is taken					*/
        int attempts        = 6000;     /*!< \brief how many corridors to try to carve								*/
        int longest         = 14;       /*!< \brief the longest corridor tried, tiles								*/
    };

    static constexpr int minimumFloor = 40;    /*!< \brief fewer floor tiles make no maze: the next seed is tried	*/

    /*!	\brief a curve to draw: a polyline of points of the plane	*/
    struct Outline{
        std::vector<hcHypPoint> points; /*!< \brief its points, in order												*/
        bool door = false;              /*!< \brief whether it is the house's door									*/
    };

    hcHypTiling tiling;                 /*!< \brief the tiles it is cut from											*/
    std::vector<hcMazeCell> cells;      /*!< \brief what each tile of \c tiling is										*/
    int house           = 0;            /*!< \brief the house's tile: tile 0, at the origin								*/
    int doorEdge        = 1;            /*!< \brief the house's edge that is its door									*/
    int doorTile        = -1;           /*!< \brief the floor tile before the door										*/
    int playerStart     = -1;           /*!< \brief where the player starts: below the house								*/
    std::array<int, 4> powerTiles{-1, -1, -1, -1};     /*!< \brief the tiles of the four power pellets				*/
    std::uint32_t seedUsed = 0;         /*!< \brief the seed the maze was made with										*/

    /*!	\brief the maze (file documentation)
     * 	\param	parameters	its radius, seed and corridors
     *
     * 	Seeds are tried from \c parameters.seed on until a maze keeps every rule (rulesKept()) and has
     * 	\c minimumFloor tiles; one hundred are tried at most, and the last is kept, reported, if none does.
     */
    explicit hcHypMaze(const Parameters &parameters);

    /*!	\brief whether a tile is floor
     * 	\param	tile	the tile; -1 is outside
     * 	\return	true for floor
     */
    [[nodiscard]] bool isFloor(int tile) const;

    /*!	\brief whether a tile blocks: wall, house, outside, or not made
     * 	\param	tile	the tile; -1 blocks
     * 	\return	true unless it is floor
     */
    [[nodiscard]] bool blocks(int tile) const;

    /*!	\brief whether a point lies in a wall: in a tile that blocks
     * 	\param	p		the point
     * 	\param	hint	a tile near it
     * 	\return	true in wall, house or outside
     */
    [[nodiscard]] bool inWall(const hcHypPoint &p, int hint) const;

    /*!	\brief the floor tiles' number	*/
    [[nodiscard]] int floorCount() const;

    /*!	\brief whether the maze keeps the rules of the file documentation: at every corner the walls one run, and not
     * 		   none; two floor neighbours or more for every floor tile; the floor connected
     * 	\return	true if it keeps them all
     */
    [[nodiscard]] bool rulesKept() const;

    /*!	\brief the walls' outlines at a distance from the floor (file documentation)
     * 	\param	offset	the distance, less than the inradius
     * 	\return	the curves; the door's marked
     */
    [[nodiscard]] std::vector<Outline> outlines(double offset) const;

    /*!	\brief a filled part of a wall: a fan of triangles from a point to a closed rim	*/
    struct Fan{
        hcHypPoint centre;              /*!< \brief the fan's centre: the centre of a tile that blocks				*/
        std::vector<hcHypPoint> rim;    /*!< \brief its rim, anticlockwise, closed: the last point is the first		*/
    };

    /*!	\brief the inside of the walls near the floor, up to their outlines at a distance from it: a fan for each tile
     * 		   that blocks and shares a corner with floor, its rim on the outline where the floor is near and on the
     * 		   tile's edge where it is not. Drawn twice - at the outline's distance in the walls' colour, then further in,
     * 		   less than the inradius, in the background's - it leaves a band of even width along the floor
     * 	\param	offset	the distance from the floor
     * 	\return	the fans
     */
    [[nodiscard]] std::vector<Fan> wallFills(double offset) const;

    /*!	\brief the edges of the floor's tiles, each once, as geodesic polylines: the tiling, drawn faintly
     * 	\return	the curves
     */
    [[nodiscard]] std::vector<Outline> floorEdges() const;

private:

    // an edge between floor and what blocks, anticlockwise about its floor tile - the floor to its left
    struct Boundary{
        hcHypSegment segment;
        int floorTile   = -1;
        int wallTile    = -1;
        bool door       = false;
    };

    // the boundaries, and for each tile those of the floor tiles that share a corner with it: a point within less
    // than the inradius of a boundary lies in a tile beside it, and every boundary that near it is among these
    std::vector<Boundary> boundaries(std::vector<std::vector<int>> &nearby) const;
    bool cornerKept(int vertex) const;      // the walls about a corner one run, and not none - if it touches floor
    void carve(const Parameters &parameters, std::uint32_t seed);
    void chooseSpecialTiles();
};

#endif // HCHYPMAZE_H
