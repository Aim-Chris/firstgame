#include <raylib.h>
#include <net/net.h>
#include <story/story.h>
#include <player/health.h>
#include <story/dialogue.h>

#define TEST_KEYS      1        // K takes 20 health. Set to 0 before you share the game
#define THOUGHT_MIN    18.0f    // she says something to herself after a random time between these two, in seconds
#define THOUGHT_MAX    35.0f
#define LOW_HEALTH     35.0f    // she says something below this

// The things she says to herself. She picks one at random, but never the same one twice in a row.
static const char *thoughts[] = {
    "I'm so scared. I just want to go home.",
    "Okay, Lumina. You can get out of here.",
    "Why is it so foggy? I can barely see.",
};
#define THOUGHT_COUNT ((int)(sizeof(thoughts) / sizeof(thoughts[0])))

static bool  active;
static float thoughtTimer;     // seconds until the next thought
static int   lastThought;
static bool  hasSeen, hasKilled, hasBeenLow;   // she only comments on the first time

// How long until she says something again
void WaitForThought()
{
    thoughtTimer = GetRandomValue((int)(THOUGHT_MIN * 10), (int)(THOUGHT_MAX * 10)) / 10.0f;
}

void StartStory()
{
    active = !NetActive();
    ClearLines();
    WaitForThought();
    lastThought = -1;
    hasSeen = hasKilled = hasBeenLow = false;
}

void EndStory()
{
    ClearLines();
    active = false;
}

// Says the line only the first time something happens
void SayOnce(bool *done, const char *text, float seconds)
{
    if (!active || *done) return;
    *done = true;
    ClearLines();
    Say(text, seconds);
    WaitForThought();
}

void StoryEnemySeen()
{
    SayOnce(&hasSeen, "Hello? Can you help me? I'm lost and my car is out of gas.", 3.0f);
}

// Every single hit, and it interrupts whatever she was saying
void StoryHurt()
{
    if (!active) return;
    ClearLines();
    Say("Ow! What the fuck?", 2.0f);
    WaitForThought();
}

void StoryKill()
{
    SayOnce(&hasKilled, "Oh my god, oh my god, I just shot that thing!", 4.0f);
}

void SayRandomThought()
{
    int pick = GetRandomValue(0, THOUGHT_COUNT - 1);
    if (pick == lastThought) pick = (pick + GetRandomValue(1, THOUGHT_COUNT - 1)) % THOUGHT_COUNT;
    lastThought = pick;
    Say(thoughts[pick], 2.0f);
}

void UpdateThoughts(float dt)
{
    if (IsTalking()) return;

    thoughtTimer -= dt;
    if (thoughtTimer > 0.0f) return;

    SayRandomThought();
    WaitForThought();
}

void UpdateStory(float dt)
{
    if (!active) return;
    if (TEST_KEYS && IsKeyPressed(KEY_K)) HurtPlayer(20.0f);
    if (GetHealth() < LOW_HEALTH && !IsTalking()) SayOnce(&hasBeenLow, "I won't die here.", 3.5f);
    UpdateThoughts(dt);
    UpdateDialogue(dt);
}

void DrawStory()
{
    if (active) DrawDialogue();
}