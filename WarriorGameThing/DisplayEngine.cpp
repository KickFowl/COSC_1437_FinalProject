#include "DisplayEngine.h"

namespace {
    struct ClipRect {
        int srcX = 0, srcY = 0;
        int dstX = 0, dstY = 0;
        int width = 0, height = 0;
        bool visible = false;
    };

    ClipRect computeClipRect(int dstW, int dstH, int srcW, int srcH, int x, int y)
    {
        ClipRect r;
        if (dstW <= 0 || dstH <= 0 || srcW <= 0 || srcH <= 0) return r;
        if (x >= dstW || y >= dstH || x + srcW <= 0 || y + srcH <= 0) return r;

        r.srcX = (x < 0) ? -x : 0;
        r.srcY = (y < 0) ? -y : 0;
        r.dstX = (x < 0) ? 0 : x;
        r.dstY = (y < 0) ? 0 : y;

        int dstRight = (std::min)(x + srcW, dstW);
        int dstBottom = (std::min)(y + srcH, dstH);

        r.width = dstRight - r.dstX;
        r.height = dstBottom - r.dstY;
        r.visible = (r.width > 0 && r.height > 0);
        return r;
    }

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

    void stripUtf8Bom(std::string& s)
    {
        if (s.size() >= 3 &&
            static_cast<unsigned char>(s[0]) == 0xEF &&
            static_cast<unsigned char>(s[1]) == 0xBB &&
            static_cast<unsigned char>(s[2]) == 0xBF) {
            s.erase(0, 3);
        }
    }

    std::string trimRightSpaces(std::string s)
    {
        while (!s.empty() && (s.back() == ' ' || s.back() == '\t')) {
            s.pop_back();
        }
        return s;
    }
} // namespace

// ============================================================================
// Private Helpers
// ============================================================================

std::wstring DisplayEngine::utf8ToWide(const std::string& str)
{
    if (str.empty()) return L"";
    int sizeNeeded = MultiByteToWideChar(
        CP_UTF8, 0, str.data(), static_cast<int>(str.size()), nullptr, 0
    );
    std::wstring wstr(static_cast<size_t>(sizeNeeded), L'\0');
    MultiByteToWideChar(
        CP_UTF8, 0, str.data(), static_cast<int>(str.size()), &wstr[0], sizeNeeded
    );
    return wstr;
}

void DisplayEngine::resizeFont(HANDLE hOut)
{
    CONSOLE_FONT_INFOEX cfi{};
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

void DisplayEngine::resolveAlignedOrigin(
    int containerW, int containerH,
    int spriteW, int spriteH,
    Alignment align,
    int offsetX, int offsetY,
    int& outX, int& outY)
{
    switch (align) {
    case Alignment::TOP_LEFT:
    case Alignment::CENTER_LEFT:
    case Alignment::BOTTOM_LEFT:
        outX = 0;
        break;
    case Alignment::TOP_CENTER:
    case Alignment::CENTER:
    case Alignment::BOTTOM_CENTER:
        outX = (containerW - spriteW) / 2;
        break;
    case Alignment::TOP_RIGHT:
    case Alignment::CENTER_RIGHT:
    case Alignment::BOTTOM_RIGHT:
        outX = containerW - spriteW;
        break;
    }

    switch (align) {
    case Alignment::TOP_LEFT:
    case Alignment::TOP_CENTER:
    case Alignment::TOP_RIGHT:
        outY = 0;
        break;
    case Alignment::CENTER_LEFT:
    case Alignment::CENTER:
    case Alignment::CENTER_RIGHT:
        outY = (containerH - spriteH) / 2;
        break;
    case Alignment::BOTTOM_LEFT:
    case Alignment::BOTTOM_CENTER:
    case Alignment::BOTTOM_RIGHT:
        outY = containerH - spriteH;
        break;
    }

    outX += offsetX;
    outY += offsetY;
}

void DisplayEngine::blitToSprite(
    sprite& dest,
    const sprite& src,
    int x, int y,
    bool transparent)
{
    if (dest.empty() || src.empty()) return;

    ClipRect clip = computeClipRect(
        static_cast<int>(dest.width), static_cast<int>(dest.height),
        static_cast<int>(src.width), static_cast<int>(src.height),
        x, y
    );
    if (!clip.visible) return;

    for (int row = 0; row < clip.height; ++row) {
        size_t srcRowOffset = static_cast<size_t>(clip.srcY + row) * src.width;
        size_t dstRowOffset = static_cast<size_t>(clip.dstY + row) * dest.width;

        for (int col = 0; col < clip.width; ++col) {
            const CHAR_INFO& cell = src.data[srcRowOffset + static_cast<size_t>(clip.srcX + col)];
            if (!transparent || cell.Char.UnicodeChar != L' ') {
                dest.data[dstRowOffset + static_cast<size_t>(clip.dstX + col)] = cell;
            }
        }
    }
}

// ============================================================================
// Lifecycle
// ============================================================================

DisplayEngine::DisplayEngine()
{
    auto createBuffer = []() {
        return CreateConsoleScreenBuffer(
            GENERIC_READ | GENERIC_WRITE,
            FILE_SHARE_READ | FILE_SHARE_WRITE,
            NULL,
            CONSOLE_TEXTMODE_BUFFER,
            NULL
        );
        };

    BufferOne = createBuffer();
    BufferTwo = createBuffer();

    // Fullscreen BufferOne and read exact visible dimensions
    SetConsoleActiveScreenBuffer(BufferOne);
    resizeFont(BufferOne);
    setFullscreen(BufferOne);

    CONSOLE_SCREEN_BUFFER_INFO csbi{};
    GetConsoleScreenBufferInfo(BufferOne, &csbi);

    screenWidth = csbi.srWindow.Right - csbi.srWindow.Left + 1;
    screenHeight = csbi.srWindow.Bottom - csbi.srWindow.Top + 1;

    COORD exactSize{ static_cast<SHORT>(screenWidth), static_cast<SHORT>(screenHeight) };
    SMALL_RECT exactWindow{ 0, 0, static_cast<SHORT>(screenWidth - 1), static_cast<SHORT>(screenHeight - 1) };

    // Remove scrollbars on BufferOne
    SetConsoleScreenBufferSize(BufferOne, exactSize);
    SetConsoleWindowInfo(BufferOne, TRUE, &exactWindow);

    // Match BufferTwo to BufferOne
    SetConsoleActiveScreenBuffer(BufferTwo);
    resizeFont(BufferTwo);
    SetConsoleScreenBufferSize(BufferTwo, exactSize);
    SetConsoleWindowInfo(BufferTwo, TRUE, &exactWindow);

    // Start showing BufferOne while drawing to BufferTwo
    SetConsoleActiveScreenBuffer(BufferOne);
    BackBuffer = BufferTwo;

    // Default game screen to full screen size until user calls createGameScreen(...)
    createGameScreen(static_cast<size_t>(screenWidth), static_cast<size_t>(screenHeight));
}

DisplayEngine::~DisplayEngine()
{
    if (BufferOne != INVALID_HANDLE_VALUE) CloseHandle(BufferOne);
    if (BufferTwo != INVALID_HANDLE_VALUE) CloseHandle(BufferTwo);
}

// ============================================================================
// Main Screen (Win32 Console Double Buffer)
// ============================================================================

void DisplayEngine::clearMainScreen(WORD attributes)
{
    DWORD cellCount = static_cast<DWORD>(screenWidth) * static_cast<DWORD>(screenHeight);
    COORD home{ 0, 0 };
    DWORD written = 0;

    FillConsoleOutputCharacterW(BackBuffer, L' ', cellCount, home, &written);
    FillConsoleOutputAttribute(BackBuffer, attributes, cellCount, home, &written);
}

void DisplayEngine::drawToMainScreen(const sprite& spr, int x, int y, bool transparent)
{
    if (spr.empty()) return;

    ClipRect clip = computeClipRect(
        screenWidth, screenHeight,
        static_cast<int>(spr.width), static_cast<int>(spr.height),
        x, y
    );
    if (!clip.visible) return;

    SMALL_RECT writeRegion{
        static_cast<SHORT>(clip.dstX),
        static_cast<SHORT>(clip.dstY),
        static_cast<SHORT>(clip.dstX + clip.width - 1),
        static_cast<SHORT>(clip.dstY + clip.height - 1)
    };

    if (!transparent) {
        COORD bufSize{ static_cast<SHORT>(spr.width), static_cast<SHORT>(spr.height) };
        COORD bufCoord{ static_cast<SHORT>(clip.srcX), static_cast<SHORT>(clip.srcY) };
        WriteConsoleOutputW(BackBuffer, spr.data.data(), bufSize, bufCoord, &writeRegion);
        return;
    }

    // Transparent blit onto console BackBuffer
    COORD regionSize{ static_cast<SHORT>(clip.width), static_cast<SHORT>(clip.height) };
    COORD zeroCoord{ 0, 0 };
    std::vector<CHAR_INFO> composited(static_cast<size_t>(clip.width) * static_cast<size_t>(clip.height));

    if (!ReadConsoleOutputW(BackBuffer, composited.data(), regionSize, zeroCoord, &writeRegion)) {
        return;
    }

    for (int row = 0; row < clip.height; ++row) {
        size_t srcRow = static_cast<size_t>(clip.srcY + row) * spr.width;
        size_t dstRow = static_cast<size_t>(row) * static_cast<size_t>(clip.width);
        for (int col = 0; col < clip.width; ++col) {
            const CHAR_INFO& cell = spr.data[srcRow + static_cast<size_t>(clip.srcX + col)];
            if (cell.Char.UnicodeChar != L' ') {
                composited[dstRow + static_cast<size_t>(col)] = cell;
            }
        }
    }

    WriteConsoleOutputW(BackBuffer, composited.data(), regionSize, zeroCoord, &writeRegion);
}

void DisplayEngine::drawToMainScreen(
    const sprite& spr,
    Alignment align,
    int offsetX,
    int offsetY,
    bool transparent)
{
    if (spr.empty()) return;

    int x = 0, y = 0;
    resolveAlignedOrigin(
        screenWidth, screenHeight,
        static_cast<int>(spr.width), static_cast<int>(spr.height),
        align, offsetX, offsetY,
        x, y
    );
    drawToMainScreen(spr, x, y, transparent);
}

void DisplayEngine::swapBuffers()
{
    SetConsoleActiveScreenBuffer(BackBuffer);
    BackBuffer = (BackBuffer == BufferOne) ? BufferTwo : BufferOne;
}

// ============================================================================
// Game Screen (Off-Screen Viewport Canvas)
// ============================================================================

void DisplayEngine::createGameScreen(size_t width, size_t height, WORD fillAttributes)
{
    gameScreen.width = width;
    gameScreen.height = height;
    CHAR_INFO blank{};
    blank.Char.UnicodeChar = L' ';
    blank.Attributes = fillAttributes;
    gameScreen.data.assign(width * height, blank);
}

void DisplayEngine::clearGameScreen(WORD attributes)
{
    CHAR_INFO blank{};
    blank.Char.UnicodeChar = L' ';
    blank.Attributes = attributes;
    std::fill(gameScreen.data.begin(), gameScreen.data.end(), blank);
}

void DisplayEngine::setGameScreenPosition(int x, int y)
{
    gameScreenUseAlignment = false;
    gameScreenX = x;
    gameScreenY = y;
}

void DisplayEngine::setGameScreenAlignment(Alignment align, int offsetX, int offsetY)
{
    gameScreenUseAlignment = true;
    gameScreenAlign = align;
    gameScreenX = offsetX;
    gameScreenY = offsetY;
}

void DisplayEngine::presentGameScreen(bool transparent)
{
    if (gameScreen.empty()) return;

    if (gameScreenUseAlignment) {
        drawToMainScreen(gameScreen, gameScreenAlign, gameScreenX, gameScreenY, transparent);
    }
    else {
        drawToMainScreen(gameScreen, gameScreenX, gameScreenY, transparent);
    }
}

void DisplayEngine::drawToGameScreen(const sprite& spr, int x, int y, bool transparent)
{
    blitToSprite(gameScreen, spr, x, y, transparent);
}

void DisplayEngine::drawToGameScreen(
    const sprite& spr,
    Alignment align,
    int offsetX,
    int offsetY,
    bool transparent)
{
    if (gameScreen.empty() || spr.empty()) return;

    int x = 0, y = 0;
    resolveAlignedOrigin(
        static_cast<int>(gameScreen.width), static_cast<int>(gameScreen.height),
        static_cast<int>(spr.width), static_cast<int>(spr.height),
        align, offsetX, offsetY,
        x, y
    );
    blitToSprite(gameScreen, spr, x, y, transparent);
}

void DisplayEngine::drawTileGridToGameScreen(
    const std::vector<std::string>& grid,
    const std::unordered_map<char, sprite>& legend,
    size_t tileWidth,
    size_t tileHeight,
    bool transparent,
    int originX,
    int originY)
{
    for (size_t row = 0; row < grid.size(); ++row) {
        for (size_t col = 0; col < grid[row].size(); ++col) {
            char symbol = grid[row][col];
            if (transparent && symbol == ' ') continue;

            auto it = legend.find(symbol);
            if (it == legend.end()) continue;

            int drawX = originX + static_cast<int>(col * tileWidth);
            int drawY = originY + static_cast<int>(row * tileHeight);
            blitToSprite(gameScreen, it->second, drawX, drawY, transparent);
        }
    }
}

void DisplayEngine::drawLevelToGameScreen(
    const LevelData& level,
    const std::unordered_map<char, sprite>& groundLegend,
    const std::unordered_map<char, sprite>& objectLegend,
    size_t tileWidth,
    size_t tileHeight,
    int originX,
    int originY)
{
    drawTileGridToGameScreen(level.ground, groundLegend, tileWidth, tileHeight, false, originX, originY);
    drawTileGridToGameScreen(level.objects, objectLegend, tileWidth, tileHeight, true, originX, originY);
}

void DisplayEngine::drawTextToGameScreen(const std::string& text, int x, int y, WORD attributes)
{
    if (gameScreen.empty() || y < 0 || y >= static_cast<int>(gameScreen.height)) return;

    std::wstring wtext = utf8ToWide(text);
    int gsW = static_cast<int>(gameScreen.width);
    size_t rowOffset = static_cast<size_t>(y) * gameScreen.width;

    for (size_t i = 0; i < wtext.size(); ++i) {
        int gx = x + static_cast<int>(i);
        if (gx < 0) continue;
        if (gx >= gsW) break;
        CHAR_INFO cell{};
        cell.Char.UnicodeChar = wtext[i];
        cell.Attributes = attributes;
        gameScreen.data[rowOffset + static_cast<size_t>(gx)] = cell;
    }
}

void DisplayEngine::drawBoxToGameScreen(
    int x, int y, int width, int height,
    WORD borderAttr,
    WORD fillAttr)
{
    if (gameScreen.empty() || width < 2 || height < 2) return;

    int gsW = static_cast<int>(gameScreen.width);
    int gsH = static_cast<int>(gameScreen.height);

    for (int row = 0; row < height; ++row) {
        int gy = y + row;
        if (gy < 0 || gy >= gsH) continue;
        size_t rowOffset = static_cast<size_t>(gy) * gameScreen.width;

        for (int col = 0; col < width; ++col) {
            int gx = x + col;
            if (gx < 0 || gx >= gsW) continue;

            CHAR_INFO cell{};
            if (row == 0 && col == 0) {
                cell.Char.UnicodeChar = L'\u2554'; // ╔
                cell.Attributes = borderAttr;
            }
            else if (row == 0 && col == width - 1) {
                cell.Char.UnicodeChar = L'\u2557'; // ╗
                cell.Attributes = borderAttr;
            }
            else if (row == height - 1 && col == 0) {
                cell.Char.UnicodeChar = L'\u255A'; // ╚
                cell.Attributes = borderAttr;
            }
            else if (row == height - 1 && col == width - 1) {
                cell.Char.UnicodeChar = L'\u255D'; // ╝
                cell.Attributes = borderAttr;
            }
            else if (row == 0 || row == height - 1) {
                cell.Char.UnicodeChar = L'\u2550'; // ═
                cell.Attributes = borderAttr;
            }
            else if (col == 0 || col == width - 1) {
                cell.Char.UnicodeChar = L'\u2551'; // ║
                cell.Attributes = borderAttr;
            }
            else {
                cell.Char.UnicodeChar = L' ';
                cell.Attributes = fillAttr;
            }
            gameScreen.data[rowOffset + static_cast<size_t>(gx)] = cell;
        }
    }
}

void DisplayEngine::drawBarToGameScreen(
    int x, int y, int width,
    int current, int maxVal,
    WORD fillAttr,
    WORD emptyAttr)
{
    if (gameScreen.empty() || width <= 0 || y < 0 || y >= static_cast<int>(gameScreen.height)) return;

    int clamped = (std::max)(0, (std::min)(current, (std::max)(1, maxVal)));
    int filled = (maxVal > 0) ? (clamped * width) / maxVal : 0;
    if (clamped > 0 && filled == 0) filled = 1;

    int gsW = static_cast<int>(gameScreen.width);
    size_t rowOffset = static_cast<size_t>(y) * gameScreen.width;

    for (int i = 0; i < width; ++i) {
        int gx = x + i;
        if (gx < 0 || gx >= gsW) continue;

        CHAR_INFO cell{};
        if (i < filled) {
            cell.Char.UnicodeChar = L'\u2588'; // █
            cell.Attributes = fillAttr;
        }
        else {
            cell.Char.UnicodeChar = L'\u2591'; // ░
            cell.Attributes = emptyAttr;
        }
        gameScreen.data[rowOffset + static_cast<size_t>(gx)] = cell;
    }
}

// ============================================================================
// Asset & Level Loading
// ============================================================================

sprite DisplayEngine::getSpriteFromTxt(const std::string& path) const
{
    CONSOLE_SCREEN_BUFFER_INFO csbi{};
    if (!GetConsoleScreenBufferInfo(BackBuffer, &csbi)) {
        return sprite{};
    }

    std::ifstream infile(path, std::ios::binary);
    if (!infile.is_open()) {
        return sprite{};
    }

    std::vector<std::wstring> lines;
    std::string line;
    size_t width = 0;
    bool firstLine = true;

    while (std::getline(infile, line)) {
        stripCR(line);
        if (firstLine) {
            stripUtf8Bom(line);
            firstLine = false;
        }
        std::wstring wline = utf8ToWide(line);
        width = (std::max)(width, wline.size());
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

    return sprite{ std::move(buffer), width, height };
}

sprite DisplayEngine::getColoredSpriteFromTxt(const std::string& path) const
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
    stripUtf8Bom(line);

    size_t width = 0;
    size_t height = 0;
    {
        std::istringstream header(line);
        if (!(header >> width >> height) || width == 0 || height == 0) {
            OutputDebugStringA(("Tileset error: bad dimensions header: " + line + "\n").c_str());
            return sprite{};
        }
    }

    auto readHeader = [&](const char* expected) -> bool {
        while (std::getline(infile, line)) {
            stripCR(line);
            std::string trimmed = trimRightSpaces(line);
            if (!trimmed.empty()) {
                if (trimmed == expected) return true;
                OutputDebugStringA(("Tileset error: expected " + std::string(expected) + ", got: " + trimmed + "\n").c_str());
                return false;
            }
        }
        OutputDebugStringA(("Tileset error: EOF before " + std::string(expected) + "\n").c_str());
        return false;
        };

    if (!readHeader("[CHARS]")) return sprite{};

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
        size_t copyLen = (std::min)(wline.size(), width);
        for (size_t x = 0; x < copyLen; ++x) {
            buffer[y * width + x].Char.UnicodeChar = wline[x];
        }
    }

    if (!readHeader("[ATTRIBUTES]")) return sprite{};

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
    bool skipEmpty) const
{
    sprite sheet = getColoredSpriteFromTxt(path);
    if (sheet.empty() || cols == 0 || rows == 0) {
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

            sprite tile = extractSpriteRegion(sheet, x0, y0, tileW, tileH);

            bool hasContent = !skipEmpty;
            if (skipEmpty) {
                for (const CHAR_INFO& cell : tile.data) {
                    if (cell.Char.UnicodeChar != L' ') {
                        hasContent = true;
                        break;
                    }
                }
            }

            if (hasContent) {
                tiles.push_back(std::move(tile));
            }
        }
    }

    return tiles;
}

sprite DisplayEngine::extractSpriteRegion(const sprite& sheet, size_t x, size_t y, size_t w, size_t h) const
{
    if (sheet.empty() || x >= sheet.width || y >= sheet.height || w == 0 || h == 0) {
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

std::vector<sprite> DisplayEngine::bakeTxtAnim(const std::string& folderPath) const
{
    std::vector<sprite> anim;
    for (const auto& entry : fs::directory_iterator(folderPath)) {
        if (entry.is_regular_file() && entry.path().extension() == ".txt") {
            anim.push_back(getSpriteFromTxt(entry.path().string()));
        }
    }
    return anim;
}

LevelData DisplayEngine::loadLevelFromTxt(const std::string& levelPath) const
{
    LevelData level;
    std::ifstream infile(levelPath, std::ios::binary);
    if (!infile.is_open()) {
        OutputDebugStringA(("Level error: failed to open " + levelPath + "\n").c_str());
        return level;
    }

    enum class Section { DEFAULT, GROUND, OBJECTS } section = Section::DEFAULT;
    std::string line;
    bool firstLine = true;

    while (std::getline(infile, line)) {
        stripCR(line);
        if (firstLine) {
            stripUtf8Bom(line);
            firstLine = false;
        }

        std::string trimmed = trimRightSpaces(line);
        if (trimmed == "[GROUND]") {
            section = Section::GROUND;
            continue;
        }
        if (trimmed == "[OBJECTS]") {
            section = Section::OBJECTS;
            continue;
        }
        if (line.empty()) {
            continue;
        }

        if (section == Section::OBJECTS) {
            level.objects.push_back(std::move(line));
        }
        else {
            level.ground.push_back(std::move(line));
        }
    }

    return level;
}