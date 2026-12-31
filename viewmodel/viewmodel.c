#include <raylib.h>
#include <raymath.h>
#include <string.h>
#include <viewmodel/viewmodel.h>

#define MAX_NODES     16
#define MAX_ANIMS      8
#define MAX_CHANNELS  12

// Where the gun sits on screen. The model was made for a camera looking down +z,
// so it gets turned 180 degrees. These shift it afterwards.
#define VM_X         0.00f
#define VM_Y         0.00f
#define VM_Z         0.00f
#define VM_SCALE     1.00f
#define VM_AIM_YAW   -5.0f   // turns the barrel toward the center of the screen (bigger = more)

// The gun swings around this point (about where the grip is), so it turns in place
#define VM_PIVOT_X   0.12f
#define VM_PIVOT_Y  -0.15f
#define VM_PIVOT_Z  -0.45f

typedef struct {
    int        parent;      // -1 for the top node
    Vector3    t;           // resting position, relative to the parent
    Quaternion r;           // resting rotation
    int        mesh;        // -1 if this node has no mesh
} VmNode;

typedef struct {
    int    node;
    int    path;            // 0 = translation, 1 = rotation
    int    keyCount;
    float *times;
    float *values;          // 3 floats per key for translation, 4 for rotation
} VmChannel;

typedef struct {
    char      name[16];
    float     duration;
    int       channelCount;
    VmChannel channels[MAX_CHANNELS];
} VmAnim;

static VmNode   nodes[MAX_NODES];
static int      nodeCount;
static Mesh     meshes[MAX_NODES];
static int      meshCount;
static VmAnim   anims[MAX_ANIMS];
static int      animCount;
static Texture2D atlas;
static Material  material;
static bool      ready;

// What is playing right now
static int   current = -1;
static float currentTime;
static bool  currentLoops;

// ---------- Reading the .pack file ----------

typedef struct { 
    const unsigned char *p; 
    int left; 
    bool ok; 
} Reader;

static void Take(Reader *r, void *dst, int n)
{
    if (!r->ok || n < 0 || n > r->left) { r->ok = false; return; }
    memcpy(dst, r->p, n);
    r->p += n;
    r->left -= n;
}

static int TakeInt(Reader *r)
{
    int v = 0;
    Take(r, &v, sizeof v);
    return v;
}

// Allocates with raylib's allocator so UnloadMesh can free it
static void *TakeArray(Reader *r, int bytes)
{
    void *a = MemAlloc(bytes);
    Take(r, a, bytes);
    return a;
}

static bool LoadNodes(Reader *r)
{
    nodeCount = TakeInt(r);
    if (nodeCount < 0 || nodeCount > MAX_NODES) return false;

    for (int i = 0; i < nodeCount; i++) {
        float f[7];
        nodes[i].parent = TakeInt(r);
        Take(r, f, sizeof f);
        nodes[i].mesh = TakeInt(r);
        nodes[i].t = (Vector3){ f[0], f[1], f[2] };
        nodes[i].r = (Quaternion){ f[3], f[4], f[5], f[6] };
    }
    return r->ok;
}

static bool LoadMeshes(Reader *r)
{
    meshCount = TakeInt(r);
    if (meshCount < 0 || meshCount > MAX_NODES) return false;

    for (int i = 0; i < meshCount; i++) {
        Mesh m = { 0 };
        m.vertexCount   = TakeInt(r);
        int indexCount  = TakeInt(r);
        if (!r->ok || m.vertexCount <= 0 || indexCount <= 0) return false;

        m.triangleCount = indexCount / 3;
        m.vertices  = TakeArray(r, m.vertexCount * 3 * sizeof(float));
        m.texcoords = TakeArray(r, m.vertexCount * 2 * sizeof(float));
        m.normals   = TakeArray(r, m.vertexCount * 3 * sizeof(float));
        m.colors    = TakeArray(r, m.vertexCount * 4);
        m.indices   = TakeArray(r, indexCount * sizeof(unsigned short));
        if (!r->ok) return false;

        UploadMesh(&m, false);
        meshes[i] = m;
    }
    return true;
}

static bool LoadAnims(Reader *r)
{
    animCount = TakeInt(r);
    if (animCount < 0 || animCount > MAX_ANIMS) return false;

    for (int i = 0; i < animCount; i++) {
        VmAnim *a = &anims[i];
        Take(r, a->name, 16);
        a->name[15] = '\0';
        Take(r, &a->duration, sizeof(float));
        a->channelCount = TakeInt(r);
        if (a->channelCount < 0 || a->channelCount > MAX_CHANNELS) return false;

        for (int c = 0; c < a->channelCount; c++) {
            VmChannel *ch = &a->channels[c];
            ch->node     = TakeInt(r);
            ch->path     = TakeInt(r);
            ch->keyCount = TakeInt(r);
            if (!r->ok || ch->keyCount <= 0 || ch->node < 0 || ch->node >= nodeCount) return false;

            int width  = (ch->path == 0) ? 3 : 4;
            ch->times  = TakeArray(r, ch->keyCount * sizeof(float));
            ch->values = TakeArray(r, ch->keyCount * width * sizeof(float));
        }
    }
    return r->ok;
}

bool InitViewmodel(const char *packPath, const char *texturePath)
{
    int size = 0;
    unsigned char *data = LoadFileData(packPath, &size);
    if (data == NULL || size < 8 || memcmp(data, "VMP1", 4) != 0) {
        TraceLog(LOG_WARNING, "VIEWMODEL: could not read %s", packPath);
        if (data) UnloadFileData(data);
        return false;
    }

    Reader r = { data + 4, size - 4, true };
    bool good = LoadNodes(&r) && LoadMeshes(&r) && LoadAnims(&r);
    UnloadFileData(data);
    if (!good) {
        TraceLog(LOG_WARNING, "VIEWMODEL: %s is damaged or the wrong version", packPath);
        return false;
    }

    atlas = LoadTexture(texturePath);
    if (atlas.id == 0) {
        TraceLog(LOG_WARNING, "VIEWMODEL: could not load texture %s", texturePath);
        return false;
    }
    SetTextureFilter(atlas, TEXTURE_FILTER_POINT);   // crisp pixels, like the original look

    material = LoadMaterialDefault();
    material.maps[MATERIAL_MAP_DIFFUSE].texture = atlas;

    ready = true;
    TraceLog(LOG_INFO, "VIEWMODEL: loaded %d parts, %d animations", meshCount, animCount);
    return true;
}

bool ViewmodelReady(void) { return ready; }

// ---------- Playing animations ----------

static int FindAnim(const char *name)
{
    for (int i = 0; i < animCount; i++)
        if (strcmp(anims[i].name, name) == 0) return i;
    return -1;
}

static void Play(const char *name, bool loops)
{
    int a = FindAnim(name);
    if (a < 0) return;

    current      = a;
    currentTime  = 0.0f;
    currentLoops = loops;
}

void ViewmodelEquip(void)
{
    if (!ready) return;
    Play("draw", false);
}
static bool fired;   // a shot nobody has asked about yet

bool ViewmodelFired()
{
    bool result = fired;
    fired = false;
    return result;
}

void UpdateViewmodel(float dt)
{
    if (!ready) return;
    if (current < 0) Play("idle", true);
    if (current < 0) return;

    currentTime += dt;
    float duration = anims[current].duration;

    if (currentLoops) {
        if (duration > 0.0f) currentTime = fmodf(currentTime, duration);
    } else if (currentTime >= duration) {
        Play("idle", true);   // the one-shot animation finished
    }

    // Only start something new when nothing is playing except idle
    if (currentLoops) {
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) { Play("fire", false); fired = true; }
        else if (IsKeyPressed(KEY_R))                Play("reload", false);
        else if (IsKeyPressed(KEY_F))                Play("inspect", false);
    }
}

// Value of one channel at a time, with the resting value as the fallback
static void SampleChannel(const VmChannel *ch, float time, float *out)
{
    int width = (ch->path == 0) ? 3 : 4;
    int k = 0;

    if (time <= ch->times[0]) {
        memcpy(out, ch->values, width * sizeof(float));
        return;
    }
    if (time >= ch->times[ch->keyCount - 1]) {
        memcpy(out, ch->values + (ch->keyCount - 1) * width, width * sizeof(float));
        return;
    }

    while (k + 1 < ch->keyCount && ch->times[k + 1] < time) k++;

    float t0 = ch->times[k], t1 = ch->times[k + 1];
    float f  = (t1 > t0) ? (time - t0) / (t1 - t0) : 0.0f;
    const float *a = ch->values + k * width;
    const float *b = ch->values + (k + 1) * width;

    if (ch->path == 0) {
        for (int i = 0; i < 3; i++) out[i] = a[i] + (b[i] - a[i]) * f;
    } else {
        Quaternion q = QuaternionSlerp((Quaternion){ a[0], a[1], a[2], a[3] },
                                       (Quaternion){ b[0], b[1], b[2], b[3] }, f);
        out[0] = q.x; out[1] = q.y; out[2] = q.z; out[3] = q.w;
    }
}

// Where a node is relative to the gun's origin: its own move and turn, then its parent's
static Matrix NodeMatrix(int i, const Vector3 *t, const Quaternion *r)
{
    Matrix local = MatrixMultiply(QuaternionToMatrix(r[i]), MatrixTranslate(t[i].x, t[i].y, t[i].z));
    if (nodes[i].parent < 0) return local;
    return MatrixMultiply(local, NodeMatrix(nodes[i].parent, t, r));
}

void DrawViewmodel(void)
{
    if (!ready) return;

    // Start from the resting pose, then overwrite what the current animation moves
    Vector3    t[MAX_NODES];
    Quaternion r[MAX_NODES];
    for (int i = 0; i < nodeCount; i++) { t[i] = nodes[i].t; r[i] = nodes[i].r; }

    if (current >= 0) {
        const VmAnim *a = &anims[current];
        for (int c = 0; c < a->channelCount; c++) {
            float v[4];
            SampleChannel(&a->channels[c], currentTime, v);
            int n = a->channels[c].node;
            if (a->channels[c].path == 0) t[n] = (Vector3){ v[0], v[1], v[2] };
            else                          r[n] = QuaternionNormalize((Quaternion){ v[0], v[1], v[2], v[3] });
        }
    }

    Matrix toView = MatrixMultiply(MatrixMultiply(MatrixRotateY(PI), MatrixScale(VM_SCALE, VM_SCALE, VM_SCALE)),
                                   MatrixTranslate(VM_X, VM_Y, VM_Z));

    // Turn the whole gun toward the center, around the pivot point
    Matrix aim = MatrixMultiply(MatrixMultiply(MatrixTranslate(-VM_PIVOT_X, -VM_PIVOT_Y, -VM_PIVOT_Z),
                                               MatrixRotateY(VM_AIM_YAW * DEG2RAD)),
                                MatrixTranslate(VM_PIVOT_X, VM_PIVOT_Y, VM_PIVOT_Z));
    toView = MatrixMultiply(toView, aim);

    for (int i = 0; i < nodeCount; i++) {
        if (nodes[i].mesh < 0 || nodes[i].mesh >= meshCount) continue;
        Matrix m = MatrixMultiply(NodeMatrix(i, t, r), toView);
        DrawMesh(meshes[nodes[i].mesh], material, m);
    }
}

void UnloadViewmodel(void)
{
    if (!ready) return;

    for (int i = 0; i < meshCount; i++) UnloadMesh(meshes[i]);
    for (int i = 0; i < animCount; i++)
        for (int c = 0; c < anims[i].channelCount; c++) {
            MemFree(anims[i].channels[c].times);
            MemFree(anims[i].channels[c].values);
        }

    material.maps[MATERIAL_MAP_DIFFUSE].texture = (Texture2D){ 0 };   // the texture is unloaded below
    UnloadMaterial(material);
    UnloadTexture(atlas);

    ready = false;
    current = -1;
}