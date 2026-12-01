#pragma once
#include <windows.h>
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
    
public:

};