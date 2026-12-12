#include "engine/drawfunc.h"
#include "engine/hcEngine.h"
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include "engine/hcWindowState.h"
#include "engine/glDebug.h"
#include "engine/hcTools.h"
#include "engine/hcMenu.h"
#include "engine/overlay.h"
#include "engine/application.h"
#include "engine/shaders.h"

#include <functional>
#include <string>
#include <vector>

GLuint overlayProgramID = 0;	// the menus' texture shader; engine/application.cpp reads it

namespace {

/*!	\brief the application menu's state between events: its level — the top, or an application's	*/
struct MenuState
{
    bool applicationLevel = false;          /*!< \brief an application has been picked with a digit	*/
    std::size_t application = 0;            /*!< \brief which									*/
};

MenuState menuState;

constexpr std::size_t firstAppShown = 2;   // the star system, the third added below
constexpr std::size_t numDigits     = 10;  // the digit keys, 0 to 9, which name an application

bool mouseDisabled  = false;                // whether the mouse steers the camera, the cursor hidden: not at the start,
                                            // so that an application's start view stays until Tab

// puts the cursor in the window's middle, from where the camera measures the mouse's movement
void centreCursor(GLFWwindow *window)
{
    glfwSetCursorPos(window, windowState().width / 2.0, windowState().height / 2.0);
}

// the mouse steers the camera: the cursor hidden, held in the window's middle
void captureMouse(GLFWwindow *window)
{
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    centreCursor(window);
    mouseDisabled = true;
}

// the cursor is shown and moves freely, over the menus
void freeMouse(GLFWwindow *window)
{
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    mouseDisabled = false;
}

void toggleMouse(GLFWwindow *window)
{
    if(mouseDisabled)	freeMouse(window);
    else				captureMouse(window);
}

// the digit of a digit key, or -1
int digitOf(int key)
{
    return key >= GLFW_KEY_0 && key <= GLFW_KEY_9 ? key - GLFW_KEY_0 : -1;
}

}	// namespace

namespace {

// the overlay made anew to show a text in the window's top right corner, in the font's size: 14 points, as
// Overlay::addTextTexture() prints it
void showFrameRate(Overlay &overlay, const std::string &text, const Fonthandler &font)
{
    uint width = 0;
    uint height = 0;
    font.getImgDim(text, 0, 0, width, height);
    const hcWindowState &window = windowState();
    const OverlayBox box = topRight(width + 2, height + 2, window.widthPixelScale, window.heightPixelScale, 8);   // 2: rounding

    overlay.init();
    const int screen = overlay.createTextScreen(Vec2D(box.x, box.y), box.width, box.height);
    if(screen >= 0)
        (void)overlay.addTextTexture(text, box.height, box.width, static_cast<uint>(screen));
}

}   // namespace

void drawFunc(GLFWwindow *window, int firstScene){

	PRINTMSG(1, "main loop: started");
	glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    checkOGLError("Drawfunc started");

    const Fonthandler stdFont("../data/Roboto-Regular.ttf", 14);
    [[maybe_unused]] const GLuint programID        = LoadShaders( "../engine/shaders/SimpleVertexShader.vs",  "../engine/shaders/SimpleFragmentShader.fs" );
    const GLuint programID2                         = LoadShaders( "../engine/shaders/TextureShader.vs",       "../engine/shaders/TextureShader.fs" );
    const GLuint programID3                         = LoadShaders( "../engine/shaders/3DShader.vs",            "../engine/shaders/3DShader.fs" );
    [[maybe_unused]] const GLuint programID4       = LoadShaders( "../engine/shaders/3DShader_seam.vs",       "../engine/shaders/3DShader_seam.fs" );
    [[maybe_unused]] const GLuint shadowProgramID1 = LoadShaders( "../engine/shaders/ShadowShader.vs",        "../engine/shaders/ShadowShader.fs");

    overlayProgramID = programID2;

    // the applications run: each is a singleton, numbered in the order added — the digit that picks it in the
    // menu. Others exist and are not started here — laplaceSolverApp, PFSSapp, PFSSanimation2 and bulletWorld
    // (with shadows: bulletWorld::scene.enableShadows(shadowProgramID1)); to run one, make it with exemplar()
    // and add it like these
    ApplicationManager apps;
    apps.add(test2Dapp::exemplar(programID2, window));
    apps.add(test3Dapp::exemplar(programID3, window));
    apps.add(starSystemApp::exemplar(programID3, window));
    apps.add(Delaunay::exemplar(programID3, window));
    apps.show(firstScene >= 0 && static_cast<std::size_t>(firstScene) < apps.size() ? static_cast<std::size_t>(firstScene)
                                                                                    : firstAppShown);

    checkOGLError("Created all applications");
    PRINTMSG(1, "main loop: applications created");

    hcMenu2D appMenu(applicationTable(apps), stdFont, window, 0.0, 0.0);              // the menu owns the table
    appMenu.visible = false;
    PRINTMSG(1, "main loop: application menu created");
    checkOGLError("Application Menu created");

    hcMenu2D welcome(welcomeTable(), stdFont, window, 0.0, 0.0);                       // shown at the start
    checkOGLError("Welcome created");

    InputQueue input(window);                               // the window's events, until the loop ends
    LoopState state;
    const KeyBindings keys = loopKeys(apps, state, window);

    Overlay frameRate;                          // the 2D overlay's frame rate, top right: F2 shows or hides it

    const double startTime  = glfwGetTime();
    double lastRendTime     = startTime;        // when the last frame began
    FrameCounter frames(startTime);

    hcDate lastTimeRendered, currentTime;
    lastTimeRendered.setFromSystemTime();
    int128 dt = 0;

    centreCursor(window);
    glfwPollEvents();       // this is needed to get everything in a defined state, especially the mouse position
    PRINTMSG(1, "main loop: running");
    do{
        //----------------------------------------------------------------------------------------
        //--- housekeeping -----------------------------------------------------------------------
        //----------------------------------------------------------------------------------------
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

        const double thisTime   = glfwGetTime();
        const auto frameTime    = static_cast<float>(thisTime - lastRendTime);     // seconds, as the applications take it
        lastRendTime            = thisTime;

        currentTime.setFromSystemTime();
        dt                  = currentTime - lastTimeRendered;
        lastTimeRendered    = currentTime;

        if(frames.frame(thisTime))              // a second is full: its count shown, not printed
            showFrameRate(frameRate, frameRateText(frames.perSecond()), stdFont);

        // the events since the last frame, each to the first layer that takes it: the welcome while it is shown,
        // the open menu - each takes them all; then the loop's keys, then the shown applications, the topmost first
        const bool menuWasOpen  = state.menuOpen;
        double scrollX          = 0.0;          // the frame's scrolling
        double scrollY          = 0.0;
        for(const InputEvent &event : input.take())
        {
            if(event.kind == InputEvent::Kind::scroll)
            {
                scrollX += event.x;
                scrollY += event.y;
            }

            if(welcomeControl(state, event))
                continue;
            if(state.menuOpen)
                state.menuOpen = menuControl(apps, event, window);
            else if(!keys.dispatch(event))
                (void)apps.dispatch(event);
        }

        if(!state.running || glfwWindowShouldClose(window))	// Escape, or a request to close (the window's button,
            break;												// scene 2's keys X and Y)
        appMenu.visible     = state.menuOpen;
        welcome.visible     = state.welcomeOpen;
        frameRate.visible   = state.overlayVisible;

        if(!menuWasOpen)        // what is held: the camera, the animation clock
            for(Application *app : apps.drawOrder())
                app->control(frameTime, dt, scrollX, scrollY, mouseDisabled);

        if(mouseDisabled)
            centreCursor(window);

        //----------------------------------------------------------------------------------------
        //--- housekeeping end -------------------------------------------------------------------
        //----------------------------------------------------------------------------------------

        bool below = false;     // each application over those below it: the depth buffer cleared between them
        for(Application *app : apps.drawOrder())
        {
            if(below)
                glClear(GL_DEPTH_BUFFER_BIT);
            app->drawFunc(frameTime);
            below = true;
        }

        frameRate.draw();
        welcome.draw();
        appMenu.draw();
        appMenu.userInput();

        glFlush();
        glFinish();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }
    while(true);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

    PRINTMSG(1, "main loop: ended");
}

KeyBindings loopKeys(ApplicationManager &apps, LoopState &state, GLFWwindow *window)
{
    KeyBindings keys;

    keys.onPress(GLFW_KEY_ESCAPE, "end the program", [&state]{ state.running = false; });
    keys.onRelease(GLFW_KEY_F1, "open the application menu", [&state, window]
    {
        state.menuOpen = true;
        freeMouse(window);
    });
    keys.onRelease(GLFW_KEY_TAB, "capture or free the mouse", [window]{ toggleMouse(window); });
    keys.onPress(GLFW_KEY_H, "show the welcome and the basic keys again", [&state]{ state.welcomeOpen = true; });
    keys.onPress(GLFW_KEY_F2, "show or hide the 2D overlay: the frame rate, and the applications' own", [&apps, &state]
    {
        state.overlayVisible = !state.overlayVisible;
        for(std::size_t i = 0; i < apps.size(); ++i)    // every application, so that a hidden one follows as well
            apps.at(i).showOverlay(state.overlayVisible);
    });
    keys.onPress(GLFW_KEY_F11, "maximize the window, or restore it", [window]
    {
        if(hcEngine *engine = hcEngine::of(window))
            engine->maximize();
    }, 0);
    keys.onPress(GLFW_KEY_F11, "the window full screen, or back", [window]
    {
        if(hcEngine *engine = hcEngine::of(window))
            (void)engine->fullScreen();
    }, GLFW_MOD_SHIFT);

    for(std::size_t digit = 0; digit < numDigits; ++digit)
    {
        const int key = GLFW_KEY_0 + static_cast<int>(digit);
        keys.onPress(key, "show application " + std::to_string(digit) + " alone",
                     [&apps, digit]{ apps.showOnly(digit); }, GLFW_MOD_ALT);
        keys.onPress(key, "show application " + std::to_string(digit) + " over the others, or hide it",
                     [&apps, digit]{ apps.toggle(digit); }, GLFW_MOD_ALT | GLFW_MOD_SHIFT);
    }
    keys.onPress(GLFW_KEY_PAGE_DOWN, "show the next application alone",     [&apps]{ apps.showNext(); },     GLFW_MOD_ALT);
    keys.onPress(GLFW_KEY_PAGE_UP,   "show the previous application alone", [&apps]{ apps.showPrevious(); }, GLFW_MOD_ALT);

    return keys;
}

bool FrameCounter::frame(double now)
{
    ++count;
    if(now - secondStart < 1.0)
        return false;

    lastCount   = count;
    count       = 0;
    secondStart = now - secondStart >= 2.0 ? now : secondStart + 1.0;    // a slow frame starts the next second
    return true;
}

std::string frameRateText(uint perSecond)
{
    return std::to_string(perSecond) + " fps";
}

OverlayBox topRight(uint pixelWidth, uint pixelHeight, float pixelScaleX, float pixelScaleY, uint margin)
{
    OverlayBox box;
    box.width   = static_cast<float>(pixelWidth)  / pixelScaleX;
    box.height  = static_cast<float>(pixelHeight) / pixelScaleY;
    box.x       = 1.0f - static_cast<float>(margin) / pixelScaleX - box.width  / 2.0f;
    box.y       = 1.0f - static_cast<float>(margin) / pixelScaleY - box.height / 2.0f;
    return box;
}

std::vector<WelcomeRow> welcomeRows()
{
    const std::string version = std::to_string(VERSION_MAJOR) + "." + std::to_string(VERSION_MINOR);
    return {
        {"hyperpac " + version,     "welcome - any key or click closes this"},
        {"F1",                      "the scenes: pick one with its digit, D shows or hides it"},
        {"Alt + digit",             "shows that scene alone"},
        {"Tab",                     "hands the camera to the mouse, or frees the mouse again"},
        {"W A S D, Space, Ctrl",    "move the camera; Q and E roll it, the wheel zooms"},
        {"Home",                    "the scene's start view"},
        {"F2",                      "shows or hides the overlay: the frame rate, scene 2's maps"},
        {"F11, Shift + F11",        "maximizes the window, makes it full screen"},
        {"X in scene 2",            "computes the PFSS solution, in the background"},
        {"H",                       "shows this again"},
        {"Esc",                     "ends the program"},
    };
}

bool welcomeControl(LoopState &state, const InputEvent &event)
{
    if(event.kind == InputEvent::Kind::scroll)
        return false;

    const bool key = event.kind == InputEvent::Kind::key;
    if(state.welcomeOpen)
    {
        if(event.action == GLFW_PRESS)
        {
            state.welcomeOpen       = false;
            state.welcomeClosedBy   = key ? event.code : -1;
            state.welcomeClickedBy  = key ? -1 : event.code;
        }
        return true;                                        // its repeats and releases too: nothing goes past it
    }

    if(event.action != GLFW_RELEASE)
        return false;
    int &closer = key ? state.welcomeClosedBy : state.welcomeClickedBy;
    if(closer < 0 || closer != event.code)
        return false;
    closer = -1;                                            // the release of what closed it: taken, once
    return true;
}

std::unique_ptr<hcTable> welcomeTable()
{
    constexpr uint columns  = 2;            // the key, what it does
    constexpr float padding = 0.01f;        // around each cell, relative to the window's half width
    const std::vector<WelcomeRow> rows = welcomeRows();
    auto table = std::make_unique<hcTable>(padding, static_cast<uint>(rows.size()), columns);
    table->background = char2RGBA8(25, 25, 35, 250);  // nearly opaque: the scene's own labels do not show through

    for(std::size_t i = 0; i < rows.size(); ++i)
        for(uint column = 0; column < columns; ++column)
        {
            const uint colour = i == 0 ? char2RGBA8(110, 180, 255, 255) : char2RGBA8(255, 255, 255, 255);	// the heading blue
            auto label = std::make_unique<hcMenuLabel>(column == 0 ? rows[i].key : rows[i].does, char2RGBA8(0, 0, 0, 0),
                                                       colour);
            if(table->payloads.appendElementAtPos(*label, static_cast<uint>(i) * columns + column))
                (void)label.release();                                      // the table's now
            else
                PRINTERR("welcomeTable: no room in the table at row " + std::to_string(i));
        }

    table->determineRequiredSize();
    table->draw(table->reqPixelWidth(), table->reqPixelHeight());
    table->determinePayloadPositions();
    return table;
}

bool menuControl(ApplicationManager &apps, const InputEvent &event, GLFWwindow *window){

    MenuState &menu = menuState;

    if(event.released(GLFW_KEY_F1))
    {
        menu.applicationLevel = false;
        captureMouse(window);
        return false;
    }

    if(event.pressed(GLFW_KEY_M))
        toggleMouse(window);

    if(!menu.applicationLevel)
    {
        if(event.released(GLFW_KEY_ESCAPE))
            return false;

        const int digit = event.kind == InputEvent::Kind::key && event.action == GLFW_PRESS ? digitOf(event.code) : -1;
        if(digit >= 0 && static_cast<std::size_t>(digit) < apps.size())
        {
            menu.applicationLevel   = true;
            menu.application        = static_cast<std::size_t>(digit);
        }
    }
    else
    {
        if(event.released(GLFW_KEY_ESCAPE))
            menu.applicationLevel = false;

        if(event.pressed(GLFW_KEY_D))
            apps.toggle(menu.application);
    }

    return true;
}

std::unique_ptr<hcTable> applicationTable(ApplicationManager &apps)
{
    constexpr uint columns  = 3;            // the digit, the title, whether it is shown
    constexpr float padding = 0.01f;        // around each cell, relative to the window's half width
    const auto rows = static_cast<uint>(apps.size()) + 1;
    auto table = std::make_unique<hcTable>(padding, rows, columns);

    const auto put = [&table](uint row, uint column, std::unique_ptr<hcMenuPayload> payload)
    {
        if(table->payloads.appendElementAtPos(*payload, row * columns + column))
            (void)payload.release();                                        // the table's now
        else
            PRINTERR("applicationTable: no room in the table at row " + std::to_string(row));
    };

    put(0, 0, std::make_unique<hcMenuLabel>("key"));
    put(0, 1, std::make_unique<hcMenuLabel>("application"));
    put(0, 2, std::make_unique<hcMenuLabel>("shown"));

    std::function<void()> nothing = []{};
    for(std::size_t i = 0; i < apps.size(); ++i)
    {
        const auto row = static_cast<uint>(i) + 1;
        std::function<void()> raise = [&apps, i]{ apps.shownChanged(i); };     // a click shows it on top

        put(row, 0, std::make_unique<hcMenuLabel>(std::to_string(i)));
        put(row, 1, std::make_unique<hcMenuLabel>(apps.at(i).title));
        put(row, 2, std::make_unique<hcCheckbox>(*apps.shownFlag(i), nothing, raise));
    }

    table->determineRequiredSize();
    table->determineCommonCheckboxSize();
    table->draw(table->reqPixelWidth(), table->reqPixelHeight());      // as hcTable(bool) does: the payloads'
    table->determinePayloadPositions();                                 // positions, for clicks
    return table;
}
