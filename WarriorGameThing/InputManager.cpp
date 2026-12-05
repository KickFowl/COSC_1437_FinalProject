#include "InputManager.h"
#include <cmath>

InputManager::InputManager()
{
    hIn = GetStdHandle(STD_INPUT_HANDLE);
    if (hIn == INVALID_HANDLE_VALUE || hIn == NULL) {
        return;
    }

    if (GetConsoleMode(hIn, &originalMode)) {
        modeSaved = true;

        // Enable mouse + window events and disable Quick Edit Mode so clicks don't freeze conhost
        DWORD newMode = originalMode;
        newMode |= (ENABLE_EXTENDED_FLAGS | ENABLE_MOUSE_INPUT | ENABLE_WINDOW_INPUT);
        newMode &= ~ENABLE_QUICK_EDIT_MODE;
        SetConsoleMode(hIn, newMode);
    }
}

InputManager::~InputManager()
{
    if (modeSaved && hIn != INVALID_HANDLE_VALUE && hIn != NULL) {
        SetConsoleMode(hIn, originalMode);
    }
}

void InputManager::poll(EventHandle& hndl)
{
    if (hIn == INVALID_HANDLE_VALUE || hIn == NULL) {
        return;
    }

    DWORD numEvents = 0;
    if (!GetNumberOfConsoleInputEvents(hIn, &numEvents) || numEvents == 0) {
        return;
    }

    std::vector<INPUT_RECORD> records(numEvents);
    DWORD eventsRead = 0;
    if (!ReadConsoleInputW(hIn, records.data(), numEvents, &eventsRead)) {
        return;
    }

    for (DWORD i = 0; i < eventsRead; ++i) {
        switch (records[i].EventType) {
        case KEY_EVENT:
            handleKeyRecord(records[i].Event.KeyEvent, hndl);
            break;
        case MOUSE_EVENT:
            handleMouseRecord(records[i].Event.MouseEvent, hndl);
            break;
        default:
            break;
        }
    }
}

void InputManager::handleKeyRecord(const KEY_EVENT_RECORD& rec, EventHandle& hndl)
{
    WORD vk = rec.wVirtualKeyCode;
    bool isDown = (rec.bKeyDown != FALSE);

    if (vk < keysDown.size()) {
        keysDown[vk] = isDown;
    }

    if (!isDown) {
        return;
    }

    DWORD ctrlState = rec.dwControlKeyState;

    KeyEvent ke;
    ke.virtualKeyCode = vk;
    ke.asciiChar = static_cast<char>(rec.uChar.AsciiChar);
    ke.keyDown = true;
    ke.ctrlPressed = (ctrlState & (LEFT_CTRL_PRESSED | RIGHT_CTRL_PRESSED)) != 0;
    ke.shiftPressed = (ctrlState & SHIFT_PRESSED) != 0;
    ke.altPressed = (ctrlState & (LEFT_ALT_PRESSED | RIGHT_ALT_PRESSED)) != 0;

    Event ev = hndl.addEvent<KeyEvent>(ke);
    ev->type = Events::KEY_DOWN;

    if (vk == VK_ESCAPE) {
        Event esc = hndl.addEvent();
        esc->type = Events::ESCAPE;
    }
}

void InputManager::handleMouseRecord(const MOUSE_EVENT_RECORD& rec, EventHandle& hndl)
{
    mouseX = rec.dwMousePosition.X;
    mouseY = rec.dwMousePosition.Y;

    bool newLeft = (rec.dwButtonState & FROM_LEFT_1ST_BUTTON_PRESSED) != 0;
    bool newRight = (rec.dwButtonState & RIGHTMOST_BUTTON_PRESSED) != 0;

    bool prevLeft = leftDown;
    bool prevRight = rightDown;

    leftDown = newLeft;
    rightDown = newRight;

    // 1. Mouse move
    if (rec.dwEventFlags & MOUSE_MOVED) {
        emitMouseEvent(hndl, Events::MOUSE_MOVE, MouseEventType::MOVE);
    }

    // 2. Mouse wheel
    if (rec.dwEventFlags & MOUSE_WHEELED) {
        int delta = static_cast<SHORT>(HIWORD(rec.dwButtonState));
        emitMouseEvent(hndl, Events::MOUSE_WHEEL, MouseEventType::WHEEL, delta);
    }

    // 3. Left button transitions + tap detection
    if (newLeft && !prevLeft) {
        leftDownX = mouseX;
        leftDownY = mouseY;
        emitMouseEvent(hndl, Events::MOUSE_LEFT_DOWN, MouseEventType::LEFT_DOWN);
    }
    else if (!newLeft && prevLeft) {
        emitMouseEvent(hndl, Events::MOUSE_LEFT_UP, MouseEventType::LEFT_UP);

        int dx = std::abs(mouseX - leftDownX);
        int dy = std::abs(mouseY - leftDownY);
        if (dx <= tapTolerance && dy <= tapTolerance) {
            emitMouseEvent(hndl, Events::MOUSE_LEFT_TAP, MouseEventType::LEFT_TAP);
        }
    }

    // 4. Right button transitions
    if (newRight && !prevRight) {
        emitMouseEvent(hndl, Events::MOUSE_RIGHT_DOWN, MouseEventType::RIGHT_DOWN);
    }
    else if (!newRight && prevRight) {
        emitMouseEvent(hndl, Events::MOUSE_RIGHT_UP, MouseEventType::RIGHT_UP);
    }
}

void InputManager::emitMouseEvent(
    EventHandle& hndl,
    Events eventType,
    MouseEventType mouseType,
    int wheelDelta) const
{
    MouseEvent me;
    me.type = mouseType;
    me.x = mouseX;
    me.y = mouseY;
    me.wheelDelta = wheelDelta;
    me.leftHeld = leftDown;
    me.rightHeld = rightDown;

    Event ev = hndl.addEvent<MouseEvent>(me);
    ev->type = eventType;
}

bool InputManager::isKeyDown(WORD vkCode) const
{
    if (vkCode >= keysDown.size()) {
        return false;
    }
    return keysDown[vkCode];
}