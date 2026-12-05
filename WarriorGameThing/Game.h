#pragma once

#include <windows.h>
#include <string>
#include <unordered_map>
#include <vector>

#include "defenitions.h"
#include "EventHandle.h"
#include "InputManager.h"
#include "Entity.h"
#include "Item.h"
#include "Character.h"
#include "Enemy.h"
#include "RNG.h"
#include "DisplayEngine.h"

enum class GameState {
    EXPLORE,
    COMBAT
};

enum class BattlePhase {
    MAIN_MENU,
    WEAPON_MENU,
    ITEM_MENU,
    ENEMY_TURN,
    VICTORY,
    DEFEAT
};

class Game
{
private:
    std::vector<LevelData> levels;
    size_t currentLevelIndex = 0;

    sprite caveSheet;
    std::vector<sprite> caveTiles;
    std::unordered_map<char, sprite> groundLegend;
    std::unordered_map<char, sprite> objectLegend;

    std::vector<sprite> goblinIdleFrames;
    std::vector<Goblin> enemies;
    Goblin* activeBattleEnemy = nullptr;

    // Higher-res battle sprites
    sprite heroBattleSprite;
    sprite goblinBattleSprite;

    // Player battle inventory (weapons & consumables)
    std::vector<BattleWeapon> weapons;
    std::vector<ConsumableItem> consumables;
    size_t equippedWeaponIndex = 0;

    // JRPG Battle state
    BattlePhase battlePhase = BattlePhase::MAIN_MENU;
    int menuCursor = 0;
    int subMenuCursor = 0;
    bool playerDefending = false;
    int battleTimer = 0;
    int heroLungeOffset = 0;
    int enemyLungeOffset = 0;
    std::string battleLog;

    // Edge-triggered key tracking for snappy menu navigation
    bool prevUp = false;
    bool prevDown = false;
    bool prevConfirm = false;
    bool prevBack = false;

    size_t tileWidth = 21;
    size_t tileHeight = 11;

    InputManager input;
    Character player;

    GameState state = GameState::EXPLORE;
    bool running = true;

    void buildDefaultLegends(const DisplayEngine& graphics);
    void initDefaultInventory();
    void renderExploreScene(DisplayEngine& graphics);
    void renderBattleScene(DisplayEngine& graphics);
    void executeWeaponAttack(size_t weaponIdx);
    void executeConsumable(size_t itemIdx);
    void executeEnemyTurn();
    int rollDamage(int minDmg, int maxDmg) const;

public:
    Game();

    bool isRunning() const { return running; }
    GameState getState() const { return state; }
    void setState(GameState newState) { state = newState; }

    Character& getPlayer() { return player; }
    Goblin* getActiveBattleEnemy() { return activeBattleEnemy; }
    BattlePhase getBattlePhase() const { return battlePhase; }

    // --- Tileset, Entities & Level Management ---
    bool loadTileset(const DisplayEngine& graphics, const std::string& tilesetPath);
    bool loadPlayerSprites(const DisplayEngine& graphics, const std::string& spriteSheetPath);
    bool loadGoblinSprites(const DisplayEngine& graphics, const std::string& spriteSheetPath);
    bool loadBattleSprites(
        const DisplayEngine& graphics,
        const std::string& heroBattlePath,
        const std::string& goblinBattlePath
    );
    bool addLevel(const DisplayEngine& graphics, const std::string& levelPath);
    bool setLevel(DisplayEngine& graphics, size_t index);
    const LevelData* getCurrentLevel() const;

    void spawnGoblin(size_t tileCol, size_t tileRow);
    void clearEnemies() { enemies.clear(); activeBattleEnemy = nullptr; }

    // --- Scene Transitions ---
    void startBattle(Goblin* enemy);
    void endBattle(bool enemyDefeated = false);

    // --- Game Loop Stages ---
    void pollEvents(EventHandle& hndl);
    void update(DisplayEngine& graphics, EventHandle& hndl);
    void render(DisplayEngine& graphics);
    void run(DisplayEngine& graphics, EventHandle& hndl);

    // --- State Handlers ---
    void mapExplore(DisplayEngine& graphics);
    void combat();
};