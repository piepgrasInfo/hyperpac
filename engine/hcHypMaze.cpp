#include "engine/hcHypMaze.h"
#include "engine/hcConstants.h"
#include "engine/hcTools.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <string>

namespace {

constexpr double quarter = PI / 2.0;

// the unit's own random numbers (splitmix64), so that a seed makes the same maze with every standard library -
// the distributions and std::shuffle are the library's to define
class MazeRandom{
public:
    explicit MazeRandom(std::uint64_t seed) : state(seed * 0x9E3779B97F4A7C15ULL + 1) {}

    std::uint64_t next()
    {
        std::uint64_t z = (state += 0x9E3779B97F4A7C15ULL);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        return z ^ (z >> 31);
    }

private:
    std::uint64_t state;
};

// the number of runs of true in a cyclic pattern; a pattern all true counts as one
int runsOfTrue(const std::vector<bool> &f)
{
    const std::size_t n = f.size();
    int starts = 0;
    for(std::size_t a = 0; a < n; ++a)
        if(f[a] && !f[(a + n - 1) % n])
            ++starts;
    if(starts == 0 && n > 0 && f[0])
        return 1;
    return starts;
}

}   // namespace

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcHypTiling
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

double hcHypTiling::inradius()
{
    return std::acosh(std::cos(PI / perVertex) / std::sin(PI / sides));
}

double hcHypTiling::circumradius()
{
    return std::acosh(1.0 / (std::tan(PI / sides) * std::tan(PI / perVertex)));
}

double hcHypTiling::edgeLength()
{
    return 2.0 * std::acosh(std::cos(PI / sides) / std::sin(PI / perVertex));
}

double hcHypTiling::step()
{
    return 2.0 * inradius();
}

std::int64_t hcHypTiling::cellOf(const hcHypPoint &p, int dx, int dy)
{
    // cells of 0.25 in x and y of the hyperboloid: centres and corners lie a distance of 1 or more apart, which is
    // as far or farther in these coordinates, so a point and its match lie in the same cell or in neighbouring ones
    const auto cx = static_cast<std::int64_t>(std::floor(p.x * 4.0)) + dx;
    const auto cy = static_cast<std::int64_t>(std::floor(p.y * 4.0)) + dy;
    return (cx << 32) ^ (cy & 0xFFFFFFFFLL);
}

int hcHypTiling::find(const std::unordered_map<std::int64_t, std::vector<int>> &cells, const hcHypPoint &p, bool vertex) const
{
    for(int dx = -1; dx <= 1; ++dx)
        for(int dy = -1; dy <= 1; ++dy)
        {
            const auto it = cells.find(cellOf(p, dx, dy));
            if(it == cells.end())
                continue;
            for(const int i : it->second)
            {
                const hcHypPoint &q = vertex ? vertices[static_cast<std::size_t>(i)].pos : tiles[static_cast<std::size_t>(i)].centre;
                if(std::fabs(q.x - p.x) + std::fabs(q.y - p.y) + std::fabs(q.t - p.t) < 1e-7 * p.t)
                    return i;
            }
        }
    return -1;
}

hcHypTiling::hcHypTiling(double radius)
{
    std::array<hcHypIsometry, sides> across;    // from a tile's frame to its neighbour's across each edge
    for(int j = 0; j < sides; ++j)
        across[static_cast<std::size_t>(j)] = hcHypIsometry::translation(j * quarter, step());

    const hcHypPoint origin;
    tiles.push_back(hcHypTile{});
    tileCells[cellOf(origin)].push_back(0);

    for(std::size_t i = 0; i < tiles.size(); ++i)                  // breadth first, out to the radius
        for(int j = 0; j < sides; ++j)
        {
            const hcHypIsometry frame   = tiles[i].frame * across[static_cast<std::size_t>(j)];
            const hcHypPoint centre     = frame.origin();
            if(hypDistance(centre, origin) > radius || find(tileCells, centre, false) >= 0)
                continue;
            hcHypTile tile;
            tile.frame  = frame;
            tile.centre = centre;
            tileCells[cellOf(centre)].push_back(static_cast<int>(tiles.size()));
            tiles.push_back(tile);
        }

    for(std::size_t i = 0; i < tiles.size(); ++i)                  // the neighbours, and their shared edges
        for(int j = 0; j < sides; ++j)
        {
            const int n = find(tileCells, (tiles[i].frame * across[static_cast<std::size_t>(j)]).origin(), false);
            tiles[i].neighbour[static_cast<std::size_t>(j)] = n;
            if(n < 0)
                continue;
            const hcHypPoint mid = edgeMidpoint(static_cast<int>(i), j);
            int best = 0;
            for(int k = 1; k < sides; ++k)
                if(hypMinkowski(edgeMidpoint(n, k), mid) < hypMinkowski(edgeMidpoint(n, best), mid))
                    best = k;
            tiles[i].neighbourEdge[static_cast<std::size_t>(j)] = best;
        }

    const double R = circumradius();                               // the corners, each made once
    for(std::size_t i = 0; i < tiles.size(); ++i)
        for(int k = 0; k < sides; ++k)
        {
            const hcHypPoint p = tiles[i].frame(hypPolar(PI / 4.0 + k * quarter, R));
            int v = find(vertexCells, p, true);
            if(v < 0)
            {
                v = static_cast<int>(vertices.size());
                vertices.push_back(hcHypVertex{p, {}});
                vertexCells[cellOf(p)].push_back(v);
            }
            vertices[static_cast<std::size_t>(v)].tiles.push_back(static_cast<int>(i));
            tiles[i].vertex[static_cast<std::size_t>(k)] = v;
        }

    for(hcHypVertex &v : vertices)                                 // anticlockwise about each
    {
        const hcHypIsometry toVertex = hcHypIsometry::translationTo(v.pos).inverse();
        std::vector<std::pair<double, int>> byAngle;
        for(const int t : v.tiles)
        {
            const hcHypPoint c = toVertex(tiles[static_cast<std::size_t>(t)].centre);
            byAngle.emplace_back(std::atan2(c.y, c.x), t);
        }
        std::sort(byAngle.begin(), byAngle.end());
        for(std::size_t a = 0; a < byAngle.size(); ++a)
            v.tiles[a] = byAngle[a].second;
    }
}

hcHypPoint hcHypTiling::edgeMidpoint(int tile, int edge) const
{
    return tiles[static_cast<std::size_t>(tile)].frame(hypPolar(edge * quarter, inradius()));
}

int hcHypTiling::tileAt(const hcHypPoint &p, int hint) const
{
    int current = (hint >= 0 && static_cast<std::size_t>(hint) < tiles.size()) ? hint : 0;
    for(;;)
    {
        const hcHypTile &tile = tiles[static_cast<std::size_t>(current)];
        int best            = current;
        double bestProduct  = hypMinkowski(tile.centre, p);         // cosh of the distance: smaller is nearer
        for(int j = 0; j < sides; ++j)
        {
            const int n = tile.neighbour[static_cast<std::size_t>(j)];
            if(n >= 0)
            {
                const double product = hypMinkowski(tiles[static_cast<std::size_t>(n)].centre, p);
                if(product < bestProduct)
                {
                    bestProduct = product;
                    best        = n;
                }
            }
            else
            {
                const hcHypPoint missing = tile.frame(hypPolar(j * quarter, step()));
                if(hypMinkowski(missing, p) < bestProduct)
                    return -1;                                      // nearer to a tile that was not made
            }
        }
        if(best == current)
            return current;
        current = best;
    }
}

int hcHypTiling::tileWithCentre(const hcHypPoint &p) const
{
    return find(tileCells, p, false);
}

int hcHypTiling::quarterTurned(int tile) const
{
    return tileWithCentre(hcHypIsometry::rotation(quarter)(tiles[static_cast<std::size_t>(tile)].centre));
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcHypMaze
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcHypMaze::hcHypMaze(const Parameters &parameters) :
    tiling(parameters.radius + 2.2)     // beyond the maze: its walls are drawn in the tiles about its floor
{
    bool kept = false;
    for(std::uint32_t k = 0; k < 100 && !kept; ++k)
    {
        seedUsed = parameters.seed + k;
        carve(parameters, seedUsed);
        kept = rulesKept() && floorCount() >= minimumFloor;
    }
    if(!kept)
        PRINTERR("no seed from " + std::to_string(parameters.seed) + " made a maze that keeps the rules; the last kept");
    chooseSpecialTiles();
}

bool hcHypMaze::isFloor(int tile) const
{
    return tile >= 0 && cells[static_cast<std::size_t>(tile)] == hcMazeCell::floor;
}

bool hcHypMaze::blocks(int tile) const
{
    return !isFloor(tile);
}

bool hcHypMaze::inWall(const hcHypPoint &p, int hint) const
{
    return blocks(tiling.tileAt(p, hint));
}

int hcHypMaze::floorCount() const
{
    return static_cast<int>(std::count(cells.begin(), cells.end(), hcMazeCell::floor));
}

bool hcHypMaze::cornerKept(int vertex) const
{
    const hcHypVertex &v = tiling.vertices[static_cast<std::size_t>(vertex)];
    if(std::none_of(v.tiles.begin(), v.tiles.end(), [&](int t){ return isFloor(t); }))
        return true;
    if(v.tiles.size() != static_cast<std::size_t>(hcHypTiling::perVertex))
        return false;                                                   // floor at the edge of what was made
    std::vector<bool> walls;
    for(const int t : v.tiles)
        walls.push_back(blocks(t));
    return runsOfTrue(walls) == 1;                                      // not floor all round, the walls one run
}

void hcHypMaze::carve(const Parameters &parameters, std::uint32_t seed)
{
    const std::size_t N = tiling.tiles.size();
    const hcHypPoint origin;

    // solid wall within the radius, outside beyond it; the ring about the house - every tile that shares a corner
    // with it - floor
    cells.assign(N, hcMazeCell::outside);
    for(std::size_t i = 0; i < N; ++i)
        if(hypDistance(tiling.tiles[i].centre, origin) <= parameters.radius)
            cells[i] = hcMazeCell::wall;
    for(const int v : tiling.tiles[static_cast<std::size_t>(house)].vertex)
        for(const int t : tiling.vertices[static_cast<std::size_t>(v)].tiles)
            cells[static_cast<std::size_t>(t)] = hcMazeCell::floor;
    cells[static_cast<std::size_t>(house)] = hcMazeCell::house;

    MazeRandom random(seed);
    std::vector<int> floorTiles;
    for(std::size_t i = 0; i < N; ++i)
        if(isFloor(static_cast<int>(i)))
            floorTiles.push_back(static_cast<int>(i));

    const auto cornersKept = [&](const std::vector<int> &tiles)
    {
        for(const int t : tiles)
            for(const int v : tiling.tiles[static_cast<std::size_t>(t)].vertex)
                if(!cornerKept(v))
                    return false;
        return true;
    };
    // whether wall tiles could become floor, the corners about them keeping the rules
    const auto carvable = [&](const std::vector<int> &tiles, int t)
    {
        for(const int w : tiles)
            cells[static_cast<std::size_t>(w)] = hcMazeCell::floor;
        cells[static_cast<std::size_t>(t)] = hcMazeCell::floor;
        const bool ok = cornersKept({t});
        for(const int w : tiles)
            cells[static_cast<std::size_t>(w)] = hcMazeCell::wall;
        cells[static_cast<std::size_t>(t)] = hcMazeCell::wall;
        return ok;
    };

    for(int attempt = 0; attempt < parameters.attempts; ++attempt)
    {
        // a corridor from a floor tile into the wall, by the shortest way through the wall to other floor - found
        // breadth first, the neighbours in a random order, each tile carvable with the way to it - of two tiles or
        // more and at most `longest`
        const int start = floorTiles[random.next() % floorTiles.size()];
        const int first = tiling.tiles[static_cast<std::size_t>(start)].neighbour[random.next() % 4];
        if(first < 0 || cells[static_cast<std::size_t>(first)] != hcMazeCell::wall || !carvable({}, first))
            continue;
        std::unordered_map<int, int> cameFrom{{first, -1}};
        std::vector<int> layer{first};
        int last = -1;
        for(int length = 1; length <= parameters.longest && last < 0 && !layer.empty(); ++length)
        {
            std::vector<int> next;
            for(std::size_t l = 0; l < layer.size() && last < 0; ++l)
            {
                const int t = layer[l];
                std::vector<int> way;
                for(int w = t; w >= 0; w = cameFrom[w])
                    way.push_back(w);
                std::array<int, 4> order{0, 1, 2, 3};
                for(std::size_t i = 4; i > 1; --i)
                    std::swap(order[i - 1], order[random.next() % i]);
                for(const int j : order)
                {
                    const int n = tiling.tiles[static_cast<std::size_t>(t)].neighbour[static_cast<std::size_t>(j)];
                    if(n < 0 || n == start)
                        continue;
                    if(isFloor(n) && length >= 2)
                    {
                        last = t;
                        break;
                    }
                    if(cells[static_cast<std::size_t>(n)] == hcMazeCell::wall && cameFrom.find(n) == cameFrom.end()
                       && carvable(way, n))
                    {
                        cameFrom[n] = t;
                        next.push_back(n);
                    }
                }
            }
            layer = next;
        }
        if(last < 0)
            continue;

        // carved, with its images under the quarter turns: the maze stays symmetric about the house
        std::vector<int> changed;
        for(int t = last; t >= 0; t = cameFrom[t])
            for(int q = 0, u = t; q < 4 && u >= 0; ++q, u = tiling.quarterTurned(u))
                if(cells[static_cast<std::size_t>(u)] == hcMazeCell::wall)
                {
                    cells[static_cast<std::size_t>(u)] = hcMazeCell::floor;
                    changed.push_back(u);
                }
        bool ok = cornersKept(changed);
        for(std::size_t c = 0; c < changed.size() && ok; ++c)
        {
            int floorNeighbours = 0;
            for(const int n : tiling.tiles[static_cast<std::size_t>(changed[c])].neighbour)
                floorNeighbours += isFloor(n);
            ok = floorNeighbours >= 2;
        }
        if(ok)
            floorTiles.insert(floorTiles.end(), changed.begin(), changed.end());
        else
            for(const int t : changed)
                cells[static_cast<std::size_t>(t)] = hcMazeCell::wall;
    }
}

bool hcHypMaze::rulesKept() const
{
    const std::size_t N = tiling.tiles.size();
    for(std::size_t v = 0; v < tiling.vertices.size(); ++v)
        if(!cornerKept(static_cast<int>(v)))
            return false;

    int first = -1, count = 0;
    for(std::size_t i = 0; i < N; ++i)
    {
        if(!isFloor(static_cast<int>(i)))
            continue;
        ++count;
        if(first < 0)
            first = static_cast<int>(i);
        int floorNeighbours = 0;
        for(const int n : tiling.tiles[i].neighbour)
            floorNeighbours += isFloor(n);
        if(floorNeighbours < 2)
            return false;
    }
    if(first < 0)
        return false;

    std::vector<bool> reached(N, false);
    std::vector<int> stack{first};
    reached[static_cast<std::size_t>(first)] = true;
    int seen = 1;
    while(!stack.empty())
    {
        const int a = stack.back();
        stack.pop_back();
        for(const int b : tiling.tiles[static_cast<std::size_t>(a)].neighbour)
            if(isFloor(b) && !reached[static_cast<std::size_t>(b)])
            {
                reached[static_cast<std::size_t>(b)] = true;
                ++seen;
                stack.push_back(b);
            }
    }
    return seen == count;
}

void hcHypMaze::chooseSpecialTiles()
{
    const hcHypTile &h = tiling.tiles[static_cast<std::size_t>(house)];
    doorTile = h.neighbour[static_cast<std::size_t>(doorEdge)];

    // below the house: the ring's tile, and the one beyond it if that is floor
    const int below     = h.neighbour[3];
    const int back      = h.neighbourEdge[3];
    const int further   = tiling.tiles[static_cast<std::size_t>(below)].neighbour[static_cast<std::size_t>((back + 2) % 4)];
    playerStart = isFloor(further) ? further : below;

    // the power pellets: four floor tiles under the quarter turn, well out, nearest the diagonal
    std::vector<std::pair<double, int>> candidates;
    double outermost = 0.0;
    const hcHypPoint origin;
    for(std::size_t i = 0; i < tiling.tiles.size(); ++i)
        if(isFloor(static_cast<int>(i)))
            outermost = std::max(outermost, hypDistance(tiling.tiles[i].centre, origin));
    for(std::size_t i = 0; i < tiling.tiles.size(); ++i)
    {
        const hcHypPoint &c = tiling.tiles[i].centre;
        const double d = hypDistance(c, origin);
        if(!isFloor(static_cast<int>(i)) || d < 0.55 * outermost || d > 0.8 * outermost)
            continue;
        const double offDiagonal = std::fabs(std::remainder(std::atan2(c.y, c.x) - PI / 4.0, quarter));
        candidates.emplace_back(offDiagonal + 0.01 * d, static_cast<int>(i));
    }
    std::sort(candidates.begin(), candidates.end());
    for(const auto &candidate : candidates)
    {
        std::array<int, 4> orbit{candidate.second, -1, -1, -1};
        bool ok = true;
        for(std::size_t q = 1; q < 4 && ok; ++q)
        {
            orbit[q] = tiling.quarterTurned(orbit[q - 1]);
            ok = isFloor(orbit[q]);
        }
        if(ok)
        {
            powerTiles = orbit;
            return;
        }
    }
}

std::vector<hcHypMaze::Boundary> hcHypMaze::boundaries(std::vector<std::vector<int>> &nearby) const
{
    // every edge between floor and what blocks, anticlockwise about the floor tile: the floor to its left
    std::vector<Boundary> result;
    std::vector<std::vector<int>> ofTile(tiling.tiles.size());
    for(std::size_t f = 0; f < tiling.tiles.size(); ++f)
    {
        if(!isFloor(static_cast<int>(f)))
            continue;
        const hcHypTile &tile = tiling.tiles[f];
        for(int j = 0; j < hcHypTiling::sides; ++j)
        {
            const int n = tile.neighbour[static_cast<std::size_t>(j)];
            if(!blocks(n))
                continue;
            const hcHypPoint &a = tiling.vertices[static_cast<std::size_t>(tile.vertex[static_cast<std::size_t>((j + 3) % 4)])].pos;
            const hcHypPoint &b = tiling.vertices[static_cast<std::size_t>(tile.vertex[static_cast<std::size_t>(j)])].pos;
            ofTile[f].push_back(static_cast<int>(result.size()));
            result.push_back({hcHypSegment(a, b), static_cast<int>(f), n, n == house && static_cast<int>(f) == doorTile});
        }
    }
    // near a tile: the boundaries of the floor tiles that share a corner with it - a point within the offset of a
    // boundary lies in a tile beside it, and every boundary within twice the offset is among these
    nearby.assign(tiling.tiles.size(), {});
    for(std::size_t t = 0; t < tiling.tiles.size(); ++t)
        for(const int v : tiling.tiles[t].vertex)
            for(const int u : tiling.vertices[static_cast<std::size_t>(v)].tiles)
                for(const int b : ofTile[static_cast<std::size_t>(u)])
                    if(std::find(nearby[t].begin(), nearby[t].end(), b) == nearby[t].end())
                        nearby[t].push_back(b);
    return result;
}

std::vector<hcHypMaze::Outline> hcHypMaze::outlines(double offset) const
{
    std::vector<std::vector<int>> nearbyOf;
    const std::vector<Boundary> boundaries = this->boundaries(nearbyOf);

    const double cap        = quarter * std::sinh(offset);              // a quarter of the circle about a corner
    std::vector<Outline> result;
    for(const Boundary &boundary : boundaries)
    {
        const hcHypSegment &s   = boundary.segment;
        const double along      = s.length * std::cosh(offset);         // the equidistant curve beside the edge
        const double total      = 2.0 * cap + along;

        const std::vector<int> &nearby = nearbyOf[static_cast<std::size_t>(boundary.floorTile)];

        // the wall side's half of the curve at the offset about the edge: a quarter circle about its start, the
        // equidistant curve, a quarter circle about its end; u from 0 to 1 by length
        const hcHypIsometry atEnd = s.frame * hcHypIsometry::translation(0.0, s.length);
        const auto path = [&](double u) -> hcHypPoint
        {
            const double a = u * total;
            if(a < cap)
                return s.frame(hypPolar(PI + quarter * a / cap, offset));
            if(a < cap + along)
                return s.offsetPoint((a - cap) / along, -offset);
            return atEnd(hypPolar(-quarter + quarter * (a - cap - along) / cap, offset));
        };
        // on the outline: in a wall, and no boundary edge nearer than the offset
        const auto onOutline = [&](double u)
        {
            const hcHypPoint p = path(u);
            if(!inWall(p, boundary.wallTile >= 0 ? boundary.wallTile : boundary.floorTile))
                return false;
            return std::all_of(nearby.begin(), nearby.end(), [&](int b)
            {
                return boundaries[static_cast<std::size_t>(b)].segment.distance(p) >= offset * (1.0 - 1e-6);
            });
        };
        // where the curve enters or leaves the outline, between a parameter on it and one off it
        const auto edgeOf = [&](double on, double off)
        {
            for(int k = 0; k < 14; ++k)
            {
                const double mid = 0.5 * (on + off);
                (onOutline(mid) ? on : off) = mid;
            }
            return on;
        };

        const int samples = std::max(12, static_cast<int>(std::ceil(total / 0.03)));
        Outline current;
        current.door = boundary.door;
        bool previous = false;
        for(int k = 0; k <= samples; ++k)
        {
            const double u  = static_cast<double>(k) / samples;
            const bool on   = onOutline(u);
            if(on && !previous && k > 0)
                current.points.push_back(path(edgeOf(u, static_cast<double>(k - 1) / samples)));
            if(on)
                current.points.push_back(path(u));
            if(!on && previous)
            {
                current.points.push_back(path(edgeOf(static_cast<double>(k - 1) / samples, u)));
                result.push_back(current);
                current.points.clear();
            }
            previous = on;
        }
        if(current.points.size() > 1)
            result.push_back(current);
    }
    return result;
}

std::vector<hcHypMaze::Fan> hcHypMaze::wallFills(double offset) const
{
    std::vector<std::vector<int>> nearbyOf;
    const std::vector<Boundary> boundaries = this->boundaries(nearbyOf);
    const double r = hcHypTiling::inradius();
    constexpr int rays = 32;

    std::vector<Fan> result;
    for(std::size_t t = 0; t < tiling.tiles.size(); ++t)
    {
        if(isFloor(static_cast<int>(t)))
            continue;
        const bool nearFloor = std::any_of(tiling.tiles[t].vertex.begin(), tiling.tiles[t].vertex.end(), [&](int v)
        {
            const std::vector<int> &about = tiling.vertices[static_cast<std::size_t>(v)].tiles;
            return std::any_of(about.begin(), about.end(), [&](int u){ return isFloor(u); });
        });
        if(!nearFloor)
            continue;
        const hcHypTile &tile           = tiling.tiles[t];
        const std::vector<int> &nearby  = nearbyOf[t];
        const auto farEnough = [&](const hcHypPoint &p)
        {
            return std::all_of(nearby.begin(), nearby.end(), [&](int b)
            {
                return boundaries[static_cast<std::size_t>(b)].segment.distance(p) >= offset;
            });
        };

        // along a ray from the centre to the tile's edge - tanh r = tanh s cos phi in the right triangle of the
        // inradius - as far as the floor stays the offset away
        struct Ray{ double angle; double reach; bool whole; hcHypPoint at; };
        const auto ray = [&](double angle)
        {
            const double phi    = std::remainder(angle, quarter);
            const double edge   = std::atanh(std::tanh(r) / std::cos(phi));
            const auto at       = [&](double s){ return tile.frame(hypPolar(angle, s)); };
            if(farEnough(at(edge)))
                return Ray{angle, edge, true, at(edge)};
            double inside = 0.0, outside = edge;
            for(int b = 0; b < 16; ++b)
            {
                const double mid = 0.5 * (inside + outside);
                (farEnough(at(mid)) ? inside : outside) = mid;
            }
            return Ray{angle, inside, false, at(inside)};
        };
        // between two rays another where the rim changes quickly: where it leaves the edge, or bends
        const std::function<void(const Ray &, const Ray &, int, std::vector<hcHypPoint> &)> refine =
            [&](const Ray &a, const Ray &b, int depth, std::vector<hcHypPoint> &rim)
        {
            if(depth < 4 && (a.whole != b.whole || std::fabs(a.reach - b.reach) > 0.02))
            {
                const Ray mid = ray(0.5 * (a.angle + b.angle));
                refine(a, mid, depth + 1, rim);
                rim.push_back(mid.at);
                refine(mid, b, depth + 1, rim);
            }
        };

        Fan fan;
        fan.centre = tile.centre;
        Ray previous = ray(0.0);
        fan.rim.push_back(previous.at);
        for(int k = 1; k <= rays; ++k)
        {
            const Ray current = ray(2.0 * PI * k / rays);
            refine(previous, current, 0, fan.rim);
            fan.rim.push_back(current.at);
            previous = current;
        }
        result.push_back(fan);
    }
    return result;
}

std::vector<hcHypMaze::Outline> hcHypMaze::floorEdges() const
{
    std::vector<Outline> result;
    for(std::size_t f = 0; f < tiling.tiles.size(); ++f)
    {
        if(!isFloor(static_cast<int>(f)))
            continue;
        const hcHypTile &tile = tiling.tiles[f];
        for(int j = 0; j < hcHypTiling::sides; ++j)
        {
            const int n = tile.neighbour[static_cast<std::size_t>(j)];
            if(isFloor(n) && n < static_cast<int>(f))
                continue;                                               // drawn from the other side
            const hcHypPoint &a = tiling.vertices[static_cast<std::size_t>(tile.vertex[static_cast<std::size_t>((j + 3) % 4)])].pos;
            const hcHypPoint &b = tiling.vertices[static_cast<std::size_t>(tile.vertex[static_cast<std::size_t>(j)])].pos;
            Outline edge;
            for(int k = 0; k <= 12; ++k)
                edge.points.push_back(hypLerp(a, b, k / 12.0));
            result.push_back(edge);
        }
    }
    return result;
}
