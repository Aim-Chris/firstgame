#include <raylib.h>
#include <net/net.h>
#include <story/story.h>
#include <player/health.h>
#include <story/dialogue.h>

#define TEST_KEYS      1        // K takes 20 health. Set to 0 before you share the game
#define THOUGHT_EVERY  25.0f    // seconds between the things she says to herself
#define LOW_HEALTH     35.0f    // she says something below this

#define THOUGHT_LINES  5        // most lines in one thought

// She says them in this order, then starts over. Lines in the same { } come right after each other.
static const char *thoughts[][THOUGHT_LINES] = {
    { "Everything is simply a shape. A form.",
      "An identifier to let others recognize me as me.",
      "But then, what am I?",
      "Is this me? My true self? My fake self?",
      "What is it that I am?" },
    { "Nobody understands me!" },
    { "I'm so scared. I just want to go home." },
    { "Okay, Lumina. You can get out of here." },
};
#define THOUGHT_COUNT ((int)(sizeof(thoughts) / sizeof(thoughts[0])))

static bool  active;
static float thoughtTimer;
static int   nextThought;
static bool  hasSeen, hasKilled, hasBeenLow;   // she only comments on the first time

void StartStory()
{
    active = !NetActive();
    ClearLines();
    thoughtTimer = 0.0f;
    nextThought  = 0;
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
    thoughtTimer = 0.0f;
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
    thoughtTimer = 0.0f;
}

void StoryKill()
{
    SayOnce(&hasKilled, "Oh my god, oh my god, I just shot that thing!", 4.0f);
}

void UpdateThoughts(float dt)
{
    if (IsTalking()) return;

    thoughtTimer += dt;
    if (thoughtTimer < THOUGHT_EVERY) return;

    thoughtTimer = 0.0f;
    for (int i = 0; i < THOUGHT_LINES && thoughts[nextThought][i]; i++) Say(thoughts[nextThought][i], 2.0f);
    nextThought = (nextThought + 1) % THOUGHT_COUNT;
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