#pragma once
#include <windows.h>
#include <array>
#include <vector>

#include "EventHandle.h"

enum class MouseEventType {
    NONE, MOVE, WHEEL,
    LEFT_DOWN, LEFT_UP, LEFT_TAP,
    RIGHT_DOWN, RIGHT_UP
};

// Positions are raw console cells. Any viewport offset is the consumer's job.
struct MouseEvent {
    MouseEventType type = MouseEventType::NONE;
    int x = 0;
    int y = 0;
    int wheelDelta = 0;      // >0 up, <0 down (only set for WHEEL)
    bool leftHeld = false;
    bool rightHeld = false;
};

struct KeyEvent {
    WORD virtualKeyCode = 0;
    char asciiChar = '\0';
    bool keyDown = false;
    bool ctrlPressed = false;
    bool shiftPressed = false;
    bool altPressed = false;
};

class InputManager {
private:
    HANDLE hIn = INVALID_HANDLE_VALUE;
    DWORD originalMode = 0;
    bool modeSaved = false;

    std::array<bool, 256> keysDown{};

    int mouseX = 0;
    int mouseY = 0;
    bool leftDown = false;
    bool rightDown = false;
    int leftDownX = 0;
    int leftDownY = 0;
    int tapTolerance = 2; // max cell movement between down/up to count as a tap

    void handleKeyRecord(const KEY_EVENT_RECORD& rec, EventHandle& hndl);
    void handleMouseRecord(const MOUSE_EVENT_RECORD& rec, EventHandle& hndl);
    void emitMouseEvent(EventHandle& hndl, Events eventType, MouseEventType mouseType, int wheelDelta = 0) const;

public:
    InputManager();
    ~InputManager();

    InputManager(const InputManager&) = delete;
    InputManager& operator=(const InputManager&) = delete;

    // Non-blocking: reads all queued Win32 console input events and pushes them to EventHandle
    void poll(EventHandle& hndl);

    // Direct live-state queries
    bool isKeyDown(WORD vkCode) const;
    int getMouseX() const { return mouseX; }
    int getMouseY() const { return mouseY; }
    bool isLeftMouseDown() const { return leftDown; }
    bool isRightMouseDown() const { return rightDown; }

    void setTapTolerance(int cells) { tapTolerance = cells; }
};