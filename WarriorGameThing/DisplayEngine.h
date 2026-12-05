#pragma once
#include <windows.h>
#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

namespace fs = std::filesystem;

enum class Alignment {
    TOP_LEFT, TOP_CENTER, TOP_RIGHT,
    CENTER_LEFT, CENTER, CENTER_RIGHT,
    BOTTOM_LEFT, BOTTOM_CENTER, BOTTOM_RIGHT
};

struct sprite {
    std::vector<CHAR_INFO> data;
    size_t width = 0;
    size_t height = 0;

    bool empty() const { return data.empty() || width == 0 || height == 0; }
};

struct map {
    std::vector<CHAR_INFO> data;
};

struct LevelData {
    std::vector<std::string> ground;
    std::vector<std::string> objects;

    bool empty() const { return ground.empty() && objects.empty(); }
};

class DisplayEngine {
private:
    HANDLE BufferOne = INVALID_HANDLE_VALUE;
    HANDLE BufferTwo = INVALID_HANDLE_VALUE;
    HANDLE BackBuffer = INVALID_HANDLE_VALUE;

    int screenWidth = 0;
    int screenHeight = 0;

    // Off-screen game canvas and its placement on the main console
    sprite gameScreen;
    bool gameScreenUseAlignment = true;
    Alignment gameScreenAlign = Alignment::CENTER;
    int gameScreenX = 0;
    int gameScreenY = 0;

    static std::wstring utf8ToWide(const std::string& str);
    static void resizeFont(HANDLE hOut);
    static void setFullscreen(HANDLE hOut);
    static void resolveAlignedOrigin(
        int containerW, int containerH,
        int spriteW, int spriteH,
        Alignment align,
        int offsetX, int offsetY,
        int& outX, int& outY
    );
    static void blitToSprite(
        sprite& dest,
        const sprite& src,
        int x, int y,
        bool transparent
    );

public:
    DisplayEngine();
    ~DisplayEngine();

    DisplayEngine(const DisplayEngine&) = delete;
    DisplayEngine& operator=(const DisplayEngine&) = delete;

    // --- Main Screen (Win32 Console Double Buffer) ---
    int getScreenWidth() const { return screenWidth; }
    int getScreenHeight() const { return screenHeight; }

    void clearMainScreen(WORD attributes = 0x00);
    void drawToMainScreen(const sprite& spr, int x, int y, bool transparent = false);
    void drawToMainScreen(
        const sprite& spr,
        Alignment align,
        int offsetX = 0,
        int offsetY = 0,
        bool transparent = false
    );
    void swapBuffers();

    // --- Game Screen (Off-Screen Viewport Canvas) ---
    void createGameScreen(size_t width, size_t height, WORD fillAttributes = 0x00);
    void clearGameScreen(WORD attributes = 0x00);
    const sprite& getGameScreen() const { return gameScreen; }

    void setGameScreenPosition(int x, int y);
    void setGameScreenAlignment(Alignment align, int offsetX = 0, int offsetY = 0);
    void presentGameScreen(bool transparent = false);

    void drawToGameScreen(const sprite& spr, int x, int y, bool transparent = false);
    void drawToGameScreen(
        const sprite& spr,
        Alignment align,
        int offsetX = 0,
        int offsetY = 0,
        bool transparent = false
    );
    void drawTileGridToGameScreen(
        const std::vector<std::string>& grid,
        const std::unordered_map<char, sprite>& legend,
        size_t tileWidth,
        size_t tileHeight,
        bool transparent = false,
        int originX = 0,
        int originY = 0
    );
    void drawLevelToGameScreen(
        const LevelData& level,
        const std::unordered_map<char, sprite>& groundLegend,
        const std::unordered_map<char, sprite>& objectLegend,
        size_t tileWidth,
        size_t tileHeight,
        int originX = 0,
        int originY = 0
    );

    // --- Game Screen UI Drawing (JRPG Menus, Bars, Text) ---
    void drawTextToGameScreen(const std::string& text, int x, int y, WORD attributes = 0x0F);
    void drawBoxToGameScreen(
        int x, int y, int width, int height,
        WORD borderAttr = 0x0F,
        WORD fillAttr = 0x00
    );
    void drawBarToGameScreen(
        int x, int y, int width,
        int current, int maxVal,
        WORD fillAttr,
        WORD emptyAttr = 0x08
    );

    // --- Asset & Level Loading ---
    sprite getSpriteFromTxt(const std::string& path) const;
    sprite getColoredSpriteFromTxt(const std::string& path) const;
    std::vector<sprite> getTilesFromColoredTileset(
        const std::string& path,
        size_t cols = 19,
        size_t rows = 20,
        bool skipEmpty = true
    ) const;
    sprite extractSpriteRegion(const sprite& sheet, size_t x, size_t y, size_t w, size_t h) const;
    std::vector<sprite> bakeTxtAnim(const std::string& folderPath) const;
    LevelData loadLevelFromTxt(const std::string& levelPath) const;
};