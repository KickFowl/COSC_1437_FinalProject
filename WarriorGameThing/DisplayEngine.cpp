#include "DisplayEngine.h"
#include <cstdlib>

void DisplayEngine::resizeFont(HANDLE hOut)
{
    CONSOLE_FONT_INFOEX cfi = { 0 };
    cfi.cbSize = sizeof(CONSOLE_FONT_INFOEX);
    GetCurrentConsoleFontEx(hOut, FALSE, &cfi);

    cfi.dwFontSize.X = 0;
    cfi.dwFontSize.Y = 6;
    cfi.FontFamily = FF_DONTCARE;
    cfi.FontWeight = FW_NORMAL;
    wcscpy_s(cfi.FaceName, L"Consolas");

    SetCurrentConsoleFontEx(hOut, FALSE, &cfi);
}

void DisplayEngine::setFullscreen(HANDLE hOut)
{
    COORD screenSize = GetLargestConsoleWindowSize(hOut);
    SetConsoleDisplayMode(hOut, CONSOLE_FULLSCREEN_MODE, &screenSize);
}

DisplayEngine::DisplayEngine()
{
    BufferOne = CreateConsoleScreenBuffer(
        GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL,
        CONSOLE_TEXTMODE_BUFFER,
        NULL
    );
    BufferTwo = CreateConsoleScreenBuffer(
        GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL,
        CONSOLE_TEXTMODE_BUFFER,
        NULL
    );

    // 1. Fullscreen BufferOne
    SetConsoleActiveScreenBuffer(BufferOne);
    resizeFont(BufferOne);
    setFullscreen(BufferOne);

    // 2. Get the exact visible fullscreen dimensions from srWindow
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    GetConsoleScreenBufferInfo(BufferOne, &csbi);

    COORD exactSize;
    exactSize.X = csbi.srWindow.Right - csbi.srWindow.Left + 1;
    exactSize.Y = csbi.srWindow.Bottom - csbi.srWindow.Top + 1;

    SMALL_RECT exactWindow = { 0, 0, static_cast<SHORT>(exactSize.X - 1), static_cast<SHORT>(exactSize.Y - 1) };

    // Clamp BufferOne's buffer size to remove its scrollbar
    SetConsoleScreenBufferSize(BufferOne, exactSize);
    SetConsoleWindowInfo(BufferOne, TRUE, &exactWindow);

    // 3. Apply the exact same font, buffer size, and window size to BufferTwo
    SetConsoleActiveScreenBuffer(BufferTwo);
    resizeFont(BufferTwo);
    SetConsoleScreenBufferSize(BufferTwo, exactSize);
    SetConsoleWindowInfo(BufferTwo, TRUE, &exactWindow);

    // 4. Start with BufferOne visible and BufferTwo as the hidden back buffer
    SetConsoleActiveScreenBuffer(BufferOne);
    BackBuffer = BufferTwo;
}

void DisplayEngine::swapBuffers()
{
    // Show the buffer we just finished drawing to
    SetConsoleActiveScreenBuffer(BackBuffer);

    // Point BackBuffer to the other buffer for the next frame
    BackBuffer = (BackBuffer == BufferOne) ? BufferTwo : BufferOne;
}

sprite DisplayEngine::getSpriteFromTxt(std::string path)
{
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    if (!GetConsoleScreenBufferInfo(BackBuffer, &csbi)) {
        return sprite{};
    }

    std::ifstream infile(path);
    if (!infile.is_open()) {
        return sprite{};
    }

    std::vector<std::wstring> lines;
    std::string line;
    size_t width = 0;

    while (std::getline(infile, line)) {
        // Strip trailing '\r' if the file uses Windows CRLF line endings
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        std::wstring wline = utf8ToWide(line);
        width = (width > wline.size()) ? width : wline.size();
        lines.push_back(std::move(wline));
    }

    if (lines.empty() || width == 0) {
        return sprite{};
    }

    size_t height = lines.size();

    CHAR_INFO emptyCell{};
    emptyCell.Char.UnicodeChar = L' ';
    emptyCell.Attributes = csbi.wAttributes;

    std::vector<CHAR_INFO> buffer(width * height, emptyCell);

    for (size_t y = 0; y < height; ++y) {
        for (size_t x = 0; x < lines[y].size(); ++x) {
            buffer[y * width + x].Char.UnicodeChar = lines[y][x];
        }
    }

    return sprite{ buffer, width, height };
}

void DisplayEngine::writeSpriteToBuffer(const sprite& output)
{
    if (output.data.empty()) return;

    CONSOLE_SCREEN_BUFFER_INFO csbi;
    if (!GetConsoleScreenBufferInfo(BackBuffer, &csbi)) {
        return;
    }

    COORD bufferSize{ static_cast<SHORT>(output.width), static_cast<SHORT>(output.height) };
    COORD bufferCoord{ 0, 0 };

    WriteConsoleOutputW(BackBuffer, output.data.data(), bufferSize, bufferCoord, &csbi.srWindow);
}

void DisplayEngine::stringToBuffer(std::string output)
{}

std::vector<sprite> DisplayEngine::bakeTxtAnim(std::string path)
{
    std::vector<sprite> anim;

    for (const auto& entry : fs::directory_iterator(path))
    {
        if (entry.is_regular_file() && entry.path().extension() == ".txt")
        {
            sprite frame = getSpriteFromTxt(entry.path().string());
            anim.push_back(frame);
        }
    }

    return anim;
}

std::wstring DisplayEngine::utf8ToWide(const std::string& str)
{
    if (str.empty()) return L"";
    int sizeNeeded = MultiByteToWideChar(CP_UTF8, 0, str.data(), static_cast<int>(str.size()), nullptr, 0);
    std::wstring wstr(sizeNeeded, 0);
    MultiByteToWideChar(CP_UTF8, 0, str.data(), static_cast<int>(str.size()), &wstr[0], sizeNeeded);
    return wstr;
}