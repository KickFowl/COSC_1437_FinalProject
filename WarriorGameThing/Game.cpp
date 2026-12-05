#include "Game.h"
#include <algorithm>

void Game::buildDefaultLegends(const DisplayEngine& graphics)
{
    auto tileAt = [&](size_t col, size_t row) -> const sprite& {
        return caveTiles[row * 19 + col];
        };

    groundLegend = {
        { '1', tileAt(1,  7) },{ '2', tileAt(2,  7) },{ '3', tileAt(3,  7) },
        { 'L', tileAt(0,  9) },{ 'R', tileAt(4,  9) },
        { '7', tileAt(1, 11) },{ '_', tileAt(2, 11) },{ '9', tileAt(3, 11) },
        { 'C', tileAt(2,  1) },{ 'B', tileAt(2, 12) },
        { '.', tileAt(2,  9) },{ ',', tileAt(3,  9) },
        { '~', tileAt(2,  2) },{ '^', tileAt(2,  3) },
        { '=', tileAt(12, 3) },{ '-', tileAt(13, 3) },
        { '[', tileAt(9,  3) },{ ']', tileAt(11, 3) },
        { '<', tileAt(6,  3) },{ '>', tileAt(8,  3) },
        { 'w', tileAt(0,  4) },{ 'm', tileAt(8,  4) },{ 'W', tileAt(1,  4) },
        { 'l', tileAt(2,  4) },{ 'M', tileAt(9,  4) },{ 'V', tileAt(3,  4) },
        { 'Q', tileAt(4,  5) },{ 'E', tileAt(5,  5) },
        { 'Z', tileAt(6,  5) },{ 'X', tileAt(7,  5) }
    };

    objectLegend = {
        { 'G', graphics.extractSpriteRegion(caveSheet,   5, 180, 41, 23) },
        { 'C', graphics.extractSpriteRegion(caveSheet,  58, 180, 41, 23) },
        { 'P', graphics.extractSpriteRegion(caveSheet, 111, 180, 40, 23) },
        { 'O', graphics.extractSpriteRegion(caveSheet, 163, 180, 41, 23) },
        { 'g', graphics.extractSpriteRegion(caveSheet, 216, 193, 21, 12) },
        { 'c', graphics.extractSpriteRegion(caveSheet, 247, 193, 21, 12) },
        { 'p', graphics.extractSpriteRegion(caveSheet, 279, 193, 21, 12) },
        { 'o', graphics.extractSpriteRegion(caveSheet, 311, 193, 21, 12) },
        { 'T', graphics.extractSpriteRegion(caveSheet, 112, 157,  6, 10) },
        { 'J', graphics.extractSpriteRegion(caveSheet, 174, 161, 10,  6) },
        { 'm', graphics.extractSpriteRegion(caveSheet,  86, 161, 18,  6) }
    };
}

bool Game::loadTileset(const DisplayEngine& graphics, const std::string& tilesetPath)
{
    caveSheet = graphics.getColoredSpriteFromTxt(tilesetPath);
    caveTiles = graphics.getTilesFromColoredTileset(tilesetPath, 19, 20, false);

    if (caveSheet.empty() || caveTiles.size() < 19 * 20) {
        return false;
    }

    buildDefaultLegends(graphics);
    return true;
}

bool Game::loadPlayerSprites(const DisplayEngine& graphics, const std::string& spriteSheetPath)
{
    return player.loadSpriteSheet(graphics, spriteSheetPath, 4, 4);
}

bool Game::addLevel(const DisplayEngine& graphics, const std::string& levelPath)
{
    LevelData level = graphics.loadLevelFromTxt(levelPath);
    if (level.empty()) {
        return false;
    }

    levels.push_back(std::move(level));
    return true;
}

bool Game::setLevel(DisplayEngine& graphics, size_t index)
{
    if (index >= levels.size()) {
        return false;
    }

    currentLevelIndex = index;
    const LevelData& level = levels[currentLevelIndex];

    size_t maxCols = 0;
    for (const std::string& row : level.ground) {
        maxCols = (std::max)(maxCols, row.size());
    }
    size_t rows = level.ground.size();

    size_t screenW = maxCols * tileWidth;
    size_t screenH = rows * tileHeight;

    graphics.createGameScreen(screenW, screenH);
    graphics.setGameScreenAlignment(Alignment::CENTER);

    // Spawn player on the first walkable spot near the center of the level
    const sprite& spr = player.getCurrentFrame();
    float centerX = static_cast<float>(screenW > spr.width ? (screenW - spr.width) / 2 : 0);
    float centerY = static_cast<float>(screenH > spr.height ? (screenH - spr.height) / 2 : 0);

    bool placed = false;
    for (int radius = 0; radius < 120 && !placed; radius += 4) {
        const float offsets[][2] = {
            { 0.0f, static_cast<float>(-radius) },
            { 0.0f, static_cast<float>(radius) },
            { static_cast<float>(-radius), 0.0f },
            { static_cast<float>(radius), 0.0f }
        };
        for (const auto& off : offsets) {
            float tx = centerX + off[0];
            float ty = centerY + off[1];
            if (player.canMoveTo(tx, ty, &level, &objectLegend, tileWidth, tileHeight)) {
                player.setPosition(tx, ty);
                placed = true;
                break;
            }
        }
    }
    if (!placed) {
        player.setPosition(centerX, centerY);
    }

    return true;
}

const LevelData* Game::getCurrentLevel() const
{
    if (levels.empty() || currentLevelIndex >= levels.size()) {
        return nullptr;
    }
    return &levels[currentLevelIndex];
}

void Game::pollEvents(EventHandle& hndl)
{
    input.poll(hndl);

    if (!hndl.getAllEventofType(Events::ESCAPE).empty() || input.isKeyDown(VK_ESCAPE)) {
        running = false;
    }
}

void Game::update(DisplayEngine& graphics, EventHandle& hndl)
{
    switch (state) {
    case GameState::EXPLORE:
        mapExplore(graphics);
        break;
    case GameState::COMBAT:
        combat();
        break;
    }

    hndl.ageEvents();
}

void Game::render(DisplayEngine& graphics)
{
    const LevelData* level = getCurrentLevel();
    if (!level) return;

    graphics.clearGameScreen();

    // 1. Draw the ground layer first
    graphics.drawTileGridToGameScreen(level->ground, groundLegend, tileWidth, tileHeight, false);

    // 2. Collect all objects + the player and Y-sort by their ground baseline (bottom Y)
    //    so the player renders behind objects when above them and in front when below them.
    struct DrawItem {
        const sprite* spr = nullptr;
        int x = 0;
        int y = 0;
        int sortY = 0;
    };

    std::vector<DrawItem> drawQueue;
    for (size_t row = 0; row < level->objects.size(); ++row) {
        const std::string& objRow = level->objects[row];
        for (size_t col = 0; col < objRow.size(); ++col) {
            char sym = objRow[col];
            if (sym == ' ') continue;

            auto it = objectLegend.find(sym);
            if (it == objectLegend.end() || it->second.empty()) continue;

            int ox = static_cast<int>(col * tileWidth);
            int oy = static_cast<int>(row * tileHeight);
            int baseY = oy + static_cast<int>(it->second.height);
            drawQueue.push_back(DrawItem{ &it->second, ox, oy, baseY });
        }
    }

    const sprite& playerSpr = player.getCurrentFrame();
    if (!playerSpr.empty()) {
        drawQueue.push_back(DrawItem{
            &playerSpr,
            static_cast<int>(player.getX()),
            static_cast<int>(player.getY()),
            player.getSortY()
            });
    }

    std::stable_sort(drawQueue.begin(), drawQueue.end(),
        [](const DrawItem& a, const DrawItem& b) { return a.sortY < b.sortY; });

    for (const DrawItem& item : drawQueue) {
        graphics.drawToGameScreen(*item.spr, item.x, item.y, true);
    }

    graphics.clearMainScreen();
    graphics.presentGameScreen();
    graphics.swapBuffers();
}

void Game::run(DisplayEngine& graphics, EventHandle& hndl)
{
    running = true;
    while (running) {
        pollEvents(hndl);
        update(graphics, hndl);
        render(graphics);
        Sleep(16); // ~60 FPS
    }
}

void Game::mapExplore(DisplayEngine& graphics)
{
    player.update(input, graphics, getCurrentLevel(), &objectLegend, tileWidth, tileHeight);
}

void Game::combat()
{
    // TODO: Turn-based combat state logic
}