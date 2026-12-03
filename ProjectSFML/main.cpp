// main.cpp
// The game is always in ONE state: menu, countdown, playing, win or lose.
// Each frame the loop reads the input, then switches on gameState to update and draw that state.
// (the update and draw functions are in GameState.cpp)

#include <iostream>
#include <optional>
#include <SFML/Graphics.hpp>

using namespace std;
using namespace sf;

// ---------- The five states (these must be the same as in GameState.cpp) ----------
const int MENU = 0;
const int COUNTDOWN = 1;      // the 3-2-1 before play starts
const int PLAYING = 2;
const int WIN = 3;
const int LOSE = 4;

int gameState = MENU;                         // the state we are in right now
Keyboard::Key keyPressed = Keyboard::Key::Unknown;   // key pressed this frame (Unknown = none)

// ---------- Functions from GameState.cpp ----------
void updateMenu(RenderWindow& window);
void drawMenuScreen(RenderWindow& window, const Font& font);
void updateCountdown();
void drawCountdownScreen(RenderWindow& window, const Font& font);
void updatePlaying();
void drawGame(RenderWindow& window, const Font& font);
void updateEndScreen();
void drawEndState(RenderWindow& window, const Font& font, bool didWin);
// sounds.cpp
void loadSounds();


// Reads the window events and remembers which key was pressed this frame
void handleInput(RenderWindow& window)
{
	keyPressed = Keyboard::Key::Unknown;
	while (const optional event = window.pollEvent())
	{
		if (event->is<Event::Closed>())
			window.close();
		else if (const auto* k = event->getIf<Event::KeyPressed>())
			keyPressed = k->code;
	}
}


int main()
{
	RenderWindow window(VideoMode({ 570, 680 }), "Pac-Man");
	window.setFramerateLimit(60);
	window.setKeyRepeatEnabled(false);    // one key press = one action

	Font font;
	if (!font.openFromFile("arial.ttf") && !font.openFromFile("C:/Windows/Fonts/arial.ttf"))
	{
		cout << "Could not load a font (put arial.ttf next to maze.txt)" << endl;
		return 1;
	}

	loadSounds();

	while (window.isOpen())
	{
		handleInput(window);

		window.clear(Color::Black);
		switch (gameState)
		{
		case MENU:
			updateMenu(window);
			drawMenuScreen(window, font);
			break;

		case COUNTDOWN:
			updateCountdown();
			drawCountdownScreen(window, font);
			break;

		case PLAYING:
			updatePlaying();
			drawGame(window, font);
			break;

		case WIN:
			updateEndScreen();
			drawEndState(window, font, true);
			break;

		case LOSE:
			updateEndScreen();
			drawEndState(window, font, false);
			break;
		}
		window.display();
	}

	return 0;
}