#include <raylib.h>
#include <raymath.h>
#include <stdlib.h>
#include <string.h>
#include <world/collision.h>

#define CELL_SIZE    2.0f     // the world is cut into squares, so only close triangles are checked
#define WALKABLE     0.6f     // floors can be this steep: 1 = only flat, 0 = straight walls too
#define MAX_PUSHES   6
#define SQUEEZE      0.7f     // how thin you get when you are stuck in a gap
#define DEBUG_RANGE  14.0f

// You walk through parts with these materials
static const char *SOFT[] = { "leaves", "leaf", "needles", "grass", "wire", "net" };
#define SOFT_COUNT ((int)(sizeof(SOFT) / sizeof(SOFT[0])))

typedef struct {
    Vector3 v[3];
    Vector3 normal;
} Triangle;

static Triangle *triangles;
static int       triangleCount, triangleRoom;

// The grid: cellStart[c] to cellStart[c + 1] are the places in cellItems that belong to cell c
static int  *cellStart, *cellItems;
static int   gridW, gridH;
static float gridX, gridZ;
static bool  gridReady;

// ---------- Which materials are soft ----------

// "PineNeedles.003" is soft because it contains "needles", but "Cabinet" isn't: "net" must start a word
bool IsSoftName(const char *name)
{
    for (int i = 0; i < SOFT_COUNT; i++) {
        size_t n = strlen(SOFT[i]);
        for (const char *p = name; *p; p++) {
            bool wordStart = p == name || !((p[-1] >= 'a' && p[-1] <= 'z') || (p[-1] >= 'A' && p[-1] <= 'Z')) ||
                             (p[0] >= 'A' && p[0] <= 'Z');
            size_t k = 0;
            while (k < n && p[k] && TextToLower(TextSubtext(p, (int)k, 1))[0] == SOFT[i][k]) k++;
            if (wordStart && k == n) return true;
        }
    }
    return false;
}

// raylib doesn't keep the material names, so they are read from the text part of the glb.
// soft[i] is for material i of the file.
int ReadSoftMaterials(const char *path, bool *soft, int max)
{
    int size = 0, count = 0;
    unsigned char *file = LoadFileData(path, &size);
    if (!file || size < 20) return 0;

    int length = *(int *)(file + 12);
    if (length > size - 20) length = size - 20;
    char *json = MemAlloc(length + 1);
    memcpy(json, file + 20, length);
    UnloadFileData(file);

    char *p = strstr(json, "\"materials\":[");
    if (p) {
        int depth = 0;
        char name[64] = "";
        for (p += strlen("\"materials\":["); *p && !(depth == 0 && *p == ']'); p++) {
            if (*p == '{') { if (depth++ == 0) name[0] = '\0'; }
            else if (*p == '[') depth++;
            else if (*p == ']') depth--;
            else if (*p == '}') {
                if (--depth == 0 && count < max) soft[count++] = IsSoftName(name);
            } else if (*p == '"') {
                bool isName = depth == 1 && strncmp(p, "\"name\":\"", 8) == 0;
                if (isName) p += 7;
                const char *text = p + 1;
                for (p++; *p && *p != '"'; p++) if (*p == '\\' && p[1]) p++;
                int n = (int)(p - text);
                if (isName) TextCopy(name, TextSubtext(text, 0, n < 63 ? n : 63));
                if (!*p) break;
            }
        }
    }
    MemFree(json);
    return count;
}

// ---------- Building the world ----------

void ClearCollision()
{
    MemFree(triangles);
    MemFree(cellStart);
    MemFree(cellItems);
    triangles = NULL;
    cellStart = cellItems = NULL;
    triangleCount = triangleRoom = 0;
    gridReady = false;
}

void AddTriangle(Vector3 a, Vector3 b, Vector3 c)
{
    if (a.y <= 0.01f && b.y <= 0.01f && c.y <= 0.01f) return;   // under the floor, which is always at 0

    Vector3 normal = Vector3CrossProduct(Vector3Subtract(b, a), Vector3Subtract(c, a));
    float   area   = Vector3Length(normal);
    if (area < 1e-6f) return;

    if (triangleCount == triangleRoom) {
        triangleRoom = triangleRoom ? triangleRoom * 2 : 4096;
        triangles = MemRealloc(triangles, triangleRoom * sizeof(Triangle));
    }
    triangles[triangleCount++] = (Triangle){ { a, b, c }, Vector3Scale(normal, 1.0f / area) };
}

// Same transform DrawModelEx applies, so it lines up with what you see
Matrix ModelWorldMatrix(Model model, Vector3 pos, float yaw, float scale)
{
    Matrix m = MatrixMultiply(model.transform, MatrixScale(scale, scale, scale));
    m = MatrixMultiply(m, MatrixRotate((Vector3){ 0, 1, 0 }, yaw * DEG2RAD));
    return MatrixMultiply(m, MatrixTranslate(pos.x, pos.y, pos.z));
}

// Use the same pos, yaw and scale you draw the model with
void AddModelCollision(const char *path, Model model, Vector3 pos, float yaw, float scale)
{
    bool soft[256] = { 0 };
    int  materials = ReadSoftMaterials(path, soft, 256);
    int  before    = triangleCount;
    Matrix world   = ModelWorldMatrix(model, pos, yaw, scale);

    for (int m = 0; m < model.meshCount; m++) {
        Mesh *mesh = &model.meshes[m];
        int material = model.meshMaterial[m] - 1;    // raylib puts its own material in front
        if (material >= 0 && material < materials && soft[material]) continue;

        for (int t = 0; t < mesh->triangleCount; t++) {
            Vector3 v[3];
            for (int k = 0; k < 3; k++) {
                int i = mesh->indices ? mesh->indices[t * 3 + k] : t * 3 + k;
                v[k] = Vector3Transform((Vector3){ mesh->vertices[i * 3], mesh->vertices[i * 3 + 1],
                                                   mesh->vertices[i * 3 + 2] }, world);
            }
            AddTriangle(v[0], v[1], v[2]);
        }
    }
    gridReady = false;
    TraceLog(LOG_INFO, "COLLISION: %s, %d triangles", GetFileName(path), triangleCount - before);
}

// ---------- The grid ----------

int CellX(float x) { return (int)Clamp(floorf((x - gridX) / CELL_SIZE), 0, gridW - 1); }
int CellZ(float z) { return (int)Clamp(floorf((z - gridZ) / CELL_SIZE), 0, gridH - 1); }

// Goes over every cell each triangle touches. First only to count, then to fill.
void SortIntoCells(bool fill, int *next)
{
    for (int i = 0; i < triangleCount; i++) {
        Vector3 *v = triangles[i].v;
        int x0 = CellX(fminf(v[0].x, fminf(v[1].x, v[2].x))), x1 = CellX(fmaxf(v[0].x, fmaxf(v[1].x, v[2].x)));
        int z0 = CellZ(fminf(v[0].z, fminf(v[1].z, v[2].z))), z1 = CellZ(fmaxf(v[0].z, fmaxf(v[1].z, v[2].z)));
        for (int z = z0; z <= z1; z++) {
            for (int x = x0; x <= x1; x++) {
                if (fill) cellItems[next[z * gridW + x]++] = i;
                else      cellStart[z * gridW + x + 1]++;
            }
        }
    }
}

void BuildGrid()
{
    gridReady = true;
    MemFree(cellStart);
    MemFree(cellItems);
    cellStart = cellItems = NULL;
    if (triangleCount == 0) return;

    Vector3 lo = triangles[0].v[0], hi = lo;
    for (int i = 0; i < triangleCount; i++)
        for (int k = 0; k < 3; k++) {
            lo = Vector3Min(lo, triangles[i].v[k]);
            hi = Vector3Max(hi, triangles[i].v[k]);
        }
    gridX = lo.x;
    gridZ = lo.z;
    gridW = (int)((hi.x - lo.x) / CELL_SIZE) + 1;
    gridH = (int)((hi.z - lo.z) / CELL_SIZE) + 1;

    int cells = gridW * gridH;
    cellStart = MemAlloc((cells + 1) * sizeof(int));     // MemAlloc starts at 0
    SortIntoCells(false, NULL);
    for (int c = 0; c < cells; c++) cellStart[c + 1] += cellStart[c];

    int *next = MemAlloc(cells * sizeof(int));
    memcpy(next, cellStart, cells * sizeof(int));
    cellItems = MemAlloc((cellStart[cells] + 1) * sizeof(int));
    SortIntoCells(true, next);
    MemFree(next);
    TraceLog(LOG_INFO, "COLLISION: %d triangles in %d x %d cells", triangleCount, gridW, gridH);
}

typedef struct { int x0, x1, z0, z1; } Cells;

// The cells around a spot, or an empty range outside the grid
Cells CellsAround(float x, float z, float radius)
{
    if (!gridReady) BuildGrid();
    bool outside = triangleCount == 0 || x + radius < gridX || z + radius < gridZ ||
                   x - radius > gridX + gridW * CELL_SIZE || z - radius > gridZ + gridH * CELL_SIZE;
    if (outside) return (Cells){ 0, -1, 0, -1 };
    return (Cells){ CellX(x - radius), CellX(x + radius), CellZ(z - radius), CellZ(z + radius) };
}

// ---------- Floors ----------

// Height of the triangle right above or below a spot. False if the spot is outside it.
bool HeightOnTriangle(const Triangle *t, float x, float z, float *y)
{
    Vector3 a = t->v[0], b = t->v[1], c = t->v[2];
    float d = (b.z - c.z) * (a.x - c.x) + (c.x - b.x) * (a.z - c.z);
    if (fabsf(d) < 1e-9f) return false;

    float u = ((b.z - c.z) * (x - c.x) + (c.x - b.x) * (z - c.z)) / d;
    float v = ((c.z - a.z) * (x - c.x) + (a.x - c.x) * (z - c.z)) / d;
    float w = 1.0f - u - v;
    if (u < -0.001f || v < -0.001f || w < -0.001f) return false;

    *y = u * a.y + v * b.y + w * c.y;
    return true;
}

float GroundAt(float x, float z, float highest)
{
    float best = 0.0f;
    Cells c = CellsAround(x, z, 0.0f);
    for (int cz = c.z0; cz <= c.z1; cz++) {
        for (int cx = c.x0; cx <= c.x1; cx++) {
            int cell = cz * gridW + cx;
            for (int i = cellStart[cell]; i < cellStart[cell + 1]; i++) {
                const Triangle *t = &triangles[cellItems[i]];
                float y;
                if (fabsf(t->normal.y) < WALKABLE || !HeightOnTriangle(t, x, z, &y)) continue;
                if (y > best && y <= highest) best = y;
            }
        }
    }
    return best;
}

// ---------- Walls ----------

// Keeps only the part of the shape above (side = 1) or below (side = -1) a height
int CutShape(const Vector3 *in, int count, float height, float side, Vector3 *out)
{
    int n = 0;
    for (int i = 0; i < count; i++) {
        Vector3 a = in[i], b = in[(i + 1) % count];
        float da = (a.y - height) * side, db = (b.y - height) * side;
        if (da >= 0.0f) out[n++] = a;
        if ((da >= 0.0f) != (db >= 0.0f)) out[n++] = Vector3Lerp(a, b, da / (da - db));
    }
    return n;
}

// Closest distance from a spot to the shape, seen from above
float DistanceToShape(const Vector3 *s, int count, Vector2 p, Vector2 *closest)
{
    float best = 1e9f;
    bool  left = false, right = false;
    for (int i = 0; i < count; i++) {
        Vector2 a = { s[i].x, s[i].z }, b = { s[(i + 1) % count].x, s[(i + 1) % count].z };
        Vector2 ab = Vector2Subtract(b, a), ap = Vector2Subtract(p, a);
        float len = Vector2LengthSqr(ab);
        float t   = len > 1e-9f ? Clamp(Vector2DotProduct(ap, ab) / len, 0.0f, 1.0f) : 0.0f;
        Vector2 q = Vector2Add(a, Vector2Scale(ab, t));
        float   d = Vector2Distance(p, q);
        if (d < best) { best = d; *closest = q; }

        float side = ab.x * ap.y - ab.y * ap.x;
        if (side > 1e-6f) left = true;
        if (side < -1e-6f) right = true;
    }
    if (left != right) best = -best;      // the spot is right under or over the shape
    return best;
}

// Finds what the body is deepest inside of, and the push that gets it out
bool FindHit(Vector3 pos, float radius, float height, Vector2 *push)
{
    float low = pos.y + STEP_HEIGHT, high = pos.y + height, deepest = 0.0f;
    Vector2 p = { pos.x, pos.z };

    Cells c = CellsAround(pos.x, pos.z, radius);
    for (int cz = c.z0; cz <= c.z1; cz++) {
        for (int cx = c.x0; cx <= c.x1; cx++) {
            int cell = cz * gridW + cx;
            for (int i = cellStart[cell]; i < cellStart[cell + 1]; i++) {
                const Triangle *t = &triangles[cellItems[i]];
                if (t->v[0].y < low  && t->v[1].y < low  && t->v[2].y < low)  continue;
                if (t->v[0].y > high && t->v[1].y > high && t->v[2].y > high) continue;

                Vector3 above[8], part[8];
                int n = CutShape(t->v, 3, low, 1.0f, above);
                n = CutShape(above, n, high, -1.0f, part);
                if (n < 2) continue;

                Vector2 q;
                float d     = DistanceToShape(part, n, p, &q);
                float depth = radius - d;
                if (depth <= 0.0001f || depth <= deepest) continue;

                Vector2 out = d < 0.0f ? Vector2Subtract(q, p) : Vector2Subtract(p, q);
                if (fabsf(d) < 0.0001f) out = (Vector2){ t->normal.x, t->normal.z };
                deepest = depth;
                *push   = Vector2Scale(Vector2Normalize(out), depth + 0.0005f);
            }
        }
    }
    return deepest > 0.0f;
}

bool BodyHits(Vector3 pos, float radius, float height)
{
    Vector2 push;
    return FindHit(pos, radius, height, &push);
}

// Pushes the body out of walls. False when there is no room at all.
bool PushOut(Vector3 *pos, float radius, float height, bool *touched)
{
    Vector2 push;
    for (int i = 0; i < MAX_PUSHES; i++) {
        if (!FindHit(*pos, radius, height, &push)) return true;
        *touched = true;
        pos->x += push.x;
        pos->z += push.y;
    }
    return !FindHit(*pos, radius, height, &push);
}

// ---------- Moving ----------

// Tries one small move. False when there is no room for a body this wide.
bool TryMove(Vector3 *pos, float dx, float dz, float radius, float height, bool onGround, bool *touched)
{
    Vector3 next = { pos->x + dx, pos->y, pos->z + dz };
    if (!PushOut(&next, radius, height, touched)) return false;

    if (onGround) {
        float ground = GroundAt(next.x, next.z, next.y + STEP_HEIGHT);
        if (ground >= next.y - STEP_HEIGHT) next.y = ground;      // up or down one stair
        if (!PushOut(&next, radius, height, touched)) return false;
    }

    // A push that throws you far away would put you behind a wall
    if (Vector2Distance((Vector2){ next.x, next.z }, (Vector2){ pos->x, pos->z }) > radius) return false;

    *pos = next;
    return true;
}

bool MoveBody(Vector3 *pos, float dx, float dz, float radius, float height, bool onGround)
{
    // Small steps, so nothing is skipped when you're fast or the game is slow
    float length = sqrtf(dx * dx + dz * dz);
    int   steps  = (int)ceilf(length / (radius * 0.5f));
    bool  touched = false;

    for (int i = 0; i < steps; i++) {
        float x = dx / steps, z = dz / steps;
        if (TryMove(pos, x, z, radius, height, onGround, &touched)) continue;

        touched = true;
        if (!BodyHits(*pos, radius, height)) break;       // a wall: stay where you are

        // Already stuck in a tight gap: squeeze out of it
        if (TryMove(pos, x, z, radius * SQUEEZE, height, onGround, &touched)) continue;
        if (!BodyHits(*pos, radius * SQUEEZE, height)) break;
        pos->x += x;       // deep inside something, like after flying in dev mode: just walk out
        pos->z += z;
    }
    return touched;
}

// ---------- Bullets ----------

float RayHitsWorld(Ray ray, float range)
{
    float best = range;
    if (ray.direction.y < 0.0f) best = fminf(best, -ray.position.y / ray.direction.y);   // the floor

    // Walks from cell to cell along the ray
    for (float d = 0.0f; d < best + CELL_SIZE; d += CELL_SIZE * 0.5f) {
        Vector3 p = Vector3Add(ray.position, Vector3Scale(ray.direction, d));
        Cells c = CellsAround(p.x, p.z, CELL_SIZE * 0.25f);
        for (int cz = c.z0; cz <= c.z1; cz++) {
            for (int cx = c.x0; cx <= c.x1; cx++) {
                int cell = cz * gridW + cx;
                for (int i = cellStart[cell]; i < cellStart[cell + 1]; i++) {
                    const Vector3 *v = triangles[cellItems[i]].v;
                    RayCollision hit = GetRayCollisionTriangle(ray, v[0], v[1], v[2]);
                    if (!hit.hit) hit = GetRayCollisionTriangle(ray, v[0], v[2], v[1]);
                    if (hit.hit && hit.distance < best) best = hit.distance;
                }
            }
        }
    }
    return best;
}

// ---------- Debug view (G key) ----------

// Everything solid around you: green = you can stand on it, red = wall
void DrawCollision(Vector3 center)
{
    Cells c = CellsAround(center.x, center.z, DEBUG_RANGE);
    for (int cz = c.z0; cz <= c.z1; cz++) {
        for (int cx = c.x0; cx <= c.x1; cx++) {
            int cell = cz * gridW + cx;
            for (int i = cellStart[cell]; i < cellStart[cell + 1]; i++) {
                const Triangle *t = &triangles[cellItems[i]];
                Color color = fabsf(t->normal.y) >= WALKABLE ? GREEN : RED;
                for (int k = 0; k < 3; k++) DrawLine3D(t->v[k], t->v[(k + 1) % 3], color);
            }
        }
    }
}