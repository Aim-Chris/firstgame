#include <raylib.h>
#include <net/net.h>
#include <story/story.h>
#include <player/health.h>
#include <story/dialogue.h>

#define TEST_KEYS      1        // K takes 20 health. Set to 0 before you share the game
#define THOUGHT_EVERY  25.0f    // seconds between the things she says to herself
#define LOW_HEALTH     35.0f    // she says something below this

// She says them in this order, then starts over
static const char *thoughts[] = {
    "Ooh, snow! Okay, that's actually really pretty.",
    "Hellooo? Anybody want to walk me home?",
    "La la la... how does that song go again?",
    "I should've been home by now.",
    "I've passed this car already. I think.",
    "Did anyone even notice I left?",
    "It's fine. I'm fine.",
};
#define THOUGHT_COUNT ((int)(sizeof(thoughts) / sizeof(thoughts[0])))

static bool  active;
static float thoughtTimer;
static int   nextThought;
static bool  hasSeen, hasBeenHurt, hasKilled, hasBeenLow;   // she only comments on the first time

void StartStory()
{
    active = !NetActive();
    ClearLines();
    thoughtTimer = 0.0f;
    nextThought  = 0;
    hasSeen = hasBeenHurt = hasKilled = hasBeenLow = false;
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
    SayOnce(&hasSeen, "Um. Hi? Are you... okay?", 3.0f);
}

void StoryHurt()
{
    SayOnce(&hasBeenHurt, "Ow! What is WRONG with you?!", 3.0f);
}

void StoryKill()
{
    SayOnce(&hasKilled, "Oh my god. Oh my god. It didn't have a face.", 4.0f);
}

void UpdateThoughts(float dt)
{
    if (IsTalking()) return;

    thoughtTimer += dt;
    if (thoughtTimer < THOUGHT_EVERY) return;

    thoughtTimer = 0.0f;
    Say(thoughts[nextThought], 3.5f);
    nextThought = (nextThought + 1) % THOUGHT_COUNT;
}

void UpdateStory(float dt)
{
    if (!active) return;
    if (TEST_KEYS && IsKeyPressed(KEY_K)) HurtPlayer(20.0f);
    if (GetHealth() < LOW_HEALTH) SayOnce(&hasBeenLow, "I can't... I can't see anything.", 3.5f);
    UpdateThoughts(dt);
    UpdateDialogue(dt);
}

void DrawStory()
{
    if (active) DrawDialogue();
}