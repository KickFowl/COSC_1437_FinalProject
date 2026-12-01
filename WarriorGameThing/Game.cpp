#include "Game.h"

void Game::pollEvents(EventHandle& hndl)
{
	if (!hndl.getAllEventofType(Events::ESCAPE).empty()) {
		running = false;
	}

	Event mouseMovement = hndl.getFirstofType(Events::MOUSE_MOVE);
	if (mouseMovement)
	{
		std::cout << mouseMovement->currentLife << std::endl;
	}
	else std::cout << "Found nullptr" << std::endl;

	hndl.listEvents();
}
