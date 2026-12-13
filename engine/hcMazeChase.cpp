#include "engine/hcMazeChase.h"
#include "engine/hcConstants.h"

#include <algorithm>
#include <cmath>

namespace {

constexpr double quarter        = PI / 2.0;
constexpr double readyTime      = 2.0;      // seconds of READY before the chase
constexpr double dyingTime      = 1.6;      // of the player's end
constexpr double clearedTime    = 2.0;      // of LEVEL CLEAR
constexpr double leaveTime      = 1.2;      // of a hunter's way out of the house
constexpr double enterTime      = 0.6;      // of its eyes' way in
constexpr double spotRadius     = 0.28;     // how far from the house's centre the hunters wait in it
constexpr double maxFrame       = 0.1;      // the longest frame that moves things: a stall does not tunnel through

constexpr double wallOffset     = 0.08;     // the walls' line from the floor
constexpr double innerOffset    = 0.16;     // their second line
constexpr double hollowOffset   = 0.42;     // where the walls' band ends
constexpr double houseOffset    = 0.2;      // and the house's

// the disc's colour, what is cut out of the walls' band again, and the colours of what is drawn
using Colour = std::array<std::uint8_t, 4>;
constexpr Colour discColour     {14, 14, 22, 255};
constexpr Colour gridColour     {48, 40, 78, 255};
constexpr Colour bandColour     {16, 58, 70, 255};
constexpr Colour lineColour     {70, 235, 225, 255};
constexpr Colour innerColour    {40, 140, 140, 255};
constexpr Colour doorColour     {255, 120, 200, 255};
constexpr Colour pelletColour   {255, 205, 150, 255};
constexpr Colour playerColour   {255, 205, 40, 255};
constexpr Colour eyeColour      {245, 245, 255, 255};
constexpr Colour pupilColour    {20, 30, 90, 255};
constexpr Colour scaredColour   {120, 110, 255, 255};
constexpr Colour flashColour    {235, 235, 255, 255};
constexpr Colour scaredPupilColour{255, 140, 160, 255};
constexpr std::array<Colour, 4> hunterColours{{
    {235, 50, 50, 255},     // hound
    {225, 70, 225, 255},    // lurker
    {70, 150, 255, 255},    // mirror
    {130, 230, 60, 255}     // drifter
}};

// the house's spots: the hound starts outside, the lurker in the middle, the mirror left, the drifter right
constexpr std::array<double, 4> spotAngle{0.0, 0.0, PI, 0.0};
constexpr std::array<double, 4> spotDistance{0.0, 0.0, spotRadius, spotRadius};
constexpr std::array<double, 4> releaseTime{0.0, 1.0, 4.0, 7.0};

// chase and scatter: scatter first, the last chase without end
constexpr std::array<double, 7> schedule{7.0, 20.0, 7.0, 20.0, 5.0, 20.0, 5.0};

int wrap4(int k)
{
    return ((k % 4) + 4) % 4;
}

double angleBetween(double a, double b)
{
    return std::fabs(std::remainder(a - b, 2.0 * PI));
}

// the layers of a frame, filled in the order they are drawn, with the camera that places the plane in them
class Painter{
public:
    Painter(const hcHypIsometry &view, double from, double scaleX, double scaleY) :
        camera(view), viewpoint(from), sx(scaleX), sy(scaleY),
        farther(std::log((1.0 + from) / 2.0))
    {}

    // the layer to add to: the last one if it has the colour and the primitive, else a new one - layers are drawn in
    // order, and what is drawn later covers what was drawn before
    hcMazeLayer &layer(const Colour &colour, bool triangles)
    {
        if(layers.empty() || layers.back().colour != colour || layers.back().triangles != triangles)
            layers.push_back(hcMazeLayer{triangles, colour, {}, {}});
        return layers.back();
    }

    // a point of the plane, as the camera sees it, into a layer: its index
    unsigned int vertex(hcMazeLayer &l, const hcHypPoint &p) const
    {
        const auto uv = hypProject(camera(p), viewpoint);
        l.xy.push_back(static_cast<float>(uv[0] * sx));
        l.xy.push_back(static_cast<float>(uv[1] * sy));
        return static_cast<unsigned int>(l.xy.size() / 2 - 1);
    }

    // whether a point is as good as at the rim, as the camera sees it: as near it in every view as at \c cut in the
    // Poincaré disc's - near the rim 1 - r is 2 (1 + s) e^-d, so the cut moves out by ln((1 + s) / 2)
    bool beyond(const hcHypPoint &p, double cut = 5.5) const
    {
        return camera(p).t > std::cosh(cut + farther);
    }

    void polyline(const Colour &colour, const std::vector<hcHypPoint> &points)
    {
        if(points.size() < 2 || std::all_of(points.begin(), points.end(), [&](const hcHypPoint &p){ return beyond(p); }))
            return;
        hcMazeLayer &l = layer(colour, false);
        unsigned int previous = vertex(l, points[0]);
        for(std::size_t i = 1; i < points.size(); ++i)
        {
            const unsigned int current = vertex(l, points[i]);
            l.indices.push_back(previous);
            l.indices.push_back(current);
            previous = current;
        }
    }

    void fan(const Colour &colour, const hcHypPoint &centre, const std::vector<hcHypPoint> &rim)
    {
        if(rim.size() < 3 || beyond(centre, 6.0))
            return;
        hcMazeLayer &l = layer(colour, true);
        const unsigned int c = vertex(l, centre);
        unsigned int previous = vertex(l, rim[0]);
        for(std::size_t i = 1; i < rim.size(); ++i)
        {
            const unsigned int current = vertex(l, rim[i]);
            l.indices.insert(l.indices.end(), {c, previous, current});
            previous = current;
        }
    }

    // a marker about a point - a pellet, the player, a hunter - made in local coordinates and drawn upright and
    // round on the screen, at the scale a small circle about the point has across: 1 / (s + t) - the largest a disc
    // can give a distant region, and the Poincaré disc's exactly. Zoomed out, the view stretches the plane outwards
    // (the file documentation of hcHyperbolic: hypProject()); the markers are not stretched with it
    void shape(const Colour &colour, const hcHypPoint &at, const std::vector<std::array<double, 2>> &outline,
               double turn = 0.0, double scale = 1.0)
    {
        if(beyond(at, 6.0) || outline.size() < 3)
            return;
        const hcHypPoint viewed  = camera(at);
        const auto centre        = hypProject(viewed, viewpoint);
        const double k           = scale / (viewpoint + viewed.t);
        const double c           = std::cos(turn), s = std::sin(turn);
        hcMazeLayer &l = layer(colour, true);
        const auto put = [&](double x, double y)
        {
            l.xy.push_back(static_cast<float>((centre[0] + k * (c * x - s * y)) * sx));
            l.xy.push_back(static_cast<float>((centre[1] + k * (s * x + c * y)) * sy));
            return static_cast<unsigned int>(l.xy.size() / 2 - 1);
        };
        double cx = 0.0, cy = 0.0;
        for(const auto &p : outline)
        {
            cx += p[0];
            cy += p[1];
        }
        const unsigned int middle   = put(cx / static_cast<double>(outline.size()), cy / static_cast<double>(outline.size()));
        const unsigned int first    = put(outline[0][0], outline[0][1]);
        unsigned int previous       = first;
        for(std::size_t i = 1; i <= outline.size(); ++i)
        {
            const unsigned int current = i < outline.size() ? put(outline[i][0], outline[i][1]) : first;
            l.indices.insert(l.indices.end(), {middle, previous, current});
            previous = current;
        }
    }

    // the screen angle, in the disc, of a direction at a frame's origin
    double screenAngle(const hcHypIsometry &frame, double direction) const
    {
        const auto a = hypProject(camera(frame.origin()), viewpoint);
        const auto b = hypProject(camera(frame(hypPolar(direction, 0.01))), viewpoint);
        return std::atan2(b[1] - a[1], b[0] - a[0]);
    }

    std::vector<hcMazeLayer> layers;

private:
    hcHypIsometry camera;
    double viewpoint;   // where the hyperboloid is seen from: (0, 0, -viewpoint)
    double sx, sy;
    double farther;     // how much farther out the rim begins than in the Poincaré disc
};

std::vector<std::array<double, 2>> circle(double radius, double cx = 0.0, double cy = 0.0, int n = 14)
{
    std::vector<std::array<double, 2>> points;
    for(int k = 0; k < n; ++k)
    {
        const double a = 2.0 * PI * k / n;
        points.push_back({cx + radius * std::cos(a), cy + radius * std::sin(a)});
    }
    return points;
}

}   // namespace

hcMazeChase::hcMazeChase(const hcHypMaze::Parameters &parameters) :
    mazeData(parameters)
{
    outline         = mazeData.outlines(wallOffset);
    innerOutline    = mazeData.outlines(innerOffset);
    band            = mazeData.wallFills(wallOffset);
    hollow          = mazeData.wallFills(hollowOffset);
    const hcHypPoint houseCentre = mazeData.tiling.tiles[static_cast<std::size_t>(mazeData.house)].centre;
    for(const hcHypMaze::Fan &f : mazeData.wallFills(houseOffset))
        if(hypDistance(f.centre, houseCentre) < 1e-9)
            houseHollow = f;
    grid            = mazeData.floorEdges();
    const hcHypPoint origin;
    for(std::size_t i = 0; i < mazeData.tiling.tiles.size(); ++i)
        if(mazeData.isFloor(static_cast<int>(i)))
            outermost = std::max(outermost, hypDistance(mazeData.tiling.tiles[i].centre, origin));
    resetLevel();
    resetPositions();
}

std::uint32_t hcMazeChase::random()
{
    randomState ^= randomState << 13;
    randomState ^= randomState >> 7;
    randomState ^= randomState << 17;
    return static_cast<std::uint32_t>(randomState >> 32);
}

void hcMazeChase::start()
{
    if(state != State::attract && state != State::over)
        return;
    score           = 0;
    lives           = startLives;
    level           = 1;
    extraLifeGiven  = false;
    paused          = false;
    resetLevel();
    resetPositions();
    state       = State::ready;
    stateTime   = 0.0;
}

void hcMazeChase::steer(int newDirection)
{
    wanted = wrap4(newDirection);
}

void hcMazeChase::togglePause()
{
    if(state == State::ready || state == State::playing)
        paused = !paused;
}

void hcMazeChase::resetLevel()
{
    const hcHypTiling &tiling = mazeData.tiling;
    pellets.clear();
    centrePellet.assign(tiling.tiles.size(), -1);
    edgePellet.assign(tiling.tiles.size(), {-1, -1, -1, -1});
    for(std::size_t i = 0; i < tiling.tiles.size(); ++i)
    {
        const int a = static_cast<int>(i);
        if(!mazeData.isFloor(a))
            continue;
        const bool power = std::find(mazeData.powerTiles.begin(), mazeData.powerTiles.end(), a) != mazeData.powerTiles.end();
        if(a != mazeData.playerStart && a != mazeData.doorTile)
        {
            centrePellet[i] = static_cast<int>(pellets.size());
            pellets.push_back(Pellet{tiling.tiles[i].centre, power, false});
        }
        for(int j = 0; j < 4; ++j)
        {
            const int b = tiling.tiles[i].neighbour[static_cast<std::size_t>(j)];
            if(b <= a || !mazeData.isFloor(b))
                continue;
            const int k = tiling.tiles[i].neighbourEdge[static_cast<std::size_t>(j)];
            edgePellet[i][static_cast<std::size_t>(j)] = static_cast<int>(pellets.size());
            edgePellet[static_cast<std::size_t>(b)][static_cast<std::size_t>(k)] = static_cast<int>(pellets.size());
            pellets.push_back(Pellet{tiling.edgeMidpoint(a, j), false, false});
        }
    }
    pelletsLeft = static_cast<int>(pellets.size());
}

void hcMazeChase::resetPositions()
{
    player          = hcMazeMover{};
    player.from     = mazeData.playerStart;
    direction       = 2;
    wanted          = -1;
    frightTime      = 0.0;
    eatenInFright   = 0;
    modeTime        = 0.0;
    wasChasing      = false;
    const double faster = std::max(0.4, 1.0 - 0.1 * (level - 1));
    for(int i = 0; i < 4; ++i)
    {
        Hunter &h   = hunters[static_cast<std::size_t>(i)];
        h           = Hunter{};
        h.index     = i;
        h.mode      = i == 0 ? Mode::roaming : Mode::home;
        h.timer     = releaseTime[static_cast<std::size_t>(i)] * faster;
        h.mover.from = mazeData.doorTile;
        h.mover.came = doorTileHouseEdge();
    }
}

int hcMazeChase::doorTileHouseEdge() const
{
    const hcHypTile &h = mazeData.tiling.tiles[static_cast<std::size_t>(mazeData.house)];
    return h.neighbourEdge[static_cast<std::size_t>(mazeData.doorEdge)];
}

hcHypIsometry hcMazeChase::frameOf(const hcMazeMover &mover) const
{
    const hcHypTile &tile = mazeData.tiling.tiles[static_cast<std::size_t>(mover.from)];
    hcHypIsometry frame = tile.frame;
    if(mover.edge >= 0 && mover.progress != 0.0)
        frame = frame * hcHypIsometry::translation(mover.edge * quarter, hcHypTiling::step() * mover.progress);
    return frame * hcHypIsometry::rotation(mover.quarter * quarter);
}

hcHypIsometry hcMazeChase::playerFrame() const
{
    return frameOf(player);
}

hcHypIsometry hcMazeChase::camera() const
{
    return following ? playerFrame().inverse() : hcHypIsometry();
}

void hcMazeChase::zoomIn()
{
    zoom = std::min(1.0, zoom * zoomStep);
}

void hcMazeChase::zoomOut()
{
    zoom = std::max(minZoom, zoom / zoomStep);
}

double hcMazeChase::viewpoint() const
{
    return 2.0 / std::clamp(zoom, minZoom, 1.0) - 1.0;
}

hcHypPoint hcMazeChase::position(const hcMazeMover &mover) const
{
    const hcHypTile &tile = mazeData.tiling.tiles[static_cast<std::size_t>(mover.from)];
    if(mover.edge < 0 || mover.progress == 0.0)
        return tile.centre;
    return tile.frame(hypPolar(mover.edge * quarter, hcHypTiling::step() * mover.progress));
}

hcHypPoint hcMazeChase::homeSpot(const Hunter &hunter) const
{
    const auto i = static_cast<std::size_t>(hunter.index);
    const double bob = hunter.mode == Mode::home ? 0.05 * std::sin(4.0 * clock + hunter.index) : 0.0;
    const hcHypTile &house = mazeData.tiling.tiles[static_cast<std::size_t>(mazeData.house)];
    const hcHypPoint spot = hypPolar(spotAngle[i], spotDistance[i]);
    return house.frame(hcHypIsometry::translation(quarter, bob)(spot));
}

hcHypPoint hcMazeChase::position(const Hunter &hunter) const
{
    const hcHypTiling &tiling = mazeData.tiling;
    const hcHypPoint houseCentre   = tiling.tiles[static_cast<std::size_t>(mazeData.house)].centre;
    const hcHypPoint doorCentre    = tiling.tiles[static_cast<std::size_t>(mazeData.doorTile)].centre;
    switch(hunter.mode)
    {
        case Mode::home:
            return homeSpot(hunter);
        case Mode::leaving:
        {
            constexpr double inside = 0.3;  // the part of the way to the house's centre
            if(hunter.timer < inside)
                return hypLerp(homeSpot(hunter), houseCentre, hunter.timer / inside);
            return hypLerp(houseCentre, doorCentre, (hunter.timer - inside) / (1.0 - inside));
        }
        case Mode::entering:
            return hypLerp(doorCentre, houseCentre, hunter.timer);
        default:
            return position(hunter.mover);
    }
}

bool hcMazeChase::chasing() const
{
    double t = modeTime;
    for(std::size_t i = 0; i < schedule.size(); ++i)
    {
        if(t < schedule[i])
            return i % 2 == 1;
        t -= schedule[i];
    }
    return true;
}

hcHypPoint hcMazeChase::target(const Hunter &hunter) const
{
    const hcHypTiling &tiling = mazeData.tiling;
    if(hunter.mode == Mode::eyes || hunter.mode == Mode::entering)
        return tiling.tiles[static_cast<std::size_t>(mazeData.doorTile)].centre;

    // the corners: beyond the maze on the diagonals, the hound's top right and on anticlockwise
    constexpr std::array<double, 4> cornerAngle{PI / 4.0, 3.0 * PI / 4.0, -PI / 4.0, 5.0 * PI / 4.0};
    const hcHypPoint corner = hypPolar(cornerAngle[static_cast<std::size_t>(hunter.index)], mazeRadius() + 0.5);
    if(!chasing())
        return corner;

    const hcHypIsometry frame   = playerFrame();
    const hcHypPoint at         = frame.origin();
    const double ahead          = direction * quarter;      // the player's way, in its frame
    const double step           = hcHypTiling::step();
    switch(hunter.index)
    {
        case 0:
            return at;
        case 1:
            return frame(hypPolar(ahead, 3.0 * step));
        case 2:
        {
            // the hound's place turned by a half turn about the pivot: a point reflection of the plane
            const hcHypIsometry pivot = hcHypIsometry::translationTo(frame(hypPolar(ahead, 1.5 * step)));
            return (pivot * hcHypIsometry::halfTurn() * pivot.inverse())(position(hunters[0]));
        }
        default:
            return hypDistance(position(hunter), at) > 4.0 * step ? at : corner;
    }
}

double hcMazeChase::mazeRadius() const
{
    return outermost;
}

int hcMazeChase::edgeFor(int screenDirection) const
{
    // in the player's frame, which the camera undoes when it follows, edge j points (j - quarter) pi/2; as the
    // camera sees it otherwise
    const Painter view(camera(), viewpoint(), 1.0, 1.0);
    const hcHypIsometry frame = playerFrame();
    int best = 0;
    double bestDifference = 10.0;
    for(int j = 0; j < 4; ++j)
    {
        const double difference = angleBetween(view.screenAngle(frame, (j - player.quarter) * quarter),
                                               screenDirection * quarter);
        if(difference < bestDifference)
        {
            bestDifference  = difference;
            best            = j;
        }
    }
    return best;
}

void hcMazeChase::arrive(hcMazeMover &mover) const
{
    const hcHypTile &tile   = mazeData.tiling.tiles[static_cast<std::size_t>(mover.from)];
    const int e             = mover.edge;
    const int k             = tile.neighbourEdge[static_cast<std::size_t>(e)];
    // the next tile's frame is this one's carried across edge e and turned by (e + 2 - k) quarters: its edge k
    // faces back. The mover's frame stays as it is, so its quarter against the new tile's frame changes by as much
    mover.quarter   = wrap4(mover.quarter - (e + 2 - k));
    mover.from      = tile.neighbour[static_cast<std::size_t>(e)];
    mover.edge      = -1;
    mover.progress  = 0.0;
    mover.came      = k;
}

void hcMazeChase::reverse(hcMazeMover &mover) const
{
    if(mover.edge < 0)
    {
        mover.came = -1;
        return;
    }
    const double progress = mover.progress;
    arrive(mover);                      // to the far centre, then back the other way: the frame does not jump
    mover.edge      = mover.came;
    mover.progress  = 1.0 - progress;
    mover.came      = -1;
}

int hcMazeChase::chooseForPlayer() const
{
    const hcHypTile &tile = mazeData.tiling.tiles[static_cast<std::size_t>(player.from)];
    const auto open = [&](int j){ return j >= 0 && mazeData.isFloor(tile.neighbour[static_cast<std::size_t>(j)]); };
    if(wanted >= 0 && open(edgeFor(wanted)))
        return edgeFor(wanted);
    if(player.came >= 0 && open((player.came + 2) % 4))
        return (player.came + 2) % 4;   // straight on: across from where it came in
    return -1;
}

int hcMazeChase::chooseForHunter(const Hunter &hunter)
{
    const hcHypTile &tile = mazeData.tiling.tiles[static_cast<std::size_t>(hunter.mover.from)];
    std::vector<int> options;
    for(int j = 0; j < 4; ++j)
        if(j != hunter.mover.came && mazeData.isFloor(tile.neighbour[static_cast<std::size_t>(j)]))
            options.push_back(j);
    if(options.empty())
        return hunter.mover.came;       // no way on - the rules leave none, but back is one
    if(hunter.frightened && hunter.mode == Mode::roaming)
        return options[random() % options.size()];
    const hcHypPoint goal = target(hunter);
    return *std::min_element(options.begin(), options.end(), [&](int a, int b)
    {
        return hypDistance(tile.frame(hypPolar(a * quarter, hcHypTiling::step())), goal)
             < hypDistance(tile.frame(hypPolar(b * quarter, hcHypTiling::step())), goal);
    });
}

void hcMazeChase::advance(hcMazeMover &mover, double steps, Hunter *hunter)
{
    for(int guard = 0; guard < 16 && steps > 0.0; ++guard)
    {
        if(mover.edge < 0)
        {
            mover.edge = hunter ? chooseForHunter(*hunter) : chooseForPlayer();
            if(mover.edge < 0)
                return;                 // the player stands at a wall
            if(!hunter)
                direction = wrap4(mover.edge - mover.quarter);
        }
        const double before = mover.progress;
        if(before + steps < 1.0)
        {
            mover.progress += steps;
            if(!hunter && before < 0.5 && mover.progress >= 0.5)
                eatPellet(edgePellet[static_cast<std::size_t>(mover.from)][static_cast<std::size_t>(mover.edge)]);
            return;
        }
        steps -= 1.0 - before;
        if(!hunter && before < 0.5)
            eatPellet(edgePellet[static_cast<std::size_t>(mover.from)][static_cast<std::size_t>(mover.edge)]);
        arrive(mover);
        if(!hunter)
            eatPellet(centrePellet[static_cast<std::size_t>(mover.from)]);
        else if(hunter->mode == Mode::eyes && mover.from == mazeData.doorTile)
        {
            hunter->mode    = Mode::entering;
            hunter->timer   = 0.0;
            return;
        }
    }
}

void hcMazeChase::addScore(int points)
{
    score += points;
    if(!extraLifeGiven && score >= extraLifeScore)
    {
        extraLifeGiven = true;
        ++lives;
    }
    highScore = std::max(highScore, score);
}

void hcMazeChase::eatPellet(int index)
{
    if(index < 0 || pellets[static_cast<std::size_t>(index)].eaten)
        return;
    Pellet &pellet  = pellets[static_cast<std::size_t>(index)];
    pellet.eaten    = true;
    --pelletsLeft;
    addScore(pellet.power ? powerScore : pelletScore);
    if(!pellet.power)
        return;
    frightTime      = std::max(1.0, 7.0 - level);
    eatenInFright   = 0;
    for(Hunter &h : hunters)
        if(h.mode != Mode::eyes && h.mode != Mode::entering)
        {
            if(h.mode == Mode::roaming)
                reverse(h.mover);
            h.frightened = true;
        }
}

double hcMazeChase::playerSpeed() const
{
    return std::min(3.0 + 0.2 * (level - 1), 4.2);
}

double hcMazeChase::hunterSpeed(const Hunter &hunter) const
{
    if(hunter.mode == Mode::eyes)
        return 7.0;
    if(hunter.frightened)
        return 1.7;
    return std::min(2.7 + 0.25 * (level - 1), 4.3);
}

void hcMazeChase::updateHunter(Hunter &hunter, double dt)
{
    switch(hunter.mode)
    {
        case Mode::home:
            hunter.timer -= dt;
            if(hunter.timer <= 0.0)
            {
                hunter.mode     = Mode::leaving;
                hunter.timer    = 0.0;
            }
            break;
        case Mode::leaving:
            hunter.timer += dt / leaveTime;
            if(hunter.timer >= 1.0)
            {
                hunter.mode         = Mode::roaming;
                hunter.mover        = hcMazeMover{};
                hunter.mover.from   = mazeData.doorTile;
                hunter.mover.came   = doorTileHouseEdge();
            }
            break;
        case Mode::entering:
            hunter.timer += dt / enterTime;
            if(hunter.timer >= 1.0)
            {
                hunter.mode         = Mode::home;
                hunter.timer        = 0.5;
                hunter.frightened   = false;
            }
            break;
        default:
            advance(hunter.mover, hunterSpeed(hunter) * dt, &hunter);
    }
}

void hcMazeChase::catchOrBeCaught()
{
    const hcHypPoint at = position(player);
    for(Hunter &h : hunters)
    {
        if(h.mode != Mode::roaming || hypDistance(position(h), at) >= catchDistance)
            continue;
        if(h.frightened)
        {
            h.mode          = Mode::eyes;
            h.frightened    = false;
            addScore(200 << std::min(eatenInFright, 3));
            ++eatenInFright;
        }
        else
        {
            state       = State::dying;
            stateTime   = 0.0;
            return;
        }
    }
}

void hcMazeChase::update(double dt)
{
    if(paused)
        return;
    dt          = std::clamp(dt, 0.0, maxFrame);
    clock      += dt;
    stateTime  += dt;
    switch(state)
    {
        case State::ready:
            if(stateTime >= readyTime)
            {
                state       = State::playing;
                stateTime   = 0.0;
            }
            break;
        case State::dying:
            if(stateTime >= dyingTime)
            {
                --lives;
                stateTime = 0.0;
                if(lives <= 0)
                {
                    lives = 0;
                    state = State::over;
                }
                else
                {
                    resetPositions();
                    state = State::ready;
                }
            }
            break;
        case State::cleared:
            if(stateTime >= clearedTime)
            {
                ++level;
                resetLevel();
                resetPositions();
                state       = State::ready;
                stateTime   = 0.0;
            }
            break;
        case State::playing:
        {
            if(frightTime > 0.0)
            {
                frightTime -= dt;
                if(frightTime <= 0.0)
                {
                    frightTime = 0.0;
                    for(Hunter &h : hunters)
                        h.frightened = false;
                }
            }
            else
            {
                modeTime += dt;
                if(chasing() != wasChasing)
                {
                    wasChasing = chasing();
                    for(Hunter &h : hunters)
                        if(h.mode == Mode::roaming)
                            reverse(h.mover);
                }
            }
            if(player.edge >= 0 && wanted >= 0 && edgeFor(wanted) == (player.edge + 2) % 4)
            {
                reverse(player);                // back the way it came, at once
                direction = wrap4(player.edge - player.quarter);
            }
            advance(player, playerSpeed() * dt, nullptr);
            catchOrBeCaught();
            for(Hunter &h : hunters)
                updateHunter(h, dt);
            if(state == State::playing)
                catchOrBeCaught();
            if(state == State::playing && pelletsLeft == 0)
            {
                state       = State::cleared;
                stateTime   = 0.0;
            }
            break;
        }
        default:
            break;
    }
}

std::string hcMazeChase::statusText() const
{
    return "SCORE " + std::to_string(score) + "    HIGH " + std::to_string(highScore) + "    LEVEL "
         + std::to_string(level) + "    LIVES " + std::to_string(lives);
}

std::string hcMazeChase::messageText() const
{
    if(paused)
        return "PAUSED - P goes on";
    switch(state)
    {
        case State::attract:    return "GEODESIC CHASE - Enter starts, arrows steer";
        case State::ready:      return "READY";
        case State::cleared:    return "LEVEL CLEAR";
        case State::over:       return "GAME OVER - Enter for a new game";
        default:                return "";
    }
}

std::vector<hcMazeLayer> hcMazeChase::draw(double scaleX, double scaleY) const
{
    Painter paint(camera(), viewpoint(), scaleX, scaleY);
    // the player and the hunters a little larger as the view zooms out, so that they stay in sight; the maze and the
    // pellets at their true size
    const double actorScale = 1.0 / std::sqrt(std::clamp(zoom, minZoom, 1.0));

    // the plane: the disc
    {
        hcMazeLayer &disc = paint.layer(discColour, true);
        disc.xy = {0.0f, 0.0f};
        constexpr int n = 96;
        for(int k = 0; k <= n; ++k)
        {
            disc.xy.push_back(static_cast<float>(scaleX * std::cos(2.0 * PI * k / n)));
            disc.xy.push_back(static_cast<float>(scaleY * std::sin(2.0 * PI * k / n)));
            if(k > 0)
                disc.indices.insert(disc.indices.end(), {0u, static_cast<unsigned int>(k), static_cast<unsigned int>(k + 1)});
        }
    }
    if(showGrid)
        for(const hcHypMaze::Outline &edge : grid)
            paint.polyline(gridColour, edge.points);

    // the walls: their band from the line near the floor inwards, the rest of them cut out again in the disc's colour
    for(const hcHypMaze::Fan &f : band)
        paint.fan(bandColour, f.centre, f.rim);
    for(const hcHypMaze::Fan &f : hollow)
        paint.fan(discColour, f.centre, f.rim);
    paint.fan(discColour, houseHollow.centre, houseHollow.rim);  // the house's walls are thin: the hunters wait in it
    for(const hcHypMaze::Outline &o : innerOutline)
        paint.polyline(o.door ? doorColour : innerColour, o.points);
    for(const hcHypMaze::Outline &o : outline)
        paint.polyline(o.door ? doorColour : lineColour, o.points);

    // the pellets: circles of the plane, the power pellets blinking
    const bool blink = std::fmod(clock, 0.5) < 0.3 || state != State::playing;
    for(const Pellet &p : pellets)
        if(!p.eaten && (!p.power || blink))
            paint.shape(pelletColour, p.pos, circle(p.power ? 0.15 : 0.05, 0.0, 0.0, p.power ? 16 : 8));

    // the hunters: spiky blobs that wobble, with eyes that look their way
    for(const Hunter &h : hunters)
    {
        if((state == State::dying && stateTime > 0.6) || state == State::cleared)
            break;
        const hcHypPoint at = position(h);
        double look = -quarter;
        if(h.mode == Mode::roaming || h.mode == Mode::eyes)
        {
            if(h.mover.edge >= 0)
                look = paint.screenAngle(frameOf(h.mover), (h.mover.edge - h.mover.quarter) * quarter);
        }
        else if(h.mode == Mode::leaving || h.mode == Mode::entering)
            look = paint.screenAngle(mazeData.tiling.tiles[static_cast<std::size_t>(mazeData.house)].frame,
                                     (h.mode == Mode::leaving ? mazeData.doorEdge : mazeData.doorEdge + 2) * quarter);

        if(h.mode != Mode::eyes && h.mode != Mode::entering)
        {
            Colour body = hunterColours[static_cast<std::size_t>(h.index)];
            if(h.frightened)
                body = frightTime < 2.0 && std::fmod(clock, 0.4) < 0.2 ? flashColour : scaredColour;
            std::vector<std::array<double, 2>> blob;
            constexpr int n = 24;
            for(int k = 0; k < n; ++k)
            {
                const double a = 2.0 * PI * k / n;
                const double spikes = (k % 2 == 0 ? 0.035 : 0.0) * (0.6 + 0.4 * std::sin(6.0 * clock + k + h.index));
                const double r = 0.19 + spikes;
                blob.push_back({r * std::cos(a), r * std::sin(a)});
            }
            paint.shape(body, at, blob, 0.0, actorScale);
        }
        const double ex = 0.07, ey = 0.04;
        const double px = 0.022 * std::cos(look), py = 0.022 * std::sin(look);
        for(const double side : {-1.0, 1.0})
            paint.shape(eyeColour, at, circle(0.05, side * ex, ey, 10), 0.0, actorScale);
        for(const double side : {-1.0, 1.0})
            paint.shape(h.frightened ? scaredPupilColour : pupilColour, at, circle(0.025, side * ex + px, ey + py, 8),
                        0.0, actorScale);
    }

    // the player: a drop pointing its way, with an eye; it shrinks and spins when caught
    if(!(state == State::dying && stateTime > dyingTime * 0.9))
    {
        const hcHypPoint at = position(player);
        const double turn = paint.screenAngle(playerFrame(), direction * quarter);
        double scale = actorScale, spin = 0.0;
        if(state == State::dying)
        {
            scale   = actorScale * std::max(0.05, 1.0 - stateTime / (dyingTime * 0.9));
            spin    = 9.0 * stateTime;
        }
        const double pulse = state == State::playing && player.edge >= 0 ? 0.04 * std::sin(14.0 * clock) : 0.0;
        std::vector<std::array<double, 2>> drop;
        constexpr int n = 28;
        for(int k = 0; k < n; ++k)
        {
            const double a = -PI + 2.0 * PI * k / n;
            const double c = std::cos(a);
            const double r = 0.2 * (1.0 + (0.45 + pulse) * std::pow(std::max(0.0, c), 6.0));
            drop.push_back({r * c, r * std::sin(a)});
        }
        paint.shape(playerColour, at, drop, turn + spin, scale);
        paint.shape(pupilColour, at, circle(0.035, 0.06, 0.08, 10), turn + spin, scale);
    }

    return std::move(paint.layers);
}
