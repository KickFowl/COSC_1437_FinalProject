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
    sprite getSpriteFromTxt(std::string path);
    std::vector <sprite> bakeTxtAnim(std::string path);
    void playTxtAnim(std::vector<sprite>* anim);
};