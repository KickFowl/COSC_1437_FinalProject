#include "EventHandle.h"

void EventHandle::killSlot(Event& slot)
{
	delete slot;
	slot = nullptr;
}

Event EventHandle::addEvent()
{
	auto it = std::find(eventStack.begin(), eventStack.end(), nullptr);

	Event newEvent = new EVENT();

	if (it != eventStack.end())
	{
		*it = newEvent; // insert into tombstone
	}
	else
	{
		eventStack.push_back(newEvent); // append if no tombstone
	}

	return newEvent;
}

void EventHandle::ageEvents()
{
	for (Event& slot : eventStack)
	{
		if (slot == nullptr || slot->immortal) continue;

		slot->currentLife++;
		if (slot->currentLife > slot->lifeSpan) killSlot(slot);
	}
}

bool EventHandle::killEvent(Event ptr)
{
	if (ptr == nullptr) return false;

	auto it = std::find(eventStack.begin(), eventStack.end(), ptr);
	if (it != eventStack.end() && *it != nullptr)
	{
		killSlot(*it);
		return true;
	}
	return false;
}

void EventHandle::clearEvents()
{
	for (Event& slot : eventStack)
	{
		delete slot;
		slot = nullptr;
	}
	eventStack.clear();
}

void EventHandle::listEvents()
{
	for (Event i : eventStack)
	{
		if (i != nullptr) i->print();
	}
}

void EventHandle::printEvent(Event event)
{
	if (event != nullptr) event->print();
}

std::vector<Event> EventHandle::getAllEventofType(const Events Type) const
{
	std::vector<Event> list;

	for (Event i : eventStack)
	{
		if (i != nullptr && i->type == Type) list.push_back(i);
	}

	return list;
}

Event EventHandle::getFirstofType(const Events Type) const
{
	auto it = std::find_if(eventStack.begin(), eventStack.end(),
		[Type](const Event U) { return U != nullptr && U->type == Type; });
	if (it == eventStack.end()) return nullptr;
	return *it;
}

EventHandle::~EventHandle()
{
	clearEvents();
}