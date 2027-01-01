#include <raylib.h>
#include <raymath.h>
#include <cutscene/mouth.h>

#define LIP_SPEED 22.0f     // how fast the lips follow the voice

void LoadMouth(Mouth *m, Rig *person, const char *path, const Rectangle *places, int patches)
{
    *m = (Mouth){ 0 };
    Image all = LoadImage(path);
    if (!all.data || !person->joints) { UnloadImage(all); return; }

    m->face    = person->model.materials[person->model.meshMaterial[0]].maps[MATERIAL_MAP_DIFFUSE].texture;
    m->patches = patches;
    ImageFormat(&all, m->face.format);

    // One column for every step, one row for every patch
    float column = (float)all.width / MOUTH_STEPS, y = 0.0f;
    for (int i = 0; i < patches; i++) {
        m->places[i] = places[i];
        for (int k = 0; k < MOUTH_STEPS; k++)
            m->pictures[i][k] = ImageFromImage(all, (Rectangle){ k * column, y, places[i].width, places[i].height });
        y += places[i].height;
    }
    UnloadImage(all);
}

// Call before UnloadRig. The face itself belongs to the rig.
void UnloadMouth(Mouth *m)
{
    for (int i = 0; i < m->patches; i++)
        for (int k = 0; k < MOUTH_STEPS; k++) UnloadImage(m->pictures[i][k]);
    *m = (Mouth){ 0 };
}

void MoveMouth(Mouth *m, float open, float dt)
{
    m->open = Lerp(m->open, Clamp(open, 0.0f, 1.0f), Clamp(LIP_SPEED * dt, 0.0f, 1.0f));

    int step = (int)(m->open * (MOUTH_STEPS - 1) + 0.5f);
    if (step == m->step) return;
    m->step = step;
    for (int i = 0; i < m->patches; i++) UpdateTextureRec(m->face, m->places[i], m->pictures[i][step].data);
}