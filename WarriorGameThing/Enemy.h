#pragma once

#include <string>
#include <vector>

#include "Entity.h"
#include "Character.h"
#include "DisplayEngine.h"

class Enemy : public Entity
{
protected:
    int x = 0;
    int y = 0;
    bool defeated = false;

    Hitbox hitbox{ 4, 4, 12, 8 };

    std::vector<sprite> idleFrames;
    size_t currentFrame = 0;
    int animTick = 0;
    int framesPerStep = 10; // ~6 FPS lively idle animation at 60 FPS

public:
    Enemy() : Entity(50, 10, 20) {}
    Enemy(const std::string& enemyName, int maxHp, int maxMp, int maxSp);

    // --- Animation & Rendering ---
    bool loadIdleSheet(
        const DisplayEngine& graphics,
        const std::string& path,
        size_t frameCount = 4
    );
    void setIdleFrames(const std::vector<sprite>& sharedFrames);
    const sprite& getCurrentFrame() const;

    void update();
    void render(DisplayEngine& graphics) const;

    // --- Position, Sorting & Battle Trigger ---
    void setPosition(int newX, int newY) { x = newX; y = newY; }
    void setHitbox(const Hitbox& hb) { hitbox = hb; }

    int getX() const { return x; }
    int getY() const { return y; }
    int getSortY() const;

    bool isDefeated() const { return defeated; }
    void setDefeated(bool value) { defeated = value; }

    WorldRect getTriggerHitbox() const;
    bool overlaps(const WorldRect& other) const;
};

class Goblin : public Enemy
{
public:
    Goblin();
    explicit Goblin(const std::vector<sprite>& sharedIdleFrames);
};