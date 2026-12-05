#pragma once
#include <vector>
#include <algorithm>

#include "defenitions.h"

class EventHandle
{
	std::vector<Event> eventStack;

	void killSlot(Event& slot);
public:
	// Used to add events across the game
	Event addEvent();

	template <typename T>
	Event addEvent(T metadata)
	{
		auto it = std::find(eventStack.begin(), eventStack.end(), nullptr);

		Event newEvent = new MetaEvent<T>(metadata);

		if (it != eventStack.end()) *it = newEvent; // insert into tombstone
		else eventStack.push_back(newEvent);        // append if no tombstone

		return newEvent;
	}

	// Increments life of every active event and destroys expired ones
	void ageEvents();

	// Searches eventStack for ptr, deletes it, and clears its slot
	bool killEvent(Event ptr);

	// Kills every event
	void clearEvents();

	// Lists all current events
	void listEvents();

	// Helper function for debugging
	void printEvent(Event event);

	// Polling functions
	std::vector<Event> getAllEventofType(const Events Type) const;
	Event getFirstofType(const Events Type) const;

	~EventHandle();
};