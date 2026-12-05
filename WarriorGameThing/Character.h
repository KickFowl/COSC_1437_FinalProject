#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include "Entity.h"
#include "DisplayEngine.h"
#include "InputManager.h"

enum class Direction {
    DOWN = 0,
    UP = 1,
    LEFT = 2,
    RIGHT = 3
};

// Feet-aligned bounding box in game-screen cell coordinates
struct Hitbox {
    int offsetX = 8;
    int offsetY = 9;
    int width = 10;
    int height = 4;
};

struct WorldRect {
    int left = 0;
    int top = 0;
    int right = 0;
    int bottom = 0;
};

class Character : public Entity
{
protected:
    float x = 0.0f;
    float y = 0.0f;
    float speedX = 2.0f; // 2:1 ratio matches console character aspect ratio
    float speedY = 1.0f;

    Direction facing = Direction::DOWN;
    bool moving = false;

    Hitbox hitbox{};

    // Spritesheet animation (rows = Direction, cols = animation frames)
    std::vector<sprite> frames;
    size_t sheetCols = 4;
    size_t sheetRows = 4;
    size_t currentFrame = 0;
    int animTick = 0;
    int framesPerStep = 6; // ~10 animation frames/sec at 60 FPS

public:
    Character() : Entity(100, 50, 50) {}
    Character(const std::string& charName, int maxHp, int maxMp, int maxSp);

    // --- Spritesheet & Rendering ---
    bool loadSpriteSheet(
        const DisplayEngine& graphics,
        const std::string& path,
        size_t cols = 4,
        size_t rows = 4
    );
    const sprite& getCurrentFrame() const;
    void render(DisplayEngine& graphics) const;

    // --- Movement & Collision ---
    void setPosition(float newX, float newY) { x = newX; y = newY; }
    void setSpeed(float sx, float sy) { speedX = sx; speedY = sy; }
    void setHitbox(const Hitbox& hb) { hitbox = hb; }

    float getX() const { return x; }
    float getY() const { return y; }
    int getSortY() const; // Ground baseline (feet Y) used for Y-sorted depth rendering
    Direction getFacing() const { return facing; }
    bool isMoving() const { return moving; }

    WorldRect getWorldHitbox() const;
    WorldRect getWorldHitboxAt(float testX, float testY) const;

    virtual bool canMoveTo(
        float nextX,
        float nextY,
        const LevelData* level,
        const std::unordered_map<char, sprite>* objectLegend,
        size_t tileWidth,
        size_t tileHeight
    ) const;

    void update(
        const InputManager& input,
        const DisplayEngine& graphics,
        const LevelData* level = nullptr,
        const std::unordered_map<char, sprite>* objectLegend = nullptr,
        size_t tileWidth = 21,
        size_t tileHeight = 11
    );
};