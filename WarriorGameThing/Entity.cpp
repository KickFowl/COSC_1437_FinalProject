#include "Entity.h"
#include <algorithm>

void Entity::refillResources()
{
	hp = maxHP;
	mp = maxMP;
	sp = maxSP;
	alive = (hp > 0);
}

bool Entity::isALive()
{
	if (hp <= 0) {
		alive = false;
	}
	return alive;
}

void Entity::takeDamage(int damage)
{
	if (damage < 0) damage = 0;
	hp -= damage;
	if (hp <= 0) {
		hp = 0;
		alive = false;
	}
}

void Entity::heal(int amount)
{
	if (amount <= 0) return;
	hp = (std::min)(hp + amount, maxHP);
	if (hp > 0) alive = true;
}

void Entity::restoreMP(int amount)
{
	if (amount <= 0) return;
	mp = (std::min)(mp + amount, maxMP);
}

void Entity::restoreSP(int amount)
{
	if (amount <= 0) return;
	sp = (std::min)(sp + amount, maxSP);
}

bool Entity::spendMP(int cost)
{
	if (cost < 0 || mp < cost) return false;
	mp -= cost;
	return true;
}

bool Entity::spendSP(int cost)
{
	if (cost < 0 || sp < cost) return false;
	sp -= cost;
	return true;
}

bool Entity::isOverfull(resources resource) const
{
	switch (resource) {
	case resources::HP: return hp > maxHP;
	case resources::MP: return mp > maxMP;
	case resources::SP: return sp > maxSP;
	default: return false;
	}
}