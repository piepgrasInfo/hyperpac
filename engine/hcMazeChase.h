#ifndef HCMAZECHASE_H
#define HCMAZECHASE_H

/*!	\file
 * 	\brief a maze chase in the hyperbolic plane: the player eats the pellets of a hcHypMaze while four hunters chase it
 *
 * 	**The game.** The player moves from tile to tile and eats the pellets on the way - one at each floor tile's centre,
 * 	one at the midpoint of each edge between two floor tiles. Four hunters leave their house in the middle and chase
 * 	it, each in its own way; a power pellet turns them blue for a while, and then the player eats them, and their
 * 	eyes go home. Three lives, a level when every pellet is eaten, the next one faster.
 *
 * 	**Moving in the hyperbolic plane.** A mover (hcMazeMover) goes from centre to centre along the geodesic between
 * 	them. Its frame - where it is, and which way is up on the screen - is its tile's frame, translated along the way,
 * 	turned by a quarter turn it carries along. The camera follows the player with that frame, and the arrow keys
 * 	steer by the screen: the tile the player is on always shows its four edges up, down, left and right, and going
 * 	straight on keeps them so, since every way from centre to centre is a geodesic. Yet the frame is carried along
 * 	without a turn and still comes back turned: round a corner of the tiling - five tiles, five quarter turns - the
 * 	maze comes back turned by a quarter. That is the plane's curvature, the holonomy of its parallel transport, and
 * 	the game keeps it rather than hiding it.
 *
 * 	**The hunters** decide at each tile's centre, never turning back, by the hyperbolic distance from the next tile to
 * 	their target: the hound (red) targets the player; the lurker (magenta) the point three steps ahead of the player;
 * 	the mirror (blue) the hound's place turned by a half turn about the point one and a half steps ahead of the player
 * 	- the point reflection of the plane, an isometry; the drifter (green) targets the player from afar and its corner
 * 	when near. They change between chasing and scattering to corners on a timer, and turn round when they do.
 *
 * 	**Drawing** is the game's own, without GL: draw() gives layers of 2D vertices in a disc - every point of the
 * 	walls' curves placed by the camera's isometry and only then drawn, so that what is near the player is large and
 * 	what is far is small at the rim, and every curve is one of the plane's; the markers - pellets, the player, the
 * 	hunters - at their places, round, at the scale of the plane there. The disc is the view of the hyperboloid from (0, 0, -s) (hypProject()): at the closest
 * 	zoom s = 1, the Poincaré disc; zoomed out, s = 2 / zoom - 1, what is near the player shrinks by the zoom and the
 * 	regions farther off grow, until at the farthest the whole maze about the house is in sight (V shows it from
 * 	there). The plane grows exponentially: a zoom of a factor brings the rim in by only its logarithm, which is why the
 * 	range is wide. The stretch is the plane's, not the view's fault: a circle of radius d is
 * 	2 pi sinh d long and a disc has 2 pi for it, so no view gives a distant region more room across than the Poincaré
 * 	disc does - only more room outwards, and what is drawn there is stretched outwards. The walls are drawn so, as
 * 	they are; the markers - pellets, the player, the hunters - round, at the scale across, and the player and the
 * 	hunters larger by 1 / sqrt(zoom), so that they stay in sight. test2Dapp, scene 0, draws the layers
 * 	and keeps the keys.
 */

#include "engine/hcHypMaze.h"
#include "engine/math/hcHyperbolic.h"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

/*!	\brief something that moves from tile centre to tile centre (file documentation)	*/
struct hcMazeMover{
    int from        = 0;        /*!< \brief the tile it is at, or leaves											*/
    int edge        = -1;       /*!< \brief the edge of \c from it moves through; -1 standing at the centre		*/
    double progress = 0.0;      /*!< \brief how far: 0 at from's centre, 1 at the next one's						*/
    int quarter     = 0;        /*!< \brief its frame's quarter turns against from's frame						*/
    int came        = -1;       /*!< \brief the edge of \c from it came in through; -1 if none					*/
};

/*!	\brief a layer of a frame to draw: 2D vertices in the disc, the GL primitive, a colour	*/
struct hcMazeLayer{
    bool triangles = false;                 /*!< \brief triangles (true) or lines (false), indexed						*/
    std::array<std::uint8_t, 4> colour{255, 255, 255, 255};    /*!< \brief RGBA									*/
    std::vector<float> xy;                  /*!< \brief the vertices, x and y, in normalized device coordinates			*/
    std::vector<unsigned int> indices;      /*!< \brief pairs for lines, triples for triangles							*/
};

/*!	\brief the maze chase (file documentation)	*/
class hcMazeChase{
public:

    /*!	\brief where the game is	*/
    enum class State{
        attract,    /*!< \brief before the first game: waits for Enter				*/
        ready,      /*!< \brief a moment before the chase starts or goes on			*/
        playing,    /*!< \brief the chase										*/
        dying,      /*!< \brief the player was caught								*/
        cleared,    /*!< \brief every pellet eaten: the next level comes			*/
        over        /*!< \brief no lives left: waits for Enter						*/
    };

    /*!	\brief what a hunter does	*/
    enum class Mode{
        home,       /*!< \brief waits in the house									*/
        leaving,    /*!< \brief goes out through the door							*/
        roaming,    /*!< \brief chases, scatters, or flees							*/
        eyes,       /*!< \brief eaten: its eyes go back to the house					*/
        entering    /*!< \brief its eyes go in through the door						*/
    };

    /*!	\brief a hunter	*/
    struct Hunter{
        hcMazeMover mover;          /*!< \brief where it is														*/
        Mode mode       = Mode::home;   /*!< \brief what it does												*/
        bool frightened = false;    /*!< \brief blue, fleeing: the player eats it									*/
        double timer    = 0.0;      /*!< \brief seconds left at home, or of going through the door				*/
        int index       = 0;        /*!< \brief 0 hound, 1 lurker, 2 mirror, 3 drifter							*/
    };

    /*!	\brief a pellet	*/
    struct Pellet{
        hcHypPoint pos;             /*!< \brief where it is														*/
        bool power  = false;        /*!< \brief a power pellet: frightens the hunters								*/
        bool eaten  = false;        /*!< \brief eaten in this level												*/
    };

    static constexpr int startLives         = 3;        /*!< \brief the lives a game starts with				*/
    static constexpr int pelletScore        = 10;       /*!< \brief a pellet's points							*/
    static constexpr int powerScore         = 50;       /*!< \brief a power pellet's								*/
    static constexpr int extraLifeScore     = 10000;    /*!< \brief the score that gives a life, once			*/
    static constexpr double catchDistance   = 0.45;     /*!< \brief how near a hunter catches, or is eaten		*/
    static constexpr double eatDistance     = 0.3;      /*!< \brief how near the player eats a pellet			*/
    static constexpr double minZoom         = 0.15;     /*!< \brief the farthest zoom: the maze about the house all
                                                         *          in sight									*/
    static constexpr double zoomStep        = 1.25;     /*!< \brief a step of zoomIn() or zoomOut()			*/

    /*!	\brief the game in its attract state, on a maze made from the parameters
     * 	\param	parameters	the maze's
     */
    explicit hcMazeChase(const hcHypMaze::Parameters &parameters = hcHypMaze::Parameters());

    /*!	\brief Enter: a new game, in the attract state or when it is over; nothing otherwise	*/
    void start();

    /*!	\brief an arrow key: the way the player wants to go, by the screen, kept until it can
     * 	\param	direction	0 right, 1 up, 2 left, 3 down
     */
    void steer(int direction);

    /*!	\brief pauses the chase or lets it go on; only while it is ready or playing	*/
    void togglePause();

    /*!	\brief one step closer, up to the closest view, \c zoom 1	*/
    void zoomIn();

    /*!	\brief one step farther, down to \c minZoom	*/
    void zoomOut();

    /*!	\brief where the view sees the hyperboloid from (file documentation): (0, 0, -s)
     * 	\return	s = 2 / zoom - 1: 1 at the closest zoom, the Poincaré disc; 12.3 at the farthest
     */
    [[nodiscard]] double viewpoint() const;

    /*!	\brief the frame's time passed: everything moves, eats and catches
     * 	\param	dt	seconds; nothing moves while paused, and a long frame is cut to 0.1 s
     */
    void update(double dt);

    /*!	\brief the frame to draw (file documentation)
     * 	\param	scaleX	the disc's horizontal radius in normalized device coordinates
     * 	\param	scaleY	its vertical radius, for a round disc in a window that is not square
     * 	\return	the layers, in the order they are drawn
     */
    [[nodiscard]] std::vector<hcMazeLayer> draw(double scaleX, double scaleY) const;

    /*!	\brief the player's frame: its place, with the screen's up as it is carried along	*/
    [[nodiscard]] hcHypIsometry playerFrame() const;

    /*!	\brief what the camera does to the plane: the player's frame undone when it follows, the identity when it shows
     * 		   the whole maze about the house
     */
    [[nodiscard]] hcHypIsometry camera() const;

    /*!	\brief where a mover is
     * 	\param	mover	the mover
     * 	\return	its point
     */
    [[nodiscard]] hcHypPoint position(const hcMazeMover &mover) const;

    /*!	\brief a hunter's place, the house's spots and the door's way included
     * 	\param	hunter	the hunter
     * 	\return	its point
     */
    [[nodiscard]] hcHypPoint position(const Hunter &hunter) const;

    /*!	\brief the point a hunter heads for now
     * 	\param	hunter	the hunter
     * 	\return	the target
     */
    [[nodiscard]] hcHypPoint target(const Hunter &hunter) const;

    /*!	\brief the edge of the player's tile that a screen direction leads through
     * 	\param	direction	0 right, 1 up, 2 left, 3 down
     * 	\return	the edge, 0 to 3
     */
    [[nodiscard]] int edgeFor(int direction) const;

    /*!	\brief the line the game shows: score, high score, level, lives	*/
    [[nodiscard]] std::string statusText() const;

    /*!	\brief the message the game shows in the middle, empty while it plays	*/
    [[nodiscard]] std::string messageText() const;

    /*!	\brief the maze	*/
    [[nodiscard]] const hcHypMaze &maze() const { return mazeData; }

    State state             = State::attract;   /*!< \brief where the game is								*/
    bool paused             = false;            /*!< \brief whether the chase waits							*/
    bool following          = true;             /*!< \brief the camera follows the player (V toggles)			*/
    bool showGrid           = true;             /*!< \brief the tiling drawn faintly under the floor (G toggles)	*/
    double zoom             = 1.0;              /*!< \brief how close the view is: the scale at the player's
                                                 *          place against the closest view's, minZoom to 1		*/
    int score               = 0;                /*!< \brief the points										*/
    int highScore           = 0;                /*!< \brief the most points since the program started			*/
    int lives               = startLives;       /*!< \brief the lives left, the one played included			*/
    int level               = 1;                /*!< \brief the level, from 1								*/
    hcMazeMover player;                         /*!< \brief the player										*/
    int direction           = 2;                /*!< \brief the player's way by the screen, 0 to 3				*/
    int wanted              = -1;               /*!< \brief the way it was steered, -1 for none				*/
    std::array<Hunter, 4> hunters;              /*!< \brief the hunters										*/
    std::vector<Pellet> pellets;                /*!< \brief the pellets										*/
    int pelletsLeft         = 0;                /*!< \brief those not eaten									*/
    double frightTime       = 0.0;              /*!< \brief seconds the hunters stay frightened				*/
    int eatenInFright       = 0;                /*!< \brief hunters eaten since the last power pellet			*/
    double stateTime        = 0.0;              /*!< \brief seconds in this state								*/
    double modeTime         = 0.0;              /*!< \brief seconds of chasing and scattering so far			*/
    double clock            = 0.0;              /*!< \brief seconds since the game was made, for the animations	*/
    bool extraLifeGiven     = false;            /*!< \brief whether the extra life was given					*/

    /*!	\brief whether the hunters chase now, or scatter: from \c modeTime and the schedule	*/
    [[nodiscard]] bool chasing() const;

private:

    hcHypMaze mazeData;
    std::vector<int> centrePellet;                  // the pellet at each tile's centre, -1 for none
    std::vector<std::array<int, 4>> edgePellet;     // and at each of its edges' midpoints
    double outermost = 0.0;                         // the farthest floor tile's centre from the house's
    bool wasChasing = false;                        // chasing() a frame ago: the hunters turn round when it changes
    std::vector<hcHypMaze::Outline> outline;        // the walls' curves, near the floor
    std::vector<hcHypMaze::Outline> innerOutline;   // and further in: a double line
    std::vector<hcHypMaze::Fan> band;               // the walls' band, to the outline
    std::vector<hcHypMaze::Fan> hollow;             // what is cut out of it again, further in
    hcHypMaze::Fan houseHollow;                     // and of the house, less far in
    std::vector<hcHypMaze::Outline> grid;           // the floor's tiles
    std::uint64_t randomState = 0x2545F4914F6CDD1DULL;

    void resetLevel();
    void resetPositions();
    int doorTileHouseEdge() const;
    hcHypIsometry frameOf(const hcMazeMover &mover) const;
    double mazeRadius() const;
    hcHypPoint homeSpot(const Hunter &hunter) const;
    void arrive(hcMazeMover &mover) const;
    void reverse(hcMazeMover &mover) const;
    int chooseForPlayer() const;
    int chooseForHunter(const Hunter &hunter);
    void advance(hcMazeMover &mover, double steps, Hunter *hunter);
    void updateHunter(Hunter &hunter, double dt);
    void eatPellet(int index);
    void addScore(int points);
    void catchOrBeCaught();
    double playerSpeed() const;
    double hunterSpeed(const Hunter &hunter) const;
    std::uint32_t random();
};

#endif // HCMAZECHASE_H
