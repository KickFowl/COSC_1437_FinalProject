#pragma once
#include <windows.h>
#include <vector>
#include <string>
#include <algorithm>
#include <unordered_map>
#include <functional>
#include <fstream>
#include <sstream>
#include <cmath>
#include <filesystem>
#include <cstdint>

enum alignment {
    LEFT_TOP, CENTER, RIGHT_TOP
};

namespace fs = std::filesystem;

struct sprite {
    std::vector<CHAR_INFO> data;
    size_t width, height;
};

struct map {
    std::vector<CHAR_INFO> data;
};

class DisplayEngine {
private:
    std::wstring utf8ToWide(const std::string& str);

    void resizeFont(HANDLE hOut);
    void setFullscreen(HANDLE hOut);

    void stringToBuffer(std::string output);

    HANDLE BufferOne;
    HANDLE BufferTwo;
    HANDLE BackBuffer;

public:

    DisplayEngine();

    void swapBuffers();

    void writeSpriteToBuffer(const sprite& output);
    void writeSpriteToBuffer(const sprite& output, SHORT x, SHORT y);
    void writeSpriteTransparent(const sprite& output, SHORT x, SHORT y);


    sprite getSpriteFromTxt(std::string path);
    sprite getColoredSpriteFromTxt(const std::string& path);
    std::vector<sprite> getTilesFromColoredTileset(
        const std::string& path,
        size_t cols = 19,
        size_t rows = 20,
        bool skipEmpty = true
    );

    void clearBuffer(WORD attributes = 0x00);

    std::vector<std::string> loadLevelFromTxt(const std::string& levelPath);
    void drawLevel(
        const std::vector<std::string>& levelGrid,
        const std::unordered_map<char, sprite>& tileLegend,
        size_t tileWidth,
        size_t tileHeight,
        SHORT originX = 0,
        SHORT originY = 0
    );


    bool loadLayeredLevelFromTxt(
        const std::string& levelPath,
        std::vector<std::string>& groundGrid,
        std::vector<std::string>& objectGrid
    );

    void drawObjects(
        const std::vector<std::string>& objectGrid,
        const std::unordered_map<char, sprite>& objectLegend,
        size_t tileWidth,
        size_t tileHeight,
        SHORT originX = 0,
        SHORT originY = 0
    );

    sprite extractSpriteRegion(const sprite& sheet, size_t x, size_t y, size_t w, size_t h);

    std::vector <sprite> bakeTxtAnim(std::string path);
    void playTxtAnim(std::vector<sprite>* anim);
};