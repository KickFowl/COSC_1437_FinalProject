#include "Character.h"
#include <algorithm>

namespace {
    constexpr size_t BORDER_THICKNESS = 2;

    bool isSolidWholeTile(char sym)
    {
        switch (sym) {
        case '#': // top cave wall ridge
        case 'B': // obsidian cliff wall
        case '~': // water
        case '^': // lava
        case 'w': // top waterfall
        case 'm': // mid waterfall
        case 'W': // bottom waterfall / cliff wall
        case 'l': // top lavafall
        case 'M': // mid lavafall
        case 'V': // bottom lavafall
            return true;
        default:
            return false;
        }
    }

    // Pure geometry check: 2-character solid borders on edges, corners, bridge railings, and stair walls
    bool isBlockedByTileBorder(char sym, size_t localX, size_t localY, size_t tileW, size_t tileH)
    {
        bool nearLeft = (localX < BORDER_THICKNESS);
        bool nearRight = (localX + BORDER_THICKNESS >= tileW);
        bool nearTop = (localY < BORDER_THICKNESS);
        bool nearBottom = (localY + BORDER_THICKNESS >= tileH);

        switch (sym) {
            // Straight edges
        case '2': return nearTop;
        case '_': return nearBottom;
        case 'L': return nearLeft;
        case 'R': return nearRight;

            // Outer corners (solid along both outer edges)
        case '1': case 'Q': return nearLeft || nearTop;
        case '3': case 'E': return nearRight || nearTop;
        case '7': case 'Z': return nearLeft || nearBottom;
        case '9': case 'X': return nearRight || nearBottom;

            // Inside corners (2x2 corner notch)
        case 'q': return nearLeft && nearTop;
        case 'e': return nearRight && nearTop;
        case 'z': return nearLeft && nearBottom;
        case 'c': return nearRight && nearBottom;

            // Bridge railings
        case '=': return nearTop;    // horizontal bridge top rail
        case '-': return nearBottom; // horizontal bridge bottom rail
        case '[': return nearLeft;   // vertical bridge left rail
        case ']': return nearRight;  // vertical bridge right rail

            // Stone staircase side walls
        case '<': return nearLeft;
        case '>': return nearRight;

        default:
            return false;
        }
    }

    bool rectsOverlap(const WorldRect& a, const WorldRect& b)
    {
        return !(a.right < b.left || a.left > b.right || a.bottom < b.top || a.top > b.bottom);
    }

    // Ground-footprint square collision box around an object's base so the player can walk
    // behind tall caps/flames (Y-sorted behind them) while colliding with the object's base.
    WorldRect getObjectHitbox(int objX, int objY, size_t objW, size_t objH)
    {
        int w = static_cast<int>(objW);
        int h = static_cast<int>(objH);

        int padX = w / 5;
        int baseTop = objY + (h / 2);

        int left = objX + padX;
        int right = objX + w - 1 - padX;
        int top = baseTop;
        int bottom = objY + h - 1;

        if (right < left) {
            left = objX;
            right = objX + w - 1;
        }
        return WorldRect{ left, top, right, bottom };
    }
} // namespace

Character::Character(const std::string& charName, int maxHp, int maxMp, int maxSp)
    : Entity(maxHp, maxMp, maxSp)
{
    setName(charName);
}

bool Character::loadSpriteSheet(
    const DisplayEngine& graphics,
    const std::string& path,
    size_t cols,
    size_t rows)
{
    std::vector<sprite> loaded = graphics.getTilesFromColoredTileset(path, cols, rows, false);
    if (loaded.size() < cols * rows) {
        return false;
    }

    frames = std::move(loaded);
    sheetCols = cols;
    sheetRows = rows;
    currentFrame = 0;
    animTick = 0;
    return true;
}

const sprite& Character::getCurrentFrame() const
{
    static const sprite emptySprite{};
    if (frames.empty()) {
        return emptySprite;
    }

    size_t row = static_cast<size_t>(facing);
    if (row >= sheetRows) row = 0;
    size_t col = currentFrame % sheetCols;
    return frames[row * sheetCols + col];
}

void Character::render(DisplayEngine& graphics) const
{
    const sprite& spr = getCurrentFrame();
    if (spr.empty()) return;

    graphics.drawToGameScreen(spr, static_cast<int>(x), static_cast<int>(y), true);
}

int Character::getSortY() const
{
    return static_cast<int>(y) + static_cast<int>(getCurrentFrame().height);
}

WorldRect Character::getWorldHitbox() const
{
    return getWorldHitboxAt(x, y);
}

WorldRect Character::getWorldHitboxAt(float testX, float testY) const
{
    int left = static_cast<int>(testX) + hitbox.offsetX;
    int top = static_cast<int>(testY) + hitbox.offsetY;
    return WorldRect{ left, top, left + hitbox.width - 1, top + hitbox.height - 1 };
}

bool Character::canMoveTo(
    float nextX,
    float nextY,
    const LevelData* level,
    const std::unordered_map<char, sprite>* objectLegend,
    size_t tileWidth,
    size_t tileHeight) const
{
    if (!level || level->ground.empty() || tileWidth == 0 || tileHeight == 0) {
        return true;
    }

    WorldRect box = getWorldHitboxAt(nextX, nextY);
    if (box.left < 0 || box.top < 0) {
        return false;
    }

    // 1. Ground tile & 2-character border collisions
    for (int gy = box.top; gy <= box.bottom; ++gy) {
        size_t tileRow = static_cast<size_t>(gy) / tileHeight;
        size_t localY = static_cast<size_t>(gy) % tileHeight;

        if (tileRow >= level->ground.size()) {
            return false;
        }
        const std::string& rowStr = level->ground[tileRow];

        for (int gx = box.left; gx <= box.right; ++gx) {
            size_t tileCol = static_cast<size_t>(gx) / tileWidth;
            size_t localX = static_cast<size_t>(gx) % tileWidth;

            if (tileCol >= rowStr.size()) {
                return false;
            }

            char sym = rowStr[tileCol];
            if (isSolidWholeTile(sym) || isBlockedByTileBorder(sym, localX, localY, tileWidth, tileHeight)) {
                return false;
            }
        }
    }

    // 2. Square base collisions around every object in [OBJECTS]
    if (objectLegend && !level->objects.empty()) {
        for (size_t row = 0; row < level->objects.size(); ++row) {
            const std::string& objRow = level->objects[row];
            for (size_t col = 0; col < objRow.size(); ++col) {
                char sym = objRow[col];
                if (sym == ' ') continue;

                auto it = objectLegend->find(sym);
                if (it == objectLegend->end() || it->second.empty()) continue;

                int objX = static_cast<int>(col * tileWidth);
                int objY = static_cast<int>(row * tileHeight);
                WorldRect objBox = getObjectHitbox(objX, objY, it->second.width, it->second.height);

                if (rectsOverlap(box, objBox)) {
                    return false;
                }
            }
        }
    }

    return true;
}

void Character::update(
    const InputManager& input,
    const DisplayEngine& graphics,
    const LevelData* level,
    const std::unordered_map<char, sprite>* objectLegend,
    size_t tileWidth,
    size_t tileHeight)
{
    float dx = 0.0f;
    float dy = 0.0f;

    if (input.isKeyDown('W') || input.isKeyDown(VK_UP)) {
        dy -= speedY;
        facing = Direction::UP;
    }
    if (input.isKeyDown('S') || input.isKeyDown(VK_DOWN)) {
        dy += speedY;
        facing = Direction::DOWN;
    }
    if (input.isKeyDown('A') || input.isKeyDown(VK_LEFT)) {
        dx -= speedX;
        facing = Direction::LEFT;
    }
    if (input.isKeyDown('D') || input.isKeyDown(VK_RIGHT)) {
        dx += speedX;
        facing = Direction::RIGHT;
    }

    moving = (dx != 0.0f || dy != 0.0f);

    if (moving) {
        const sprite& gs = graphics.getGameScreen();
        const sprite& spr = getCurrentFrame();
        float maxX = (gs.width > spr.width) ? static_cast<float>(gs.width - spr.width) : 0.0f;
        float maxY = (gs.height > spr.height) ? static_cast<float>(gs.height - spr.height) : 0.0f;

        float nextX = (std::max)(0.0f, (std::min)(x + dx, maxX));
        if (canMoveTo(nextX, y, level, objectLegend, tileWidth, tileHeight)) {
            x = nextX;
        }

        float nextY = (std::max)(0.0f, (std::min)(y + dy, maxY));
        if (canMoveTo(x, nextY, level, objectLegend, tileWidth, tileHeight)) {
            y = nextY;
        }

        ++animTick;
        if (animTick >= framesPerStep) {
            animTick = 0;
            currentFrame = (currentFrame + 1) % sheetCols;
        }
    }
    else {
        currentFrame = 0;
        animTick = 0;
    }
}