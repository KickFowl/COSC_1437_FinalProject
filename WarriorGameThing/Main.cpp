// WarriorGameThing.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include <algorithm>
#include <string>
#include <iostream>
#include <stdio.h>
#include <fstream>
#include <conio.h>
#include <filesystem>

#include "InputManager.h"
#include "EventHandle.h"
#include "defenitions.h"
#include "DisplayEngine.h"
#include "Game.h"

namespace fs = std::filesystem;

//void beforeMakingGameClassToHandleAllLogic()
//{
//	Armor basicArmor("Basic Armor", 10);
//	Weapon basicWeapon("Basic Weapon", 20, 1);
//	
//	Character mainCharacter("Main Character", 100, 10, basicWeapon, basicArmor);
//	mainCharacter.printStats();
//	
//	Character enemy1("Enemy1", 50, 2, 12, 12);
//	enemy1.printStats();
//	
//	mainCharacter.attack(enemy1);
//	enemy1.attack(mainCharacter);
//	
//	Character clonedCharacter = mainCharacter.clone(mainCharacter);
//	mainCharacter.printStats();
//	
//	Enemy realEnemy("Real Enemy Class", 100, 20, 5, 5);
//	Enemy otherEnemy(enemy1); 
//	
//	realEnemy.printStats();
//	realEnemy.attack(mainCharacter);
//	
//	realEnemy.shapeShift("Cat");
//	realEnemy.attack(mainCharacter);
//	
//	realEnemy.castSpell("Fireball", mainCharacter);
//	
//	realEnemy.cakeDestruct();
//	
//}

int main(int argc, char* argv[])
{
    bool isConhost = (argc > 1 && std::string(argv[1]) == "--conhost");

    // Always relaunch inside standalone conhost.exe on first run
    if (!isConhost)
    {
        wchar_t exePath[MAX_PATH];
        GetModuleFileNameW(NULL, exePath, MAX_PATH);

        std::wstring cmdLine = L"conhost.exe \"";
        cmdLine += exePath;
        cmdLine += L"\" --conhost";

        STARTUPINFOW si = { 0 };
        si.cb = sizeof(si);
        PROCESS_INFORMATION pi = { 0 };

        // DETACHED_PROCESS prevents it from inheriting the Windows Terminal window
        if (CreateProcessW(NULL, &cmdLine[0], NULL, NULL, FALSE, DETACHED_PROCESS, NULL, NULL, &si, &pi))
        {
            CloseHandle(pi.hProcess);
            CloseHandle(pi.hThread);
            return 0;
        }
    }

    EventHandle hndl;
    Game game;
    DisplayEngine graphics;

    sprite caveSheet = graphics.getColoredSpriteFromTxt("Cave_Tileset_Colored.txt");
    std::vector<sprite> caveTiles =
        graphics.getTilesFromColoredTileset("Cave_Tileset_Colored.txt", 19, 20, false);

    auto tileAt = [&](size_t col, size_t row) -> const sprite& {
        return caveTiles[row * 19 + col];
        };

    std::unordered_map<char, sprite> groundLegend = {
        { '1', tileAt(1,  7) }, // top-left corner
        { '2', tileAt(2,  7) }, // top edge
        { '3', tileAt(3,  7) }, // top-right corner
        { 'L', tileAt(0,  9) }, // left edge
        { 'R', tileAt(4,  9) }, // right edge
        { '7', tileAt(1, 11) }, // bottom-left corner
        { '_', tileAt(2, 11) }, // bottom edge
        { '9', tileAt(3, 11) }, // bottom-right corner
        { 'C', tileAt(2,  1) }, // cobblestone terrace
        { 'B', tileAt(2, 12) }, // bottom obsidian cliff
        { '.', tileAt(2,  9) }, // cave floor
        { ',', tileAt(3,  9) }, // cave floor variant
        { '~', tileAt(2,  2) }, // underground water
        { '^', tileAt(2,  3) }, // lava
        { '=', tileAt(12, 3) }, // horizontal bridge top (with top rail)
        { '-', tileAt(13, 3) }, // horizontal bridge bottom (with bottom rail)
        { '[', tileAt(9,  3) }, // vertical bridge left (with left rail)
        { ']', tileAt(11, 3) }, // vertical bridge right (with right rail)
        { '<', tileAt(6,  3) }, // stone stairs left
        { '>', tileAt(8,  3) },  // stone stairs right
        { 'w', tileAt(0, 4) }, // top waterfall
        { 'm', tileAt(8, 4) }, // mid waterfall
        { 'W', tileAt(1, 4) }, // bottom waterfall
        { 'l', tileAt(2, 4) }, // top lavafall
        { 'M', tileAt(9, 4) }, // mid lavafall
        { 'V', tileAt(3, 4) }, // bottom lavafall
        { 'Q', tileAt(4, 5) }, // outside corner: top-left
        { 'E', tileAt(5, 5) }, // outside corner: top-right
        { 'Z', tileAt(6, 5) }, // outside corner: bottom-left
        { 'X', tileAt(7, 5) }, // outside corner: bottom-right
    };

    std::unordered_map<char, sprite> objectLegend = {
        { 'G', graphics.extractSpriteRegion(caveSheet,   5, 180, 41, 23) }, // big green mushroom
        { 'C', graphics.extractSpriteRegion(caveSheet,  58, 180, 41, 23) }, // big cyan mushroom
        { 'P', graphics.extractSpriteRegion(caveSheet, 111, 180, 40, 23) }, // big purple mushroom
        { 'O', graphics.extractSpriteRegion(caveSheet, 163, 180, 41, 23) }, // big orange mushroom
        { 'g', graphics.extractSpriteRegion(caveSheet, 216, 193, 21, 12) }, // small green mushroom
        { 'c', graphics.extractSpriteRegion(caveSheet, 247, 193, 21, 12) }, // small cyan mushroom
        { 'p', graphics.extractSpriteRegion(caveSheet, 279, 193, 21, 12) }, // small purple mushroom
        { 'o', graphics.extractSpriteRegion(caveSheet, 311, 193, 21, 12) }, // small orange mushroom
        { 'T', graphics.extractSpriteRegion(caveSheet, 112, 157,  6, 10) }, // lit torch
        { 'J', graphics.extractSpriteRegion(caveSheet, 174, 161, 10,  6) }, // blue jar
        { 'm', graphics.extractSpriteRegion(caveSheet,  86, 161, 18,  6) }  // mossy log
    };

    std::vector<std::string> groundGrid, objectGrid;
    graphics.loadLayeredLevelFromTxt("Level_One.txt", groundGrid, objectGrid);

    graphics.clearBuffer();
    graphics.drawLevel(groundGrid, groundLegend, 21, 11);
    graphics.drawObjects(objectGrid, objectLegend, 21, 11);
    graphics.swapBuffers();


    _getch();
    return 0;
}