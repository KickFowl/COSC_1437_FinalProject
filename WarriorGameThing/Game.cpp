#include "Game.h"
#include <algorithm>
#include <cstdlib>
#include <ctime>

Game::Game()
    : player("Hero", 100, 50, 50)
{
    std::srand(static_cast<unsigned int>(std::time(nullptr)));
    initDefaultInventory();
}

void Game::initDefaultInventory()
{
    weapons = {
        { "Iron Greatsword", 14, 20,  0, Rarity::COMMON,   "Heavy reliable slash (0 SP)" },
        { "Flameblade",      22, 30, 12, Rarity::RARE,     "Searing fiery cleave (12 SP)" },
        { "Shroom Crusher",  12, 36,  8, Rarity::UNCOMMON, "Wild high-crit slam (8 SP)" }
    };

    consumables = {
        { "Health Potion",  40,  0,  0,  0, 3, Rarity::COMMON,   "Restores +40 HP" },
        { "Shroom Tonic",    0, 20, 25,  0, 2, Rarity::UNCOMMON, "Restores +25 SP & +20 MP" },
        { "Fire Bomb",       0,  0,  0, 28, 2, Rarity::RARE,     "Deals 28 fire DMG to enemy" }
    };
}

int Game::rollDamage(int minDmg, int maxDmg) const
{
    if (maxDmg <= minDmg) return minDmg;
    return minDmg + (std::rand() % (maxDmg - minDmg + 1));
}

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

bool Game::loadGoblinSprites(const DisplayEngine& graphics, const std::string& spriteSheetPath)
{
    goblinIdleFrames = graphics.getTilesFromColoredTileset(spriteSheetPath, 4, 1, false);
    return goblinIdleFrames.size() >= 4;
}

bool Game::loadBattleSprites(
    const DisplayEngine& graphics,
    const std::string& heroBattlePath,
    const std::string& goblinBattlePath)
{
    heroBattleSprite = graphics.getColoredSpriteFromTxt(heroBattlePath);
    goblinBattleSprite = graphics.getColoredSpriteFromTxt(goblinBattlePath);
    return !heroBattleSprite.empty() && !goblinBattleSprite.empty();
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

void Game::spawnGoblin(size_t tileCol, size_t tileRow)
{
    Goblin g(goblinIdleFrames);
    g.setPosition(static_cast<int>(tileCol * tileWidth), static_cast<int>(tileRow * tileHeight));
    enemies.push_back(std::move(g));
}

void Game::startBattle(Goblin* enemy)
{
    activeBattleEnemy = enemy;
    if (activeBattleEnemy) {
        activeBattleEnemy->refillResources();
    }
    state = GameState::COMBAT;
    battlePhase = BattlePhase::MAIN_MENU;
    menuCursor = 0;
    subMenuCursor = 0;
    playerDefending = false;
    battleTimer = 0;
    heroLungeOffset = 0;
    enemyLungeOffset = 0;
    battleLog = "A wild " + (enemy ? enemy->getName() : std::string("Goblin")) + " blocks your path!";

    // Prevent held movement keys from immediately triggering menu actions on frame 1
    prevUp = prevDown = prevConfirm = prevBack = true;
}

void Game::endBattle(bool enemyDefeated)
{
    if (enemyDefeated && activeBattleEnemy != nullptr) {
        activeBattleEnemy->setDefeated(true);
    }
    if (!player.isALive()) {
        player.refillResources();
    }
    activeBattleEnemy = nullptr;
    state = GameState::EXPLORE;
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

void Game::executeWeaponAttack(size_t weaponIdx)
{
    if (weaponIdx >= weapons.size() || activeBattleEnemy == nullptr) return;

    const BattleWeapon& w = weapons[weaponIdx];
    if (!player.spendSP(w.spCost)) {
        battleLog = "Not enough SP for " + w.name + "! (Needs " + std::to_string(w.spCost) + " SP)";
        return;
    }

    equippedWeaponIndex = weaponIdx;
    int dmg = rollDamage(w.minDamage, w.maxDamage);
    activeBattleEnemy->takeDamage(dmg);
    heroLungeOffset = 10;
    playerDefending = false;

    battleLog = player.getName() + " attacks with " + w.name + " for " + std::to_string(dmg) + " DMG!";

    if (!activeBattleEnemy->isALive()) {
        battlePhase = BattlePhase::VICTORY;
        battleLog = "VICTORY! " + activeBattleEnemy->getName() + " was defeated! Press ENTER to continue.";
    }
    else {
        battlePhase = BattlePhase::ENEMY_TURN;
        battleTimer = 35;
    }
}

void Game::executeConsumable(size_t itemIdx)
{
    if (itemIdx >= consumables.size() || activeBattleEnemy == nullptr) return;

    ConsumableItem& item = consumables[itemIdx];
    if (item.quantity <= 0) {
        battleLog = "No " + item.name + " left!";
        return;
    }

    --item.quantity;
    playerDefending = false;

    if (item.enemyDamage > 0) {
        activeBattleEnemy->takeDamage(item.enemyDamage);
        heroLungeOffset = 8;
        battleLog = player.getName() + " throws " + item.name + " for " + std::to_string(item.enemyDamage) + " DMG!";
        if (!activeBattleEnemy->isALive()) {
            battlePhase = BattlePhase::VICTORY;
            battleLog = "VICTORY! " + activeBattleEnemy->getName() + " was blown away! Press ENTER to continue.";
            return;
        }
    }
    else {
        player.heal(item.healHP);
        player.restoreMP(item.restoreMP);
        player.restoreSP(item.restoreSP);
        battleLog = player.getName() + " used " + item.name + "! (" + item.description + ")";
    }

    battlePhase = BattlePhase::ENEMY_TURN;
    battleTimer = 35;
}

void Game::executeEnemyTurn()
{
    if (activeBattleEnemy == nullptr) {
        battlePhase = BattlePhase::MAIN_MENU;
        return;
    }

    int dmg = rollDamage(8, 15);
    if (playerDefending) {
        dmg = (std::max)(1, dmg / 2);
    }

    player.takeDamage(dmg);
    enemyLungeOffset = -10;
    heroLungeOffset = 0;

    battleLog = activeBattleEnemy->getName() + " slashes with its cleaver for " + std::to_string(dmg) + " DMG"
        + (playerDefending ? " (Blocked!)" : "!");
    playerDefending = false;

    if (!player.isALive()) {
        battlePhase = BattlePhase::DEFEAT;
        battleLog = "DEFEAT! You collapsed in the cavern... Press ENTER to revive.";
    }
    else {
        battlePhase = BattlePhase::MAIN_MENU;
    }
}

void Game::combat()
{
    if (activeBattleEnemy != nullptr) {
        activeBattleEnemy->update();
    }

    // Smoothly decay attack lunge offsets back to 0
    if (heroLungeOffset > 0) --heroLungeOffset;
    if (enemyLungeOffset < 0) ++enemyLungeOffset;

    bool upNow = input.isKeyDown('W') || input.isKeyDown(VK_UP);
    bool downNow = input.isKeyDown('S') || input.isKeyDown(VK_DOWN);
    bool confirmNow = input.isKeyDown(VK_RETURN) || input.isKeyDown(VK_SPACE);
    bool backNow = input.isKeyDown(VK_BACK) || input.isKeyDown('A') || input.isKeyDown(VK_LEFT);

    bool upPressed = upNow && !prevUp;
    bool downPressed = downNow && !prevDown;
    bool confirmPressed = confirmNow && !prevConfirm;
    bool backPressed = backNow && !prevBack;

    prevUp = upNow;
    prevDown = downNow;
    prevConfirm = confirmNow;
    prevBack = backNow;

    switch (battlePhase) {
    case BattlePhase::MAIN_MENU:
        if (upPressed)   menuCursor = (menuCursor + 3) % 4;
        if (downPressed) menuCursor = (menuCursor + 1) % 4;
        if (confirmPressed) {
            if (menuCursor == 0) { // FIGHT -> Weapon submenu
                battlePhase = BattlePhase::WEAPON_MENU;
                subMenuCursor = static_cast<int>(equippedWeaponIndex);
            }
            else if (menuCursor == 1) { // ITEMS -> Consumables submenu
                battlePhase = BattlePhase::ITEM_MENU;
                subMenuCursor = 0;
            }
            else if (menuCursor == 2) { // DEFEND
                playerDefending = true;
                player.restoreSP(10);
                battleLog = player.getName() + " raises guard! (Half DMG next hit, +10 SP)";
                battlePhase = BattlePhase::ENEMY_TURN;
                battleTimer = 35;
            }
            else if (menuCursor == 3) { // RUN
                // Nudge player slightly away from goblin so they don't immediately re-trigger battle
                player.setPosition(player.getX(), player.getY() + 18.0f);
                endBattle(false);
            }
        }
        break;

    case BattlePhase::WEAPON_MENU:
        if (backPressed) {
            battlePhase = BattlePhase::MAIN_MENU;
            break;
        }
        if (!weapons.empty()) {
            int count = static_cast<int>(weapons.size());
            if (upPressed)   subMenuCursor = (subMenuCursor + count - 1) % count;
            if (downPressed) subMenuCursor = (subMenuCursor + 1) % count;
            if (confirmPressed) {
                executeWeaponAttack(static_cast<size_t>(subMenuCursor));
            }
        }
        break;

    case BattlePhase::ITEM_MENU:
        if (backPressed) {
            battlePhase = BattlePhase::MAIN_MENU;
            break;
        }
        if (!consumables.empty()) {
            int count = static_cast<int>(consumables.size());
            if (upPressed)   subMenuCursor = (subMenuCursor + count - 1) % count;
            if (downPressed) subMenuCursor = (subMenuCursor + 1) % count;
            if (confirmPressed) {
                executeConsumable(static_cast<size_t>(subMenuCursor));
            }
        }
        break;

    case BattlePhase::ENEMY_TURN:
        if (battleTimer > 0) {
            --battleTimer;
        }
        else {
            executeEnemyTurn();
        }
        break;

    case BattlePhase::VICTORY:
        if (confirmPressed) {
            endBattle(true);
        }
        break;

    case BattlePhase::DEFEAT:
        if (confirmPressed) {
            endBattle(false);
        }
        break;
    }
}

void Game::renderExploreScene(DisplayEngine& graphics)
{
    const LevelData* level = getCurrentLevel();
    if (!level) return;

    graphics.clearGameScreen();
    graphics.drawTileGridToGameScreen(level->ground, groundLegend, tileWidth, tileHeight, false);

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
            drawQueue.push_back(DrawItem{ &it->second, ox, oy, oy + static_cast<int>(it->second.height) });
        }
    }

    for (const Goblin& g : enemies) {
        if (g.isDefeated()) continue;
        const sprite& gSpr = g.getCurrentFrame();
        if (!gSpr.empty()) {
            drawQueue.push_back(DrawItem{ &gSpr, g.getX(), g.getY(), g.getSortY() });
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
}

void Game::renderBattleScene(DisplayEngine& graphics)
{
    const sprite& gs = graphics.getGameScreen();
    int W = static_cast<int>(gs.width);
    int H = static_cast<int>(gs.height);

    graphics.clearGameScreen(0x00);

    // Outer JRPG battle frame
    graphics.drawBoxToGameScreen(0, 0, W, H, 0x05, 0x00);

    // Top Battle Log Banner
    int logW = (std::min)(W - 8, 120);
    int logX = (W - logW) / 2;
    graphics.drawBoxToGameScreen(logX, 2, logW, 5, 0x0E, 0x00);
    graphics.drawTextToGameScreen(battleLog, logX + 3, 4, 0x0F);

    // Arena Combatants (higher-res sprites, with fallback to overworld sprites if not loaded)
    const sprite& heroSpr = heroBattleSprite.empty() ? player.getCurrentFrame() : heroBattleSprite;
    const sprite& foeSpr = goblinBattleSprite.empty()
        ? (activeBattleEnemy ? activeBattleEnemy->getCurrentFrame() : heroSpr)
        : goblinBattleSprite;

    int arenaMidY = (H - 36) / 2;
    int heroX = W / 5 - static_cast<int>(heroSpr.width) / 2 + heroLungeOffset;
    int heroY = arenaMidY - static_cast<int>(heroSpr.height) / 2 + 4;
    int foeX = (W * 4) / 5 - static_cast<int>(foeSpr.width) / 2 + enemyLungeOffset;
    int foeY = arenaMidY - static_cast<int>(foeSpr.height) / 2 + 4;

    if (!heroSpr.empty()) {
        graphics.drawToGameScreen(heroSpr, heroX, heroY, true);
    }
    if (activeBattleEnemy != nullptr && !foeSpr.empty()) {
        // Enemy HP plate above the Goblin
        int plateW = 36;
        int plateX = foeX + (static_cast<int>(foeSpr.width) - plateW) / 2;
        int plateY = (std::max)(8, foeY - 6);
        graphics.drawBoxToGameScreen(plateX, plateY, plateW, 5, 0x0C, 0x00);
        graphics.drawTextToGameScreen(
            activeBattleEnemy->getName() + "  HP " + std::to_string(activeBattleEnemy->getHP()) + "/" + std::to_string(activeBattleEnemy->getMaxHP()),
            plateX + 2, plateY + 1, 0x0F
        );
        graphics.drawBarToGameScreen(
            plateX + 2, plateY + 3, plateW - 4,
            activeBattleEnemy->getHP(), activeBattleEnemy->getMaxHP(),
            0x0C, 0x08
        );

        graphics.drawToGameScreen(foeSpr, foeX, foeY, true);
    }

    // Bottom 3-Panel JRPG Command Menu
    int menuH = 26;
    int menuY = H - menuH - 2;
    int leftW = 34;
    int rightW = 54;
    int midW = (std::max)(40, W - leftW - rightW - 8);

    int leftX = 2;
    int midX = leftX + leftW + 2;
    int rightX = midX + midW + 2;

    // 1. Left Panel: Main Commands
    WORD mainBorder = (battlePhase == BattlePhase::MAIN_MENU) ? 0x0E : 0x08;
    graphics.drawBoxToGameScreen(leftX, menuY, leftW, menuH, mainBorder, 0x00);
    graphics.drawTextToGameScreen("[ COMMANDS ]", leftX + 3, menuY + 1, 0x0E);

    const char* mainOptions[4] = { "FIGHT  (Weapons)", "ITEMS  (Bag)", "DEFEND (+10 SP)", "RUN    (Flee)" };
    for (int i = 0; i < 4; ++i) {
        bool selected = (menuCursor == i);
        WORD attr = selected ? 0x0E : 0x07;
        std::string prefix = selected ? "> " : "  ";
        graphics.drawTextToGameScreen(prefix + mainOptions[i], leftX + 3, menuY + 4 + i * 3, attr);
    }
    graphics.drawTextToGameScreen("W/S:Move  ENTER:OK", leftX + 3, menuY + menuH - 3, 0x08);

    // 2. Center Panel: Weapons / Consumables Submenu or Prompt
    WORD subBorder = (battlePhase == BattlePhase::WEAPON_MENU || battlePhase == BattlePhase::ITEM_MENU) ? 0x0B : 0x08;
    graphics.drawBoxToGameScreen(midX, menuY, midW, menuH, subBorder, 0x00);

    if (battlePhase == BattlePhase::WEAPON_MENU) {
        graphics.drawTextToGameScreen("[ SELECT WEAPON ]  (A/Backspace: Back)", midX + 3, menuY + 1, 0x0B);
        for (size_t i = 0; i < weapons.size(); ++i) {
            bool sel = (static_cast<int>(i) == subMenuCursor);
            const BattleWeapon& w = weapons[i];
            bool affordable = (player.getSP() >= w.spCost);
            WORD attr = sel ? (affordable ? 0x0E : 0x0C) : (affordable ? 0x07 : 0x08);
            std::string line = (sel ? "> " : "  ") + w.name
                + "  [" + std::to_string(w.minDamage) + "-" + std::to_string(w.maxDamage) + " DMG]"
                + "  (" + std::to_string(w.spCost) + " SP)";
            graphics.drawTextToGameScreen(line, midX + 3, menuY + 4 + static_cast<int>(i) * 3, attr);
        }
        if (subMenuCursor >= 0 && subMenuCursor < static_cast<int>(weapons.size())) {
            graphics.drawTextToGameScreen(weapons[subMenuCursor].description, midX + 3, menuY + menuH - 3, 0x0F);
        }
    }
    else if (battlePhase == BattlePhase::ITEM_MENU) {
        graphics.drawTextToGameScreen("[ SELECT CONSUMABLE ]  (A/Backspace: Back)", midX + 3, menuY + 1, 0x0A);
        for (size_t i = 0; i < consumables.size(); ++i) {
            bool sel = (static_cast<int>(i) == subMenuCursor);
            const ConsumableItem& it = consumables[i];
            bool hasQty = (it.quantity > 0);
            WORD attr = sel ? (hasQty ? 0x0E : 0x0C) : (hasQty ? 0x07 : 0x08);
            std::string line = (sel ? "> " : "  ") + it.name + "  x" + std::to_string(it.quantity);
            graphics.drawTextToGameScreen(line, midX + 3, menuY + 4 + static_cast<int>(i) * 3, attr);
        }
        if (subMenuCursor >= 0 && subMenuCursor < static_cast<int>(consumables.size())) {
            graphics.drawTextToGameScreen(consumables[subMenuCursor].description, midX + 3, menuY + menuH - 3, 0x0F);
        }
    }
    else if (battlePhase == BattlePhase::VICTORY || battlePhase == BattlePhase::DEFEAT) {
        WORD bannerAttr = (battlePhase == BattlePhase::VICTORY) ? 0x0A : 0x0C;
        graphics.drawTextToGameScreen(
            battlePhase == BattlePhase::VICTORY ? "*** VICTORY! ***" : "*** DEFEATED ***",
            midX + 4, menuY + 6, bannerAttr
        );
        graphics.drawTextToGameScreen("Press ENTER or SPACE to return to the cavern.", midX + 4, menuY + 10, 0x0F);
    }
    else {
        graphics.drawTextToGameScreen("[ BATTLE INFO ]", midX + 3, menuY + 1, 0x07);
        graphics.drawTextToGameScreen("Choose FIGHT to pick a weapon, ITEMS to use", midX + 3, menuY + 5, 0x07);
        graphics.drawTextToGameScreen("potions/bombs, DEFEND to halve damage & gain", midX + 3, menuY + 7, 0x07);
        graphics.drawTextToGameScreen("+10 SP, or RUN to escape back to the map.", midX + 3, menuY + 9, 0x07);
    }

    // 3. Right Panel: Hero Status (HP, MP, SP Bars + Equipped Weapon)
    graphics.drawBoxToGameScreen(rightX, menuY, rightW, menuH, 0x09, 0x00);
    graphics.drawTextToGameScreen("[ " + player.getName() + " ]", rightX + 3, menuY + 1, 0x0B);

    int barW = rightW - 22;
    graphics.drawTextToGameScreen(
        "HP " + std::to_string(player.getHP()) + "/" + std::to_string(player.getMaxHP()),
        rightX + 3, menuY + 5, 0x0A
    );
    graphics.drawBarToGameScreen(rightX + 18, menuY + 5, barW, player.getHP(), player.getMaxHP(), 0x0A, 0x08);

    graphics.drawTextToGameScreen(
        "MP " + std::to_string(player.getMP()) + "/" + std::to_string(player.getMaxMP()),
        rightX + 3, menuY + 9, 0x0B
    );
    graphics.drawBarToGameScreen(rightX + 18, menuY + 9, barW, player.getMP(), player.getMaxMP(), 0x0B, 0x08);

    graphics.drawTextToGameScreen(
        "SP " + std::to_string(player.getSP()) + "/" + std::to_string(player.getMaxSP()),
        rightX + 3, menuY + 13, 0x0E
    );
    graphics.drawBarToGameScreen(rightX + 18, menuY + 13, barW, player.getSP(), player.getMaxSP(), 0x0E, 0x08);

    if (!weapons.empty()) {
        graphics.drawTextToGameScreen(
            "WPN: " + weapons[equippedWeaponIndex].name,
            rightX + 3, menuY + 18, 0x0F
        );
    }
}

void Game::render(DisplayEngine& graphics)
{
    switch (state) {
    case GameState::EXPLORE:
        renderExploreScene(graphics);
        break;
    case GameState::COMBAT:
        renderBattleScene(graphics);
        break;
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

    WorldRect playerBox = player.getWorldHitbox();
    for (Goblin& g : enemies) {
        g.update();
        if (g.overlaps(playerBox)) {
            startBattle(&g);
            break;
        }
    }
}