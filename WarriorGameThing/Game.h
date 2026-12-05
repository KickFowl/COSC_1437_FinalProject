#pragma once

#include <windows.h>
#include <string>
#include <unordered_map>
#include <vector>

#include "defenitions.h"
#include "EventHandle.h"
#include "InputManager.h"
#include "Entity.h"
#include "Character.h"
#include "RNG.h"
#include "DisplayEngine.h"

enum class GameState {
    EXPLORE,
    COMBAT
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

    size_t tileWidth = 21;
    size_t tileHeight = 11;

    InputManager input;
    Character player;

    GameState state = GameState::EXPLORE;
    bool running = true;

    void buildDefaultLegends(const DisplayEngine& graphics);

public:
    Game() : player("Hero", 100, 50, 50) {}

    bool isRunning() const { return running; }
    GameState getState() const { return state; }
    void setState(GameState newState) { state = newState; }

    Character& getPlayer() { return player; }

    // --- Tileset, Player & Level Management ---
    bool loadTileset(const DisplayEngine& graphics, const std::string& tilesetPath);
    bool loadPlayerSprites(const DisplayEngine& graphics, const std::string& spriteSheetPath);
    bool addLevel(const DisplayEngine& graphics, const std::string& levelPath);
    bool setLevel(DisplayEngine& graphics, size_t index);
    const LevelData* getCurrentLevel() const;

    // --- Game Loop Stages ---
    void pollEvents(EventHandle& hndl);
    void update(DisplayEngine& graphics, EventHandle& hndl);
    void render(DisplayEngine& graphics);
    void run(DisplayEngine& graphics, EventHandle& hndl);

    // --- State Handlers ---
    void mapExplore(DisplayEngine& graphics);
    void combat();
};