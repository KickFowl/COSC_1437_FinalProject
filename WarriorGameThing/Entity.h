#pragma once

#include <string>

enum class resources {
	HP, MP, SP
};

class Entity
{
	std::string name = "";

	int maxHP = 100, maxMP = 50, maxSP = 50;
	int hp = 100, mp = 50, sp = 50;

	bool alive = true;

public:

	Entity() = default;
	Entity(int hp, int mp, int sp) : maxHP(hp), maxMP(mp), maxSP(sp) { refillResources(); }

	// Sets hp, mp, and sp to their max
	void refillResources();

	// Checks if alive and hp > 0
	bool isALive();

	void takeDamage(int damage);
	void heal(int amount);
	void restoreMP(int amount);
	void restoreSP(int amount);

	// Returns bool so game logic can deny use of skill/spell/weapon
	bool spendMP(int cost);
	bool spendSP(int cost);

	// Returns whether specified resource is overfull
	bool isOverfull(resources resource) const;

	// Basic getters
	std::string getName() const { return name; }

	int getMaxHP() const { return maxHP; }
	int getMaxMP() const { return maxMP; }
	int getMaxSP() const { return maxSP; }
	int getHP() const { return hp; }
	int getMP() const { return mp; }
	int getSP() const { return sp; }

	// Basic setters
	void setName(std::string newName) { name = newName; }

	virtual ~Entity() = default;
};