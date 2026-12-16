/*******************************************************************
 * CS 330 Module Eight Assignment - Collision-based 2D animation
 * Amr Osman
 *
 * Game: rocks fall from the top while balls drop in. Move the racket
 * with the mouse to keep the balls in play. Balls crack and break the
 * rocks, bounce off the walls and the metal bumpers, and merge or swap
 * colours when they hit each other. Rocks bump into each other and
 * bounce off the bumpers. Each rock that hits the racket
 * shrinks it; after 3 hits the next one ends the game. Press SPACE to
 * restart (or to add a ball while playing).
 *******************************************************************/
#include <GLFW/glfw3.h>  // 
#include <stb_image.h>
#include <iostream>
#include <vector>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <utility>     // swap
#include <sound.hpp>

using namespace std;

// ---------------------------------------------------------------------------
// Settings
// ---------------------------------------------------------------------------
const char* TITLE = "8-2 Assignment - Amr Osman - amr.osman@snhu.edu ";

const float DEG2RAD = 3.14159f / 180.0f;

const int   ROCK_COUNT = 6;          // rocks falling at the same time
const int   MAX_BALLS = 3;           // most balls the timer will drop in
const float BALL_RADIUS = 0.06f;     // size of a new ball
const float MAX_BALL_RADIUS = 0.11f; // two balls only merge if the result is not bigger than this
const float BIG_BALL_RADIUS = 0.1f;  // balls this big do double damage to rocks

const float START_SPEED = 0.012f;    // speed of a new ball
const float MIN_SPEED = 0.008f;
const float MAX_SPEED = 0.03f;
const float WALL_SPEEDUP = 1.05f;    // a ball gains 5% speed each time it bounces off a wall
const float ROCK_SPEEDUP = 1.03f;    // and 3% each time it hits a rock
const float RACKET_FRICTION = 0.9f;  // the racket's surface takes 10% of the speed away
const float RACKET_WIDTH = 0.45f;    // full racket width
const int   RACKET_SHRINKS = 3;      // rock hits the racket can take (shrinking each time) before game over
const float RACKET_SHRINK = 0.09f;   // width lost per rock hit

Sound soundEngine;  // sound engine for playing sound effects

// ---------------------------------------------------------------------------
// Direction codes: 1 = down, 2 = right, 3 = up, 4 = left,
//                  5 = down-right, 6 = down-left, 7 = up-right, 8 = up-left
// (index 0 is not used)
//
// Each array is a lookup table: the ball's direction code picks the answer.
//  - DIR_X / DIR_Y: how far the ball moves on x and y each frame
//    (1 = right/up, -1 = left/down, 0 = no move).
//    Example: direction 5 -> DIR_X[5] = 1, DIR_Y[5] = -1 -> moves down-right.
//  - FLIP_X: new direction after hitting a left/right side (x is reversed).
//    Example: FLIP_X[5] = 6 -> down-right becomes down-left.
//  - FLIP_Y: new direction after hitting a top/bottom side (y is reversed).
//    Example: FLIP_Y[6] = 8 -> down-left becomes up-left.
//    This Idea I got it from claude it saved me alot of if else statements and 
//    made the code cleaner and easier to read
// ---------------------------------------------------------------------------
const int DIR_X[9] = { 0, 0, 1, 0, -1, 1, -1, 1, -1 };   // x step for each code
const int DIR_Y[9] = { 0, -1, 0, 1, 0, -1, -1, 1, 1 };   // y step for each code
const int FLIP_X[9] = { 0, 1, 4, 3, 2, 6, 5, 8, 7 };     // direction after bouncing off a left/right side
const int FLIP_Y[9] = { 0, 3, 2, 1, 4, 7, 8, 5, 6 };     // direction after bouncing off a top/bottom side

enum BRICKTYPE { REFLECTIVE, DESTRUCTABLE, PADDLE };
enum ONOFF { ON, OFF };

// textures 
GLuint ballTex = 0;
GLuint rockTex[3] = { 0, 0, 0 };   // whole rock, cracked once, cracked twice

// ---------------------------------------------------------------------------
// Helper functions
// ---------------------------------------------------------------------------
GLuint loadTexture(const char* path);
void drawFullScreen(GLuint tex);
void drawImage(GLuint tex, float halfW, float halfH);

// random float between lo and hi
float RandRange(float lo, float hi)
{
	return lo + (hi - lo) * (rand() / (float)RAND_MAX);
}

// keeps a value between lo and hi
float Clamp(float value, float lo, float hi)
{
	return value < lo ? lo : (value > hi ? hi : value);
}

// ---------------------------------------------------------------------------
// Turns an arrow (dx, dy) into one of the 8 direction codes.
// Used for the racket (left end -> up-left, middle -> up, right end -> up-right)
// and for two balls bumping (each ball moves away from the other).
// It never returns 2 (right) or 4 (left), so a ball always moves up or down
// and cannot get stuck going sideways.
// https://gamedev.net/forums/topic/635118-simple-8-way-direction-finding-algorithm/#post-5005812
// ---------------------------------------------------------------------------
int DirectionFrom(float dx, float dy)
{
	float len = sqrt(dx * dx + dy * dy); // length of the arrow, from Pythagoras

	// sideways part: counts only if it is more than 40% of the arrow
	// (about 24 degrees from vertical); 1 = right, -1 = left, 0 = straight
	int sx = (fabs(dx) > 0.4f * len) ? (dx > 0 ? 1 : -1) : 0;

	// up or down part: always 1 (up) or -1 (down), never 0
	int sy = (dy >= 0) ? 1 : -1;

	// combine: down -> 5 (down-right), 6 (down-left), 1 (down)
	if (sy < 0) return (sx > 0) ? 5 : (sx < 0) ? 6 : 1;   // heading down
	// up -> 7 (up-right), 8 (up-left), 3 (up)
	return (sx > 0) ? 7 : (sx < 0) ? 8 : 3;               // heading up
}

// ---------------------------------------------------------------------------
// Brick: used for the falling rocks, the metal bumpers and the racket
// ---------------------------------------------------------------------------
class Brick
{
public:
	float red, green, blue;
	float x, y, width, height;
	BRICKTYPE brick_type;
	ONOFF onoff;
	GLuint texture;
	float fallSpeed = 0.0f;   // how fast it falls
	float angle = 0.0f;       // current rotation in degrees
	float spin = 0.0f;        // degrees turned per frame
	float driftX = 0.0f;      // sideways speed (a rock gets this after hitting a metal bumper)
	int hitCooldown = 0;      // frames before a rock can be cracked by a bumper again
	int hitPoints = 1;        // hits left before a rock breaks
	int maxHitPoints = 1;

	Brick(BRICKTYPE bt, float xx, float yy, float ww, float hh, float rr, float gg, float bb, GLuint tex)
	{
		brick_type = bt;
		x = xx; y = yy;
		width = ww; height = hh;
		red = rr; green = gg; blue = bb;
		texture = tex;
		onoff = ON;
	}

	// a rock loses hit points, shows more cracks, and breaks at zero
	void TakeDamage(int damage)
	{
		hitPoints -= damage;
		if (hitPoints <= 0)
		{
			onoff = OFF;
			return;
		}
		int cracks = maxHitPoints - hitPoints;  
		texture = rockTex[cracks > 2 ? 2 : cracks];
	}

	void drawBrick()
	{
		if (onoff == OFF)
			return;

		float halfW = width / 2;
		float halfH = height / 2;

		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, texture);
		glColor3f(red, green, blue);           // tints the texture;

		glPushMatrix();
		glTranslatef(x, y, 0.0f);              // move to the brick's position
		glRotatef(angle, 0.0f, 0.0f, 1.0f);    // spin around its centre
		glBegin(GL_QUADS);
		glTexCoord2f(1.0f, 1.0f); glVertex2f(halfW, halfH);
		glTexCoord2f(1.0f, 0.0f); glVertex2f(halfW, -halfH);
		glTexCoord2f(0.0f, 0.0f); glVertex2f(-halfW, -halfH);
		glTexCoord2f(0.0f, 1.0f); glVertex2f(-halfW, halfH);
		glEnd();
		glPopMatrix();

		glBindTexture(GL_TEXTURE_2D, 0);
		glDisable(GL_TEXTURE_2D);
	}
};

// puts a rock back above the screen with a new size, speed, spin and full health
void ResetRock(Brick& rock, float startY)
{
	rock.x = RandRange(-0.9f, 0.9f);
	rock.y = startY;
	rock.width = RandRange(0.15f, 0.3f);
	rock.height = rock.width;
	rock.fallSpeed = RandRange(0.003f, 0.007f);
	rock.angle = RandRange(0.0f, 360.0f);
	rock.spin = RandRange(-2.0f, 2.0f);
	rock.driftX = 0.0f;
	rock.hitCooldown = 0;

	// bigger rocks need more hits: small = 1, medium = 2, large = 3
	rock.maxHitPoints = (rock.width < 0.2f) ? 1 : (rock.width < 0.25f) ? 2 : 3;
	rock.hitPoints = rock.maxHitPoints;
	rock.texture = rockTex[0];

	float shade = RandRange(0.8f, 1.0f);       // slightly different greys
	rock.red = shade; rock.green = shade; rock.blue = shade;
	rock.onoff = ON;
}

// true when two bricks overlap (used for rock against racket)
bool BricksOverlap(const Brick& a, const Brick& b)
{
	return fabs(a.x - b.x) < (a.width + b.width) / 2 &&
		fabs(a.y - b.y) < (a.height + b.height) / 2;
}

// a rock that hits a metal bumper is pushed out, slides off sideways,
// spins the other way and cracks (once per hit thanks to the cooldown)
void BounceRockOffBumper(Brick& rock, const Brick& bumper)
{
	if (rock.onoff == OFF || !BricksOverlap(rock, bumper))
		return;

	float dx = rock.x - bumper.x;
	float dy = rock.y - bumper.y;
	float overlapX = (rock.width + bumper.width) / 2 - fabs(dx);
	float overlapY = (rock.height + bumper.height) / 2 - fabs(dy);

	// push the rock out through the side it went in the least
	if (overlapX < overlapY)
		rock.x += (dx < 0) ? -overlapX : overlapX;
	else
		rock.y += (dy < 0) ? -overlapY : overlapY;

	if (rock.hitCooldown > 0)           // still sliding off from the last hit
		return;

	// new direction: away from the bumper's centre, sideways
	rock.driftX = (dx < 0 ? -1.0f : 1.0f) * RandRange(0.004f, 0.008f);
	rock.spin = -rock.spin;
	rock.TakeDamage(1);
	rock.hitCooldown = 30;              // about half a second based on 60 frames/sec 
}

// ---------------------------------------------------------------------------
// Rock against rock
// Each rock is treated as a box (width x height). When two boxes overlap we
// work out how deep they overlap on each axis. The smaller overlap tells us
// which way they hit:
// - side by side (small x overlap): they push apart left/right and swap
// their sideways speeds, like two billiard balls in a head-on hit
// - one on top of the other (small y overlap): they push apart up/down and
// swap falling speeds, so a fast rock hitting a slow one passes its speed on
// In both cases each rock spins the other way so the hit is easy to see.
// https://en.wikipedia.org/wiki/Elastic_collision#
// ---------------------------------------------------------------------------
void CollideRocks(Brick& a, Brick& b)
{
	if (a.onoff == OFF || b.onoff == OFF || !BricksOverlap(a, b))
		return;

	float dx = a.x - b.x;   // positive when a is to the right of b
	float dy = a.y - b.y;   // positive when a is above b
	float overlapX = (a.width + b.width) / 2 - fabs(dx);
	float overlapY = (a.height + b.height) / 2 - fabs(dy);

	if (overlapX < overlapY)
	{
		// side hit: move each rock half the overlap away from the other
		float push = overlapX / 2;
		a.x += (dx < 0) ? -push : push;
		b.x -= (dx < 0) ? -push : push;

		// swap sideways speeds (equal-mass elastic collision)
		swap(a.driftX, b.driftX);

		// if neither was drifting, give them a small push apart so they separate
		if (a.driftX == 0.0f && b.driftX == 0.0f)
		{
			a.driftX = (dx < 0 ? -1.0f : 1.0f) * 0.003f;
			b.driftX = -a.driftX;
		}
	}
	else
	{
		// top/bottom hit: move each rock half the overlap away from the other
		float push = overlapY / 2;
		a.y += (dy < 0) ? -push : push;
		b.y -= (dy < 0) ? -push : push;

		// swap falling speeds: the upper rock slows down, the lower one speeds up
		swap(a.fallSpeed, b.fallSpeed);

		// glancing blow: the rocks slide off each other to opposite sides
		float side = (dx < 0) ? -1.0f : 1.0f;
		a.driftX = side * RandRange(0.002f, 0.005f);
		b.driftX = -side * RandRange(0.002f, 0.005f);
	}

	// both rocks change spin direction after the hit
	a.spin = -a.spin;
	b.spin = -b.spin;
}

// checks every pair of rocks once 
void HandleRockCollisions(vector<Brick>& rocks)
{
	for (int i = 0; i < (int)rocks.size(); i++)
		for (int j = i + 1; j < (int)rocks.size(); j++)
			CollideRocks(rocks[i], rocks[j]);
}

// ---------------------------------------------------------------------------
// Circle: a ball
// ---------------------------------------------------------------------------
class Circle
{
public:
	float red, green, blue;
	float radius;
	float x, y;
	float speed = START_SPEED;
	int direction;   // one of the 8 directions above

	Circle(float xx, float yy, float rad, int dir, float r, float g, float b)
	{
		x = xx; y = yy;
		radius = rad;
		direction = dir;
		red = r; green = g; blue = b;
	}

	// changes speed but keeps it in a playable range
	void ChangeSpeed(float factor)
	{
		speed = Clamp(speed * factor, MIN_SPEED, MAX_SPEED);
	}

	// bounces the ball off whichever side of the brick it hit and pushes it out
	void ReflectOff(float dx, float dy, float halfW, float halfH)
	{
		float overlapX = halfW + radius - fabs(dx);
		float overlapY = halfH + radius - fabs(dy);

		if (overlapX < overlapY)        // hit the left or right side
		{
			x += (dx < 0) ? -overlapX : overlapX;
			direction = FLIP_X[direction];
		}
		else                            // hit the top or bottom side
		{
			y += (dy < 0) ? -overlapY : overlapY;
			direction = FLIP_Y[direction];
		}
	}

	void CheckCollision(Brick* brk)
	{
		if (brk->onoff == OFF)           // ignore broken rocks and a destroyed racket
			return;

		float halfW = brk->width / 2;
		float halfH = brk->height / 2;
		float dx = x - brk->x;
		float dy = y - brk->y;

		// the ball touches the brick when both gaps are smaller than half size + radius
		if (fabs(dx) > halfW + radius || fabs(dy) > halfH + radius)
			return;

		if (brk->brick_type == PADDLE)
		{
			if (DIR_Y[direction] > 0)     // already moving up, ignore
				return;
			y = brk->y + halfH + radius; // sit the ball on top of the racket
			// left end sends it up-left, middle straight up, right end up-right
			direction = DirectionFrom(dx / halfW, 1.0f);
			ChangeSpeed(RACKET_FRICTION); // friction on the racket slows the ball
			//https://www.myinstants.com/en/instant/pop-sfx-75405/
			soundEngine.playSound("./audio/pop.mp3"); // Play sound effect for racket hit
		}
		else if (brk->brick_type == REFLECTIVE)
		{
			ReflectOff(dx, dy, halfW, halfH);
			// https://www.myinstants.com/en/instant/bongo-hit-57438/
			soundEngine.playSound("./audio/bongo.mp3"); // Play sound effect for ball bounce
		}
		else if (brk->brick_type == DESTRUCTABLE)
		{
			ReflectOff(dx, dy, halfW, halfH);
			brk->TakeDamage(radius >= BIG_BALL_RADIUS ? 2 : 1);   // big balls hit harder
			ChangeSpeed(ROCK_SPEEDUP);
			// https://www.myinstants.com/en/instant/big-fall-damage-sound-effect-4793/
			soundEngine.playSound("./audio/damage.mp3"); // // sound effect for a ball hitting a rock
		}
	}

	// moves one step; the walls reflect the ball like a mirror and speed it up
	void MoveOneStep()
	{
		x += DIR_X[direction] * speed;
		y += DIR_Y[direction] * speed;

		if (x < -1 + radius || x > 1 - radius)   // left or right wall
		{
			x = Clamp(x, -1 + radius, 1 - radius);
			direction = FLIP_X[direction];
			ChangeSpeed(WALL_SPEEDUP);
		}
		if (y > 1 - radius && DIR_Y[direction] > 0)   // top wall (new balls enter from above moving down)
		{
			y = 1 - radius;
			direction = FLIP_Y[direction];
			ChangeSpeed(WALL_SPEEDUP);
		}
		// no bottom wall: a ball that gets past the racket is lost
	}

	bool IsLost() const
	{
		return y < -1 - radius;
	}

	void DrawCircle()
	{
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, ballTex);
		glColor3f(red, green, blue);   // colours the grey ball texture
		glBegin(GL_POLYGON);
		for (int i = 0; i < 360; i++)
		{
			float degInRad = i * DEG2RAD;
			glTexCoord2f(cos(degInRad) * 0.5f + 0.5f, sin(degInRad) * 0.5f + 0.5f);
			glVertex2f(cos(degInRad) * radius + x, sin(degInRad) * radius + y);
		}
		glEnd();
		glBindTexture(GL_TEXTURE_2D, 0);
		glDisable(GL_TEXTURE_2D);
	}
};

vector<Circle> balls;

// drops a new ball in from a random spot above the screen, heading down
void SpawnBall()
{
	int downDirs[3] = { 1, 5, 6 };
	Circle ball(RandRange(-0.9f, 0.9f), 1.1f, BALL_RADIUS, downDirs[rand() % 3],
		RandRange(0.3f, 1.0f), RandRange(0.3f, 1.0f), RandRange(0.3f, 1.0f));
	balls.push_back(ball);
}

// ---------------------------------------------------------------------------
// Ball against ball:
//  - two small balls merge into one bigger ball with a blended colour
//  - balls that are too big to merge bounce apart and swap colours
// returns true when ball b was merged into a and must be removed
// ---------------------------------------------------------------------------
bool CollideBalls(Circle& a, Circle& b)
{
	float dx = a.x - b.x;
	float dy = a.y - b.y;
	float dist = sqrt(dx * dx + dy * dy);
	float minDist = a.radius + b.radius;

	if (dist >= minDist)
		return false;

	// keep the same total area when merging
	float mergedRadius = sqrt(a.radius * a.radius + b.radius * b.radius);
	if (mergedRadius <= MAX_BALL_RADIUS)
	{
		float wa = a.radius * a.radius;    // bigger ball counts more
		float wb = b.radius * b.radius;
		float total = wa + wb;
		a.x = (a.x * wa + b.x * wb) / total;
		a.y = (a.y * wa + b.y * wb) / total;
		a.red = (a.red * wa + b.red * wb) / total;
		a.green = (a.green * wa + b.green * wb) / total;
		a.blue = (a.blue * wa + b.blue * wb) / total;
		a.speed = (a.speed * wa + b.speed * wb) / total;
		a.radius = mergedRadius;
		//https://www.myinstants.com/en/instant/bubble-hit-75659/
		soundEngine.playSound("./audio/bubble.mp3"); // Play sound effect for ball merge
		return true;
	}

	if (dist < 0.0001f)                    // same spot: pick a side to split them
	{
		dx = 0.0001f; dy = 0.0f; dist = 0.0001f;
	}

	// push both balls apart so they no longer overlap
	float push = (minDist - dist) / 2;
	a.x += dx / dist * push;  a.y += dy / dist * push;
	b.x -= dx / dist * push;  b.y -= dy / dist * push;

	// send each ball away from the other and swap their colours
	a.direction = DirectionFrom(dx, dy);
	b.direction = DirectionFrom(-dx, -dy);
	swap(a.red, b.red);
	swap(a.green, b.green);
	swap(a.blue, b.blue);
	// https://www.myinstants.com/en/instant/bongo-hit-57438/
	soundEngine.playSound("./audio/bongo.mp3"); // Play sound effect for ball bounce
	return false;
}

// ---------------------------------------------------------------------------
// Checks every pair of balls once for a collision.
// j starts at i + 1, so a ball is never checked against itself
// and each pair (for example 0-1) is checked only one time.
// When two balls merge, CollideBalls() returns true and ball j is removed.
// ---------------------------------------------------------------------------
void HandleBallCollisions()
{
	for (int i = 0; i < (int)balls.size(); i++)
	{
		for (int j = i + 1; j < (int)balls.size(); j++)
		{
			if (CollideBalls(balls[i], balls[j]))   // true = ball j was merged into ball i
			{
				balls.erase(balls.begin() + j);    // remove the merged ball
				j--;   // the balls after it moved back one slot, so check slot j again
			}
		}
	}
}

// ---------------------------------------------------------------------------
// Game state
// ---------------------------------------------------------------------------
// gives the racket its full size, colour and hit count again
void ResetRacket(Brick& racket)
{
	racket.width = RACKET_WIDTH;
	racket.maxHitPoints = RACKET_SHRINKS + 1;   // 3 shrinking hits, the next one ends the game
	racket.hitPoints = racket.maxHitPoints;
	racket.red = 1.0f; racket.green = 1.0f; racket.blue = 1.0f;
	racket.onoff = ON;
}

// a rock hit shrinks the racket and turns it redder; with no hits left the game is over
void DamageRacket(GLFWwindow* window, Brick& racket)
{
	racket.hitPoints--;
	if (racket.hitPoints <= 0)
	{
		racket.onoff = OFF;
		glfwSetWindowTitle(window, "GAME OVER - press SPACE to restart");
		//https://www.myinstants.com/en/instant/epic-fail-trumpet-72825/
		soundEngine.playSound("./audio/fail.mp3"); // Play sound effect for game over
		return;
	}
	racket.width -= RACKET_SHRINK;
	float health = racket.hitPoints / (float)racket.maxHitPoints;   // 1.0 = full, lower = damaged
	racket.green = health;
	racket.blue = health;

	// https://www.myinstants.com/en/instant/big-fall-damage-sound-effect-4793/
	soundEngine.playSound("./audio/damage.mp3"); // Play sound effect for racket hit
}

void RestartGame(GLFWwindow* window, vector<Brick>& rocks, Brick& racket)
{
	balls.clear();
	for (int r = 0; r < (int)rocks.size(); r++)
		ResetRock(rocks[r], 1.2f + r * 0.4f);
	ResetRacket(racket);
	glfwSetWindowTitle(window, TITLE);
}

// ESC quits; SPACE adds a ball while playing or restarts after game over
void processInput(GLFWwindow* window, vector<Brick>& rocks, Brick& racket)
{
	if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
		glfwSetWindowShouldClose(window, true);

	static bool spaceWasDown = false;
	bool spaceDown = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
	if (spaceDown && !spaceWasDown)   // only once per key press
	{
		if (racket.onoff == ON)
			SpawnBall();
		else
			RestartGame(window, rocks, racket);
	}
	spaceWasDown = spaceDown;
}

// the racket follows the mouse left and right and stays on screen
void UpdateRacket(GLFWwindow* window, Brick& racket)
{
	double mouseX, mouseY;
	int winW, winH;
	glfwGetCursorPos(window, &mouseX, &mouseY);
	glfwGetWindowSize(window, &winW, &winH);

	float halfW = racket.width / 2;
	racket.x = Clamp((float)(mouseX / winW * 2.0 - 1.0), -1 + halfW, 1 - halfW);   // pixels -> -1..1
}

// rocks fall, drift and spin; they bounce and crack on the metal bumpers and the side walls,
// and a rock that touches the racket breaks and damages it;
// a rock that leaves the bottom or is broken starts again at the top
void UpdateRocks(GLFWwindow* window, vector<Brick>& rocks, vector<Brick>& bumpers, Brick& racket)
{
	for (int r = 0; r < (int)rocks.size(); r++)
	{
		Brick& rock = rocks[r];
		rock.y -= rock.fallSpeed;
		rock.x += rock.driftX;
		rock.angle += rock.spin;
		if (rock.hitCooldown > 0)
			rock.hitCooldown--;

		// side walls turn a drifting rock around
		float halfW = rock.width / 2;
		if (rock.x < -1 + halfW || rock.x > 1 - halfW)
		{
			rock.x = Clamp(rock.x, -1 + halfW, 1 - halfW);
			rock.driftX = -rock.driftX;
		}

		for (int b = 0; b < (int)bumpers.size(); b++)
			BounceRockOffBumper(rock, bumpers[b]);

		if (racket.onoff == ON && rocks[r].onoff == ON && BricksOverlap(rocks[r], racket))
		{
			rocks[r].onoff = OFF;
			DamageRacket(window, racket);
		}

		if (rocks[r].onoff == OFF || rocks[r].y < -1.0f - rocks[r].height)
			ResetRock(rocks[r], RandRange(1.2f, 1.6f));
	}
}

// moves every ball, checks it against every brick, and removes lost balls
void UpdateBalls(vector<Brick>& rocks, vector<Brick>& bumpers, Brick& racket)
{
	for (int i = 0; i < (int)balls.size(); i++)
	{
		for (int r = 0; r < (int)rocks.size(); r++)
			balls[i].CheckCollision(&rocks[r]);
		for (int b = 0; b < (int)bumpers.size(); b++)
			balls[i].CheckCollision(&bumpers[b]);
		balls[i].CheckCollision(&racket);
		balls[i].MoveOneStep();
	}

	for (int i = (int)balls.size() - 1; i >= 0; i--)
		if (balls[i].IsLost())
			balls.erase(balls.begin() + i);
}

// ---------------------------------------------------------------------------
// Main
// ---------------------------------------------------------------------------
int main(void)
{
	srand((unsigned)time(NULL));

	if (!glfwInit())
		exit(EXIT_FAILURE);

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
	glfwWindowHint(GLFW_SCALE_TO_MONITOR, GLFW_TRUE);
	GLFWwindow* window = glfwCreateWindow(800, 600, TITLE, NULL, NULL);
	if (!window)
	{
		glfwTerminate();
		exit(EXIT_FAILURE);
	}
	
	glfwMakeContextCurrent(window);
	
	glfwSwapInterval(1);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);   // lets the transparent parts of images show through

	// textures
	//https://free-images.com/display/milky_way_galaxy_stars.html
	GLuint bgTex = loadTexture("textures/background.jpg");
	// learnopengl.com/In-Practice/2D-Game/Textures
	GLuint metalTex = loadTexture("textures/block_solid.png");
	// generated with Canva
	GLuint racketTex = loadTexture("textures/racket.png");
	// generated with Canva
	GLuint gameOverTex = loadTexture("textures/gameover.png");
	// generated with Canva
	ballTex = loadTexture("textures/ball.png");
	// generated with Canva
	rockTex[0] = loadTexture("textures/rock.png");
	rockTex[1] = loadTexture("textures/rock_cracked1.png");
	rockTex[2] = loadTexture("textures/rock_cracked2.png");

	// falling rocks, spaced out so they don't all arrive at once
	vector<Brick> rocks;
	for (int i = 0; i < ROCK_COUNT; i++)
	{
		Brick rock(DESTRUCTABLE, 0, 0, 0.2f, 0.2f, 1, 1, 1, rockTex[0]);
		ResetRock(rock, 1.2f + i * 0.4f);
		rocks.push_back(rock);
	}

	// two fixed metal bumpers on the sides that bounce the balls
	vector<Brick> bumpers;
	bumpers.push_back(Brick(REFLECTIVE, -0.7f, -0.2f, 0.3f, 0.06f, 0.75f, 0.8f, 0.9f, metalTex));
	bumpers.push_back(Brick(REFLECTIVE, 0.7f, -0.2f, 0.3f, 0.06f, 0.75f, 0.8f, 0.9f, metalTex));

	// racket near the bottom, moved with the mouse
	Brick racket(PADDLE, 0.0f, -0.85f, RACKET_WIDTH, 0.08f, 1, 1, 1, racketTex);
	ResetRacket(racket);

	int framesToNextBall = 60;   // countdown until the next ball drops in

	// https://learnopengl.com/In-Practice/2D-Game/Audio
	soundEngine.playMusic("./audio/breakout.mp3"); // Play background music in a loop

	while (!glfwWindowShouldClose(window))
	{
		// set up the view
		int width, height;
		glfwGetFramebufferSize(window, &width, &height);
		float ratio = width / (float)height;
		glViewport(0, 0, width, height);
		glClear(GL_COLOR_BUFFER_BIT);

		// input and updates
		processInput(window, rocks, racket);
		UpdateRacket(window, racket);

		// a new ball drops in every 3-5 seconds while playing, up to MAX_BALLS
		if (racket.onoff == ON && --framesToNextBall <= 0 && (int)balls.size() < MAX_BALLS)
		{
			SpawnBall();
			framesToNextBall = 180 + rand() % 121;
		}

		UpdateRocks(window, rocks, bumpers, racket);
		HandleRockCollisions(rocks);   // rocks bump into each other
		HandleBallCollisions();
		UpdateBalls(rocks, bumpers, racket);

		// drawing, back to front
		drawFullScreen(bgTex);
		for (int b = 0; b < (int)bumpers.size(); b++)
			bumpers[b].drawBrick();
		for (int i = 0; i < (int)balls.size(); i++)
			balls[i].DrawCircle();
		for (int r = 0; r < (int)rocks.size(); r++)
			rocks[r].drawBrick();
		racket.drawBrick();

		// game over picture on top (image is 2:1, height adjusted for the window shape)
		if (racket.onoff == OFF)
			drawImage(gameOverTex, 0.7f, 0.7f * 0.5f * ratio);

		glfwSwapBuffers(window);
		glfwPollEvents();
	}

	// clean up
	GLuint allTextures[] = { bgTex, metalTex, racketTex, gameOverTex, ballTex, rockTex[0], rockTex[1], rockTex[2] };
	glDeleteTextures(8, allTextures);
	glfwDestroyWindow(window);
	glfwTerminate();
	exit(EXIT_SUCCESS);
}

// ---------------------------------------------------------------------------
// Texture and drawing helpers
// ---------------------------------------------------------------------------

// loads an image file into an OpenGL texture; returns 0 if the file is missing
GLuint loadTexture(const char* path)
{
	int w, h, channels;
	stbi_set_flip_vertically_on_load(true);   // images start at the top, OpenGL at the bottom
	unsigned char* data = stbi_load(path, &w, &h, &channels, 0);
	if (!data)
	{
		cout << "Failed to load texture: " << path << endl;
		return 0;
	}

	GLenum format = (channels == 4) ? GL_RGBA : GL_RGB;
	GLuint tex;
	glGenTextures(1, &tex);
	glBindTexture(GL_TEXTURE_2D, tex);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexImage2D(GL_TEXTURE_2D, 0, format, w, h, 0, format, GL_UNSIGNED_BYTE, data);
	glBindTexture(GL_TEXTURE_2D, 0);

	stbi_image_free(data);
	return tex;
}

// draws a texture over the whole window
void drawFullScreen(GLuint tex)
{
	drawImage(tex, 1.0f, 1.0f);
}

// draws a texture centred on the screen, halfW / halfH in -1..1 units
void drawImage(GLuint tex, float halfW, float halfH)
{
	glEnable(GL_TEXTURE_2D);
	glBindTexture(GL_TEXTURE_2D, tex);
	glColor3f(1.0f, 1.0f, 1.0f);   // no tint

	glBegin(GL_QUADS);
	glTexCoord2f(0.0f, 0.0f); glVertex2f(-halfW, -halfH);
	glTexCoord2f(1.0f, 0.0f); glVertex2f(halfW, -halfH);
	glTexCoord2f(1.0f, 1.0f); glVertex2f(halfW, halfH);
	glTexCoord2f(0.0f, 1.0f); glVertex2f(-halfW, halfH);
	glEnd();

	glBindTexture(GL_TEXTURE_2D, 0);
	glDisable(GL_TEXTURE_2D);
}