#pragma once

#include <string>

#include "defenitions.h"
#include "EventHandle.h"

// Lightweight value-type weapon & consumable structs for JRPG battle menus & inventories
struct BattleWeapon {
	std::string name;
	int minDamage = 10;
	int maxDamage = 15;
	int spCost = 0;
	Rarity rarity = Rarity::COMMON;
	std::string description;
};

struct ConsumableItem {
	std::string name;
	int healHP = 0;
	int restoreMP = 0;
	int restoreSP = 0;
	int enemyDamage = 0;
	int quantity = 1;
	Rarity rarity = Rarity::COMMON;
	std::string description;
};

class Item
{
	std::string name = "";

	Rarity rarity = Rarity::JUNK;

	int atk = 0, def = 0, dmg = 0;

	unsigned int price = 0;

	EventHandle& eventHandler;

protected:

	//setters
	void setATK(int attack) { atk = attack; }
	void setDEF(int defense) { def = defense; }
	void setDMG(int damage) { dmg = damage; }

	void setPrice(int newPrice) { price = newPrice; }
	void setRarity(Rarity newRarity) { rarity = newRarity; }

public:

	Item(EventHandle& eventHandler) : eventHandler(eventHandler) {}

	//getters
	std::string getName() const { return name; }
	int getATK() const { return atk; }
	int getDEF() const { return def; }
	int getDMG() const { return dmg; }

	unsigned int getPrice() const { return price; }

	Rarity getRarity() const { return rarity; }

	virtual void sellItem() = 0;

	virtual ~Item() = default;
};

class Weapon : public Item
{
	void generateWeapon();

public:
	Weapon();
	Weapon(std::string name, int atk = 0, int dmg = 0, Rarity rarity = Rarity::UNIQUE);

	void attack();
	void sellItem();

	~Weapon() = default;
};

class Armor : public Item
{
	Slot slot = Slot::CHEST;
	void generateArmor();
public:
	Armor();
	Armor(std::string name, int def = 0, Slot slot = Slot::CHEST, Rarity rarity = Rarity::UNIQUE);

	void useItem();
	void sellItem();

	Slot getSlot() const { return slot; }
	void ablateArmor();

	~Armor() = default;
};

class Consumable : public Item
{
public:
	using Item::Item;
};