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

    std::vector<sprite> PeanutAnim = graphics.bakeTxtAnim("C://Users//Timothy//OneDrive//Pictures//PeanutButter_ASCII_Anim");

    while (true)
    {
        for (sprite i : PeanutAnim)
        {
            graphics.writeSpriteToBuffer(i);
            Sleep(120);
            graphics.swapBuffers();
        }
    }


    _getch();
    return 0;
}