#include <string>

#include "InputManager.h"
#include "EventHandle.h"
#include "defenitions.h"
#include "DisplayEngine.h"
#include "Game.h"

namespace {
    // Relaunch inside standalone conhost.exe so fullscreen + font resizing work reliably
    bool relaunchInConhostIfNeeded(int argc, char* argv[])
    {
        if (argc > 1 && std::string(argv[1]) == "--conhost") {
            return false;
        }

        wchar_t exePath[MAX_PATH];
        GetModuleFileNameW(NULL, exePath, MAX_PATH);

        std::wstring cmdLine = L"conhost.exe \"";
        cmdLine += exePath;
        cmdLine += L"\" --conhost";

        STARTUPINFOW si{};
        si.cb = sizeof(si);
        PROCESS_INFORMATION pi{};

        if (CreateProcessW(NULL, &cmdLine[0], NULL, NULL, FALSE, DETACHED_PROCESS, NULL, NULL, &si, &pi)) {
            CloseHandle(pi.hProcess);
            CloseHandle(pi.hThread);
            return true;
        }
        return false;
    }
} // namespace

int main(int argc, char* argv[])
{
    if (relaunchInConhostIfNeeded(argc, argv)) {
        return 0;
    }

    EventHandle hndl;
    DisplayEngine graphics;
    Game game;

    if (!game.loadTileset(graphics, "Cave_Tileset_Colored.txt")) {
        return 1;
    }
    if (!game.loadPlayerSprites(graphics, "Player_Spritesheet_Colored.txt")) {
        return 1;
    }
    if (!game.loadGoblinSprites(graphics, "Goblin_Spritesheet_Colored.txt")) {
        return 1;
    }
    if (!game.loadBattleSprites(graphics, "Hero_Battle_Colored.txt", "Goblin_Battle_Colored.txt")) {
        return 1;
    }
    if (!game.addLevel(graphics, "Level_One.txt")) {
        return 1;
    }
    game.setLevel(graphics, 0);

    // Spawn stationary big-headed Goblins on the map (tileCol, tileRow)
    game.spawnGoblin(9, 2);   // guarding the upper cobblestone terrace
    game.spawnGoblin(16, 4);  // guarding the eastern cavern

    // Move with WASD / Arrows; walk into a Goblin to enter JRPG Battle; ESC to quit
    game.run(graphics, hndl);
    return 0;
}