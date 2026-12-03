.

#include <cstdlib>   
#include <ctime>     

const int ROWS = 40;
const int COLS = 40;

// Constants
const int NUM_GHOSTS = 4;     // number of ghosts
const int NoDir = -1;         // ghost is not moving in any direction
const int Dirs = 4;           // up, left, down, right
const int LeftCol = 0;        // first column of the maze
const int RightCol = 18;      // last column of the maze
const int GhostSpeed = 10;    // frames per ghost move
const int BlueSpeed = 16;     // frames per ghost move when blue
const int BlueTime = 300;     // frames ghosts stay blue (5 seconds)
const int FlashTime = 120;    // ghosts start flashing when blue time left is below this
const int FlashGap = 10;      // frames between each flash
const int GhostPoints = 200;  // score for eating a blue ghost
const int BigDistance = 9999; // bigger than any distance in the maze
const int NoPower = -1;       // lastPower before the first frame
const int Chaser1 = 0;        // first chaser ghost
const int Chaser2 = 2;        // second chaser ghost
const int Half = 2;           // direction + 2 (mod 4) is the opposite direction

// Direction offsets: 0 = up, 1 = left, 2 = down, 3 = right
const int dr[Dirs] = { -1, 0, 1, 0 };
const int dc[Dirs] = { 0, -1, 0, 1 };

extern int ghostRow[NUM_GHOSTS];
extern int ghostCol[NUM_GHOSTS];
extern int ghostDir[NUM_GHOSTS];
extern int ghostStartRow[NUM_GHOSTS];
extern int ghostStartCol[NUM_GHOSTS];

bool isWall(char maze[ROWS][COLS], int r, int c);

bool ghostBlue[NUM_GHOSTS];     // true while a ghost is frightened
int ghostTick[NUM_GHOSTS];      // frame counter used to slow ghosts down
int blueLeft = 0;               // frames of frightened mode remaining
int lastPower = NoPower; // power pellets seen last frame (detects pickups)
bool randomSeeded = false;      // srand must only be called once

// Returns the absolute value of x.
int absValue(int x)
{
	if (x < 0)
		x = -x;
	return x;
}

// Returns a random number from 0 to max - 1 using rand().
// srand(time(0)) is called the first time this is used.
int randomNumber(int max)
{
	if (randomSeeded == false)
	{
		srand((unsigned int)time(0));
		randomSeeded = true;
	}
	return rand() % max;
}

// Counts the power pellets ('o') left in the maze.
int countPower(char maze[ROWS][COLS])
{
	int count = 0;
	for (int r = 0; r < ROWS; r++)
		for (int c = 0; c < COLS; c++)
			if (maze[r][c] == 'o')
				count++;
	return count;
}

// Returns true if ghost i is one of the chasing ghosts.
bool isChaser(int i)
{
	if (i == Chaser1 || i == Chaser2)
		return true;
	return false;
}

// Sends ghost i back to its starting cell and clears its state.
void sendHome(int i)
{
	ghostRow[i] = ghostStartRow[i];
	ghostCol[i] = ghostStartCol[i];
	ghostDir[i] = NoDir;
	ghostBlue[i] = false;
	ghostTick[i] = 0;
}

// Prepares all ghost state at the start of a game and seeds the random generator.
void initGhostState()
{
	if (randomSeeded == false)
	{
		srand((unsigned int)time(0));
		randomSeeded = true;
	}
	for (int i = 0; i < NUM_GHOSTS; i++)
	{
		ghostDir[i] = NoDir;
		ghostBlue[i] = false;
		ghostTick[i] = 0;
	}
	blueLeft = 0;
	lastPower = NoPower;
}

// Sends every ghost that exists back home (used when the player loses a life).
void resetAll()
{
	for (int i = 0; i < NUM_GHOSTS; i++)
		if (ghostStartRow[i] >= 0)
			sendHome(i);
	blueLeft = 0;
}

// Makes every ghost on the board frightened for BlueTime frames.
void frightenGhosts()
{
	for (int i = 0; i < NUM_GHOSTS; i++)
		if (ghostRow[i] >= 0)
			ghostBlue[i] = true;
	blueLeft = BlueTime;
}

// Returns true if ghost i should be drawn blue (flashes near the end of the effect).
bool showBlue(int i)
{
	if (ghostBlue[i] == false)
		return false;
	if (blueLeft > FlashTime)
		return true;
	if ((blueLeft / FlashGap) % 2 == 1)
		return true;
	return false;
}

// Chooses the direction ghost i moves next.
// Never reverses unless it is a dead end; chasers head toward the player, others pick randomly.
int pickDir(int i, char maze[ROWS][COLS], int prow, int pcol)
{
	int options[Dirs];
	int count = 0;
	int back = NoDir;
	if (ghostDir[i] != NoDir)
		back = (ghostDir[i] + Half) % Dirs;

	// At a tunnel exit the ghost is not allowed to keep going; it turns around.
	if ((ghostCol[i] == LeftCol && ghostDir[i] == 1) || (ghostCol[i] == RightCol && ghostDir[i] == 3))
	{
		if (isWall(maze, ghostRow[i] + dr[back], ghostCol[i] + dc[back]) != true)
			return back;
		return NoDir;
	}

	// Collect every open direction except straight back.
	for (int d = 0; d < Dirs; d++)
	{
		if (d != back)
		{
			if (isWall(maze, ghostRow[i] + dr[d], ghostCol[i] + dc[d]) != true)
			{
				options[count] = d;
				count++;
			}
		}
	}

	// Dead end: turning back is the only option.
	if (count == 0)
	{
		if (back != NoDir)
		{
			if (isWall(maze, ghostRow[i] + dr[back], ghostCol[i] + dc[back]) != true)
				return back;
		}
		return NoDir;
	}

	// Chasers pick the option that gets closest to the player (Manhattan distance).
	if (isChaser(i) == true && ghostBlue[i] == false)
	{
		int bestDir = options[0];
		int bestDistance = BigDistance;
		for (int k = 0; k < count; k++)
		{
			int d = options[k];
			int distance = absValue(ghostRow[i] + dr[d] - prow) + absValue(ghostCol[i] + dc[d] - pcol);
			if (distance < bestDistance)
			{
				bestDistance = distance;
				bestDir = d;
			}
		}
		return bestDir;
	}

	// Wanderers (and frightened ghosts) choose randomly with rand() % count.
	return options[randomNumber(count)];
}

// Handles a ghost touching the player. Returns true if the player lost a life.
bool hit(int i, int& score, int& lives)
{
	if (ghostBlue[i] == true)
	{
		score = score + GhostPoints;
		sendHome(i);
		return false;
	}
	lives--;
	resetAll();
	return true;
}

// Updates all ghosts for one frame. Returns true if the player was caught (lost a life).
bool updateGhosts(char maze[ROWS][COLS], int pr, int pc, int oldPr, int oldPc, int& score, int& lives)
{
	// Count down the frightened timer and calm the ghosts when it ends.
	if (blueLeft > 0)
	{
		blueLeft--;
		if (blueLeft == 0)
			for (int i = 0; i < NUM_GHOSTS; i++)
				ghostBlue[i] = false;
	}

	// If a power pellet disappeared since last frame, the player just ate it.
	int power = countPower(maze);
	if (lastPower != NoPower && power < lastPower)
		frightenGhosts();
	lastPower = power;

	// Collision check before the ghosts move (player walked into a ghost).
	for (int i = 0; i < NUM_GHOSTS; i++)
	{
		if (ghostRow[i] >= 0 && ghostRow[i] == pr && ghostCol[i] == pc)
		{
			if (hit(i, score, lives) == true)
				return true;
		}
	}

	// Move each ghost when its tick counter reaches its speed threshold.
	for (int i = 0; i < NUM_GHOSTS; i++)
	{
		if (ghostRow[i] < 0)
			continue;

		ghostTick[i]++;
		int speed = GhostSpeed;
		if (ghostBlue[i] == true)
			speed = BlueSpeed;
		if (ghostTick[i] < speed)
			continue;
		ghostTick[i] = 0;

		int d = pickDir(i, maze, pr, pc);
		if (d == NoDir)
			continue;

		int fromRow = ghostRow[i];
		int fromCol = ghostCol[i];
		ghostDir[i] = d;
		ghostRow[i] = ghostRow[i] + dr[d];
		ghostCol[i] = ghostCol[i] + dc[d];

		// Caught the player either by landing on them or by swapping places with them.
		bool sameCell = false;
		if (ghostRow[i] == pr && ghostCol[i] == pc)
			sameCell = true;

		bool swapped = false;
		if (fromRow == pr && fromCol == pc && ghostRow[i] == oldPr && ghostCol[i] == oldPc)
			swapped = true;

		if (sameCell == true || swapped == true)
		{
			if (hit(i, score, lives) == true)
				return true;
		}
	}

	return false;
}
