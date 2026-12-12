#include "engine/input.h"

#include <utility>

namespace {

// the modifiers a binding can ask for; Caps Lock and Num Lock (with GLFW_LOCK_KEY_MODS) are ignored
constexpr int modifierKeys = GLFW_MOD_SHIFT | GLFW_MOD_CONTROL | GLFW_MOD_ALT | GLFW_MOD_SUPER;

}	// namespace

//------------------------------------------------------------------------------------------------------------
//
//                          InputEvent
//
//------------------------------------------------------------------------------------------------------------

bool InputEvent::pressed(int key) const
{
    return kind == Kind::key && code == key && action == GLFW_PRESS;
}

bool InputEvent::released(int key) const
{
    return kind == Kind::key && code == key && action == GLFW_RELEASE;
}

//------------------------------------------------------------------------------------------------------------
//
//                          InputQueue
//
//------------------------------------------------------------------------------------------------------------

InputQueue::InputQueue(GLFWwindow *target) :
    window(target),
    previousKey(glfwSetKeyCallback(target, onKey)),
    previousMouseButton(glfwSetMouseButtonCallback(target, onMouseButton)),
    previousScroll(glfwSetScrollCallback(target, onScroll))
{
    glfwSetWindowUserPointer(target, this);     // before any callback can run: they run in glfwPollEvents()
}

InputQueue::~InputQueue()
{
    glfwSetKeyCallback(window, previousKey);
    glfwSetMouseButtonCallback(window, previousMouseButton);
    glfwSetScrollCallback(window, previousScroll);
    glfwSetWindowUserPointer(window, nullptr);
}

void InputQueue::push(const InputEvent &event)
{
    events.push_back(event);
}

std::vector<InputEvent> InputQueue::take()
{
    return std::exchange(events, {});
}

void InputQueue::onKey(GLFWwindow *window, int key, int /*scancode*/, int action, int mods)
{
    static_cast<InputQueue *>(glfwGetWindowUserPointer(window))->push(
        InputEvent{.kind = InputEvent::Kind::key, .code = key, .action = action, .mods = mods, .window = window});
}

void InputQueue::onMouseButton(GLFWwindow *window, int button, int action, int mods)
{
    static_cast<InputQueue *>(glfwGetWindowUserPointer(window))->push(
        InputEvent{.kind = InputEvent::Kind::mouseButton, .code = button, .action = action, .mods = mods, .window = window});
}

void InputQueue::onScroll(GLFWwindow *window, double x, double y)
{
    static_cast<InputQueue *>(glfwGetWindowUserPointer(window))->push(
        InputEvent{.kind = InputEvent::Kind::scroll, .x = x, .y = y, .window = window});
}

//------------------------------------------------------------------------------------------------------------
//
//                          KeyBindings
//
//------------------------------------------------------------------------------------------------------------

void KeyBindings::onPress(int key, std::string what, Action action, int mods)
{
    onPress(key, std::move(what), EventAction([action = std::move(action)](const InputEvent &) { action(); }), mods);
}

void KeyBindings::onPress(int key, std::string what, EventAction action, int mods)
{
    table.push_back(Binding{key, GLFW_PRESS, mods, std::move(what), std::move(action)});
}

void KeyBindings::onRelease(int key, std::string what, Action action, int mods)
{
    table.push_back(Binding{key, GLFW_RELEASE, mods, std::move(what),
                            [action = std::move(action)](const InputEvent &) { action(); }});
}

bool KeyBindings::dispatch(const InputEvent &event) const
{
    for (const Binding &binding : table)
        if (matches(binding, event))
        {
            binding.run(event);
            return true;
        }
    return false;
}

bool KeyBindings::binds(int key, int action, int mods) const
{
    const InputEvent event{.kind = InputEvent::Kind::key, .code = key, .action = action, .mods = mods};
    for (const Binding &binding : table)
        if (matches(binding, event))
            return true;
    return false;
}

const std::vector<KeyBindings::Binding> &KeyBindings::list() const
{
    return table;
}

bool KeyBindings::matches(const Binding &binding, const InputEvent &event)
{
    return event.kind == InputEvent::Kind::key
        && event.code == binding.key
        && event.action == binding.action
        && (binding.mods == anyMods || (event.mods & modifierKeys) == binding.mods);
}
