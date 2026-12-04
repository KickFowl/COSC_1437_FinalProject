#include "DisplayEngine.h"

namespace {
    bool hexCharToNibble(char c, uint8_t& out)
    {
        if (c >= '0' && c <= '9') { out = static_cast<uint8_t>(c - '0'); return true; }
        if (c >= 'A' && c <= 'F') { out = static_cast<uint8_t>(c - 'A' + 10); return true; }
        if (c >= 'a' && c <= 'f') { out = static_cast<uint8_t>(c - 'a' + 10); return true; }
        return false;
    }

    void stripCR(std::string& s)
    {
        if (!s.empty() && s.back() == '\r') {
            s.pop_back();
        }
    }
} // namespace

sprite DisplayEngine::getColoredSpriteFromTxt(const std::string& path)
{
    std::ifstream infile(path, std::ios::binary);
    if (!infile.is_open()) {
        OutputDebugStringA(("Tileset error: failed to open " + path + "\n").c_str());
        return sprite{};
    }

    std::string line;
    if (!std::getline(infile, line)) {
        OutputDebugStringA("Tileset error: empty file\n");
        return sprite{};
    }
    stripCR(line);

    // Strip UTF-8 BOM if present (0xEF 0xBB 0xBF)
    if (line.size() >= 3 &&
        static_cast<unsigned char>(line[0]) == 0xEF &&
        static_cast<unsigned char>(line[1]) == 0xBB &&
        static_cast<unsigned char>(line[2]) == 0xBF) {
        line.erase(0, 3);
    }

    size_t width = 0;
    size_t height = 0;
    {
        std::istringstream header(line);
        if (!(header >> width >> height) || width == 0 || height == 0) {
            OutputDebugStringA(("Tileset error: bad dimensions header: " + line + "\n").c_str());
            return sprite{};
        }
    }

    auto readNonEmptyHeader = [&](const char* expected) -> bool {
        while (std::getline(infile, line)) {
            stripCR(line);
            while (!line.empty() && (line.back() == ' ' || line.back() == '\t')) {
                line.pop_back();
            }
            if (!line.empty()) {
                if (line == expected) return true;
                OutputDebugStringA(("Tileset error: expected " + std::string(expected) + ", got: " + line + "\n").c_str());
                return false;
            }
        }
        OutputDebugStringA(("Tileset error: EOF before " + std::string(expected) + "\n").c_str());
        return false;
        };

    if (!readNonEmptyHeader("[CHARS]")) return sprite{};

    CHAR_INFO emptyCell{};
    emptyCell.Char.UnicodeChar = L' ';
    emptyCell.Attributes = 0x00;

    std::vector<CHAR_INFO> buffer(width * height, emptyCell);

    for (size_t y = 0; y < height; ++y) {
        if (!std::getline(infile, line)) {
            OutputDebugStringA(("Tileset error: EOF in [CHARS] at row " + std::to_string(y) + "\n").c_str());
            return sprite{};
        }
        stripCR(line);
        std::wstring wline = utf8ToWide(line);
        size_t copyLen = (wline.size() < width) ? wline.size() : width;
        for (size_t x = 0; x < copyLen; ++x) {
            buffer[y * width + x].Char.UnicodeChar = wline[x];
        }
    }

    if (!readNonEmptyHeader("[ATTRIBUTES]")) return sprite{};

    for (size_t y = 0; y < height; ++y) {
        if (!std::getline(infile, line)) {
            OutputDebugStringA(("Tileset error: EOF in [ATTRIBUTES] at row " + std::to_string(y) + "\n").c_str());
            return sprite{};
        }
        stripCR(line);
        if (line.size() < width * 2) {
            OutputDebugStringA(("Tileset error: short [ATTRIBUTES] row " + std::to_string(y) + "\n").c_str());
            return sprite{};
        }
        for (size_t x = 0; x < width; ++x) {
            uint8_t hi = 0, lo = 0;
            if (!hexCharToNibble(line[x * 2], hi) || !hexCharToNibble(line[x * 2 + 1], lo)) {
                OutputDebugStringA(("Tileset error: bad hex at row " + std::to_string(y) + "\n").c_str());
                return sprite{};
            }
            buffer[y * width + x].Attributes = static_cast<WORD>((hi << 4) | lo);
        }
    }

    return sprite{ std::move(buffer), width, height };
}

std::vector<sprite> DisplayEngine::getTilesFromColoredTileset(
    const std::string& path,
    size_t cols,
    size_t rows,
    bool skipEmpty)
{
    sprite sheet = getColoredSpriteFromTxt(path);
    if (sheet.data.empty() || cols == 0 || rows == 0) {
        return {};
    }

    std::vector<sprite> tiles;
    tiles.reserve(cols * rows);

    for (size_t ty = 0; ty < rows; ++ty) {
        size_t y0 = (ty * sheet.height) / rows;
        size_t y1 = ((ty + 1) * sheet.height) / rows;
        size_t tileH = y1 - y0;

        for (size_t tx = 0; tx < cols; ++tx) {
            size_t x0 = (tx * sheet.width) / cols;
            size_t x1 = ((tx + 1) * sheet.width) / cols;
            size_t tileW = x1 - x0;

            std::vector<CHAR_INFO> tileData(tileW * tileH);
            bool hasContent = false;

            for (size_t y = 0; y < tileH; ++y) {
                for (size_t x = 0; x < tileW; ++x) {
                    const CHAR_INFO& cell = sheet.data[(y0 + y) * sheet.width + (x0 + x)];
                    tileData[y * tileW + x] = cell;
                    if (cell.Char.UnicodeChar != L' ') {
                        hasContent = true;
                    }
                }
            }

            if (!skipEmpty || hasContent) {
                tiles.push_back(sprite{ std::move(tileData), tileW, tileH });
            }
        }
    }

    return tiles;
}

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

void DisplayEngine::clearBuffer(WORD attributes)
{
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    if (!GetConsoleScreenBufferInfo(BackBuffer, &csbi)) {
        return;
    }

    DWORD cellCount = static_cast<DWORD>(csbi.dwSize.X) * static_cast<DWORD>(csbi.dwSize.Y);
    COORD home{ 0, 0 };
    DWORD written = 0;

    FillConsoleOutputCharacterW(BackBuffer, L' ', cellCount, home, &written);
    FillConsoleOutputAttribute(BackBuffer, attributes, cellCount, home, &written);
}

void DisplayEngine::writeSpriteToBuffer(const sprite& output, SHORT x, SHORT y)
{
    if (output.data.empty() || output.width == 0 || output.height == 0) {
        return;
    }

    CONSOLE_SCREEN_BUFFER_INFO csbi;
    if (!GetConsoleScreenBufferInfo(BackBuffer, &csbi)) {
        return;
    }

    int maxW = csbi.srWindow.Right - csbi.srWindow.Left + 1;
    int maxH = csbi.srWindow.Bottom - csbi.srWindow.Top + 1;

    int spriteW = static_cast<int>(output.width);
    int spriteH = static_cast<int>(output.height);

    // Completely off-screen
    if (x >= maxW || y >= maxH || x + spriteW <= 0 || y + spriteH <= 0) {
        return;
    }

    SHORT srcX = (x < 0) ? static_cast<SHORT>(-x) : 0;
    SHORT srcY = (y < 0) ? static_cast<SHORT>(-y) : 0;

    SHORT dstLeft = (x < 0) ? 0 : x;
    SHORT dstTop = (y < 0) ? 0 : y;
    SHORT dstRight = static_cast<SHORT>((std::min)(x + spriteW - 1, maxW - 1));
    SHORT dstBottom = static_cast<SHORT>((std::min)(y + spriteH - 1, maxH - 1));

    COORD bufferSize{ static_cast<SHORT>(output.width), static_cast<SHORT>(output.height) };
    COORD bufferCoord{ srcX, srcY };
    SMALL_RECT writeRegion{ dstLeft, dstTop, dstRight, dstBottom };

    WriteConsoleOutputW(BackBuffer, output.data.data(), bufferSize, bufferCoord, &writeRegion);
}

std::vector<std::string> DisplayEngine::loadLevelFromTxt(const std::string& levelPath)
{
    std::ifstream infile(levelPath);
    if (!infile.is_open()) {
        return {};
    }

    std::vector<std::string> grid;
    std::string line;
    while (std::getline(infile, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        grid.push_back(std::move(line));
    }
    return grid;
}

void DisplayEngine::drawLevel(
    const std::vector<std::string>& levelGrid,
    const std::unordered_map<char, sprite>& tileLegend,
    size_t tileWidth,
    size_t tileHeight,
    SHORT originX,
    SHORT originY)
{
    for (size_t row = 0; row < levelGrid.size(); ++row) {
        for (size_t col = 0; col < levelGrid[row].size(); ++col) {
            char symbol = levelGrid[row][col];
            auto it = tileLegend.find(symbol);
            if (it == tileLegend.end()) {
                continue; // skip spaces or unmapped symbols
            }

            SHORT drawX = static_cast<SHORT>(originX + static_cast<int>(col * tileWidth));
            SHORT drawY = static_cast<SHORT>(originY + static_cast<int>(row * tileHeight));
            writeSpriteToBuffer(it->second, drawX, drawY);
        }
    }
}

void DisplayEngine::writeSpriteTransparent(const sprite& output, SHORT x, SHORT y)
{
    if (output.data.empty() || output.width == 0 || output.height == 0) {
        return;
    }

    CONSOLE_SCREEN_BUFFER_INFO csbi;
    if (!GetConsoleScreenBufferInfo(BackBuffer, &csbi)) {
        return;
    }

    int maxW = csbi.srWindow.Right - csbi.srWindow.Left + 1;
    int maxH = csbi.srWindow.Bottom - csbi.srWindow.Top + 1;
    int spriteW = static_cast<int>(output.width);
    int spriteH = static_cast<int>(output.height);

    if (x >= maxW || y >= maxH || x + spriteW <= 0 || y + spriteH <= 0) {
        return;
    }

    SHORT srcX = (x < 0) ? static_cast<SHORT>(-x) : 0;
    SHORT srcY = (y < 0) ? static_cast<SHORT>(-y) : 0;

    SHORT dstLeft = (x < 0) ? 0 : x;
    SHORT dstTop = (y < 0) ? 0 : y;
    SHORT dstRight = static_cast<SHORT>((std::min)(x + spriteW - 1, maxW - 1));
    SHORT dstBottom = static_cast<SHORT>((std::min)(y + spriteH - 1, maxH - 1));

    SHORT regionW = static_cast<SHORT>(dstRight - dstLeft + 1);
    SHORT regionH = static_cast<SHORT>(dstBottom - dstTop + 1);

    std::vector<CHAR_INFO> composited(static_cast<size_t>(regionW) * regionH);
    COORD regionSize{ regionW, regionH };
    COORD zeroCoord{ 0, 0 };
    SMALL_RECT readWriteRegion{ dstLeft, dstTop, dstRight, dstBottom };

    if (!ReadConsoleOutputW(BackBuffer, composited.data(), regionSize, zeroCoord, &readWriteRegion)) {
        return;
    }

    for (SHORT ry = 0; ry < regionH; ++ry) {
        for (SHORT rx = 0; rx < regionW; ++rx) {
            const CHAR_INFO& cell =
                output.data[static_cast<size_t>(srcY + ry) * output.width + static_cast<size_t>(srcX + rx)];
            if (cell.Char.UnicodeChar != L' ') {
                composited[static_cast<size_t>(ry) * regionW + rx] = cell;
            }
        }
    }

    WriteConsoleOutputW(BackBuffer, composited.data(), regionSize, zeroCoord, &readWriteRegion);
}

bool DisplayEngine::loadLayeredLevelFromTxt(
    const std::string& levelPath,
    std::vector<std::string>& groundGrid,
    std::vector<std::string>& objectGrid)
{
    std::ifstream infile(levelPath);
    if (!infile.is_open()) {
        return false;
    }

    groundGrid.clear();
    objectGrid.clear();

    enum class Section { NONE, GROUND, OBJECTS } section = Section::NONE;
    std::string line;

    while (std::getline(infile, line)) {
        stripCR(line);
        if (line == "[GROUND]") {
            section = Section::GROUND;
            continue;
        }
        if (line == "[OBJECTS]") {
            section = Section::OBJECTS;
            continue;
        }
        if (line.empty()) {
            continue;
        }
        if (section == Section::GROUND) {
            groundGrid.push_back(line);
        }
        else if (section == Section::OBJECTS) {
            objectGrid.push_back(line);
        }
    }

    return !groundGrid.empty();
}

void DisplayEngine::drawObjects(
    const std::vector<std::string>& objectGrid,
    const std::unordered_map<char, sprite>& objectLegend,
    size_t tileWidth,
    size_t tileHeight,
    SHORT originX,
    SHORT originY)
{
    for (size_t row = 0; row < objectGrid.size(); ++row) {
        for (size_t col = 0; col < objectGrid[row].size(); ++col) {
            char symbol = objectGrid[row][col];
            if (symbol == ' ') continue;

            auto it = objectLegend.find(symbol);
            if (it == objectLegend.end()) continue;

            SHORT drawX = static_cast<SHORT>(originX + static_cast<int>(col * tileWidth));
            SHORT drawY = static_cast<SHORT>(originY + static_cast<int>(row * tileHeight));
            writeSpriteTransparent(it->second, drawX, drawY);
        }
    }
}

sprite DisplayEngine::extractSpriteRegion(const sprite& sheet, size_t x, size_t y, size_t w, size_t h)
{
    if (sheet.data.empty() || x >= sheet.width || y >= sheet.height || w == 0 || h == 0) {
        return sprite{};
    }

    size_t clampedW = (std::min)(w, sheet.width - x);
    size_t clampedH = (std::min)(h, sheet.height - y);

    std::vector<CHAR_INFO> out(clampedW * clampedH);
    for (size_t row = 0; row < clampedH; ++row) {
        for (size_t col = 0; col < clampedW; ++col) {
            out[row * clampedW + col] = sheet.data[(y + row) * sheet.width + (x + col)];
        }
    }
    return sprite{ std::move(out), clampedW, clampedH };
}