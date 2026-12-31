#include <raylib.h>
#include <raymath.h>
#include <ctype.h>
#include <story/dialogue.h>

#define MAX_LINES    16
#define LINE_GAP     0.4f     // silence between two lines
#define FADE_TIME    0.3f
#define TEXT_SIZE    34       // at 1080p, it scales with the window
#define TEXT_HEIGHT  0.80f    // how far down the screen

#define VOICE_FOLDER "assets/voice"
#define VOICE_VOLUME 1.0f
#define VOICE_NAME   128      // longest file name

typedef struct {
    const char *text;
    float       seconds;
} Line;

static Line  lines[MAX_LINES];
static int   lineCount;
static float lineTime;        // how long the first line has been showing

static Sound voice;           // the line she is saying right now

// ---------- Voice ----------

// "I'm fine. Really!" becomes "im_fine_really", so every line finds its own file
void VoiceName(const char *text, char *name)
{
    int n = 0;
    for (; *text && n < VOICE_NAME - 1; text++) {
        unsigned char c = (unsigned char)*text;
        if (isalnum(c))                                      name[n++] = (char)tolower(c);
        else if (c != '\'' && n > 0 && name[n - 1] != '_')   name[n++] = '_';
    }
    while (n > 0 && name[n - 1] == '_') n--;
    name[n] = '\0';
}

void StopVoice()
{
    if (IsSoundValid(voice)) UnloadSound(voice);
    voice = (Sound){ 0 };
}

// Plays the recording of the first line. Without a file you only see the subtitle.
void StartVoice()
{
    StopVoice();

    char name[VOICE_NAME];
    VoiceName(lines[0].text, name);
    const char *path = TextFormat("%s/%s.wav", VOICE_FOLDER, name);
    if (!FileExists(path)) {
        TraceLog(LOG_INFO, "No voice for this line: %s", path);
        return;
    }

    voice = LoadSound(path);
    if (!IsSoundValid(voice)) return;
    SetSoundVolume(voice, VOICE_VOLUME);
    PlaySound(voice);

    // The subtitle never disappears before she is done
    float length = (float)voice.frameCount / voice.stream.sampleRate + 0.3f;
    lines[0].seconds = fmaxf(lines[0].seconds, length);
}

// ---------- Lines ----------

void Say(const char *text, float seconds)
{
    if (lineCount >= MAX_LINES) return;
    lines[lineCount++] = (Line){ text, seconds };
    if (lineCount == 1) StartVoice();
}

void ClearLines()
{
    StopVoice();
    lineCount = 0;
    lineTime  = 0.0f;
}

bool IsTalking()
{
    return lineCount > 0;
}

void NextLine()
{
    for (int i = 1; i < lineCount; i++) lines[i - 1] = lines[i];
    lineCount--;
    lineTime = 0.0f;

    if (lineCount > 0) StartVoice();
    else               StopVoice();
}

void UpdateDialogue(float dt)
{
    if (lineCount == 0) return;
    lineTime += dt;
    if (lineTime >= lines[0].seconds + LINE_GAP) NextLine();
}

void DrawDialogue()
{
    if (lineCount == 0 || lineTime >= lines[0].seconds) return;

    float fadeIn  = lineTime / FADE_TIME;
    float fadeOut = (lines[0].seconds - lineTime) / FADE_TIME;
    float alpha   = Clamp(fminf(fadeIn, fadeOut), 0.0f, 1.0f);

    int size = TEXT_SIZE * GetScreenHeight() / 1080;
    int w = MeasureText(lines[0].text, size);
    int x = (GetScreenWidth() - w) / 2;
    int y = (int)(GetScreenHeight() * TEXT_HEIGHT);
    int pad = size / 2;

    DrawRectangle(x - pad, y - pad / 2, w + pad * 2, size + pad, Fade(BLACK, 0.55f * alpha));
    DrawText(lines[0].text, x, y, size, Fade(RAYWHITE, alpha));
}