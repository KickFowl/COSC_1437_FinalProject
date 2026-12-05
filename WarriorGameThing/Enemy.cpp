#include "Enemy.h"

Enemy::Enemy(const std::string& enemyName, int maxHp, int maxMp, int maxSp)
    : Entity(maxHp, maxMp, maxSp)
{
    setName(enemyName);
}

bool Enemy::loadIdleSheet(
    const DisplayEngine& graphics,
    const std::string& path,
    size_t frameCount)
{
    std::vector<sprite> loaded = graphics.getTilesFromColoredTileset(path, frameCount, 1, false);
    if (loaded.size() < frameCount) {
        return false;
    }

    idleFrames = std::move(loaded);
    currentFrame = 0;
    animTick = 0;
    return true;
}

void Enemy::setIdleFrames(const std::vector<sprite>& sharedFrames)
{
    idleFrames = sharedFrames;
    currentFrame = 0;
    animTick = 0;
}

const sprite& Enemy::getCurrentFrame() const
{
    static const sprite emptySprite{};
    if (idleFrames.empty()) {
        return emptySprite;
    }
    return idleFrames[currentFrame % idleFrames.size()];
}

void Enemy::update()
{
    if (defeated || idleFrames.size() <= 1) {
        return;
    }

    ++animTick;
    if (animTick >= framesPerStep) {
        animTick = 0;
        currentFrame = (currentFrame + 1) % idleFrames.size();
    }
}

void Enemy::render(DisplayEngine& graphics) const
{
    if (defeated) return;
    const sprite& spr = getCurrentFrame();
    if (spr.empty()) return;

    graphics.drawToGameScreen(spr, x, y, true);
}

int Enemy::getSortY() const
{
    return y + static_cast<int>(getCurrentFrame().height);
}

WorldRect Enemy::getTriggerHitbox() const
{
    int left = x + hitbox.offsetX;
    int top = y + hitbox.offsetY;
    return WorldRect{ left, top, left + hitbox.width - 1, top + hitbox.height - 1 };
}

bool Enemy::overlaps(const WorldRect& other) const
{
    if (defeated) return false;
    WorldRect a = getTriggerHitbox();
    return !(a.right < other.left || a.left > other.right ||
        a.bottom < other.top || a.top > other.bottom);
}

Goblin::Goblin()
    : Enemy("Goblin", 60, 10, 30)
{
    // Generous encounter hitbox centered on the 20x12 big-headed goblin
    setHitbox(Hitbox{ 4, 4, 12, 8 });
    framesPerStep = 10;
}

Goblin::Goblin(const std::vector<sprite>& sharedIdleFrames)
    : Goblin()
{
    setIdleFrames(sharedIdleFrames);
}