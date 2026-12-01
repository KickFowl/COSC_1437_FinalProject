#pragma once
#include <vector>
#include <algorithm>

#include "defenitions.h"

class EventHandle
{
	std::vector<Event> eventStack;

	void killSlot(Event slot);
public:
	//used to add events across the game
	Event addEvent();

	template <typename T>
	Event addEvent(T metadata)
	{
		//Looks for an empty slot
		auto it = std::find(eventStack.begin(), eventStack.end(), nullptr);

		//Allocate memory
		Event newEvent = new MetaEvent<T>(metadata);

		if (it != eventStack.end()) *it = newEvent; //insert into tombstone
		else eventStack.push_back(newEvent); //Append if no tombstone

		return newEvent;
	}

	//goes through and adds 1 to the life of every event still in the stack.
	void ageEvents();

	//if an event reaches it's lifespan we kill it and remove it from the stack
	//Searches EventStack for event returning true after killing it
	bool killEvent(Event ptr);
	//Kills every event
	void clearEvents();

	//lists all current events
	void listEvents();

	//Helper function for debugging
	void printEvent(Event event);

	//getters

	//polling functions
	std::vector<Event> getAllEventofType(const Events Type) const;
	Event getFirstofType(const Events Type) const;

	~EventHandle();
};
