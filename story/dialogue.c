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

#define LOUD_RATE    30       // the loudness of the voice is measured this many times every second
#define LOUD_MAX     600      // 20 seconds is enough for every line
static float loudness[LOUD_MAX];
static int   loudCount;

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
    loudCount = 0;
}

// Goes through the recording and remembers how loud every moment is
void MeasureVoice(Wave wave)
{
    float *samples = LoadWaveSamples(wave);
    int    part    = wave.sampleRate / LOUD_RATE;
    float  loudest = 0.001f;

    for (loudCount = 0; loudCount < LOUD_MAX && (loudCount + 1) * part <= (int)wave.frameCount; loudCount++) {
        float sum = 0.0f;
        for (int i = 0; i < part; i++) {
            float s = samples[(loudCount * part + i) * wave.channels];
            sum += s * s;
        }
        loudness[loudCount] = sqrtf(sum / part);
        loudest = fmaxf(loudest, loudness[loudCount]);
    }
    for (int i = 0; i < loudCount; i++) loudness[i] /= loudest;
    UnloadWaveSamples(samples);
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

    Wave wave = LoadWave(path);
    if (!IsWaveValid(wave)) return;
    voice = LoadSoundFromWave(wave);
    MeasureVoice(wave);
    UnloadWave(wave);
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

float VoiceLoudness()
{
    if (lineCount == 0 || lineTime >= lines[0].seconds) return 0.0f;

    if (loudCount > 0) {
        int i = (int)(lineTime * LOUD_RATE);
        return i < loudCount ? loudness[i] : 0.0f;
    }

    // No recording: about five syllables every second, with little breaks
    if (lineTime > lines[0].seconds * 0.75f) return 0.0f;
    float word = Clamp(sinf(lineTime * 4.3f) * 2.0f + 1.4f, 0.0f, 1.0f);
    return fabsf(sinf(lineTime * 15.0f)) * word * 0.8f;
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