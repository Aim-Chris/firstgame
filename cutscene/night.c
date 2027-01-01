#include <raylib.h>
#include <raymath.h>
#include <rlgl.h>
#include <cutscene/night.h>

#define SHINING_ALPHA 250     // models with this alpha are lit windows and bulbs, they shine by themselves

Shader nightShader;
static int lampLoc, lampColorLoc, lampCountLoc, cameraLoc, fogLoc, densityLoc, ambientLoc;
static int headPosLoc, headDirLoc, headPowerLoc, shineLoc, roundLoc;
static Texture2D glowTexture;

static const char *NIGHT_VS =
    "#version 330\n"
    "in vec3 vertexPosition;\n"
    "in vec2 vertexTexCoord;\n"
    "in vec3 vertexNormal;\n"
    "uniform mat4 mvp;\n"
    "uniform mat4 matModel;\n"
    "out vec2 uv;\n"
    "out vec3 wpos;\n"
    "out vec3 normal;\n"
    "void main() {\n"
    "    uv = vertexTexCoord;\n"
    "    wpos = vec3(matModel * vec4(vertexPosition, 1.0));\n"
    "    normal = mat3(matModel) * vertexNormal;\n"
    "    gl_Position = mvp * vec4(vertexPosition, 1.0);\n"
    "}\n";

static const char *NIGHT_FS =
    "#version 330\n"
    "in vec2 uv;\n"
    "in vec3 wpos;\n"
    "in vec3 normal;\n"
    "uniform sampler2D texture0;\n"
    "uniform vec4 colDiffuse;\n"
    "uniform vec3 camPos;\n"
    "uniform vec3 fogColor;\n"
    "uniform float fogDensity;\n"
    "uniform vec3 ambient;\n"
    "uniform vec4 lamps[8];\n"            // xyz = place, w = range
    "uniform vec3 lampColors[8];\n"
    "uniform int lampCount;\n"
    "uniform vec3 headPos;\n"
    "uniform vec3 headDir;\n"
    "uniform float headPower;\n"
    "uniform float shine;\n"
    "uniform float roundShape;\n"
    "out vec4 finalColor;\n"
    "void main() {\n"
    "    vec4 c = texture(texture0, uv) * colDiffuse;\n"
    "    if (c.a < 0.1) discard;\n"
    "    if (colDiffuse.a > 0.9 && c.a < 0.5) discard;\n"      // the holes between the leaves
    "    vec3 n = normalize(cross(dFdx(wpos), dFdy(wpos)));\n"  // the side you see always points at the camera
    "    if (dot(n, camPos - wpos) < 0.0) n = -n;\n"
    "    if (roundShape > 0.5) n = normalize(normal);\n"            // people are round, without visible polygons
    "    vec3 light = ambient * (0.75 + 0.25 * n.y);\n"
    "    for (int i = 0; i < lampCount; i++) {\n"
    "        vec3 to = lamps[i].xyz - wpos;\n"
    "        float d = length(to);\n"
    "        float fade = clamp(1.0 - d / lamps[i].w, 0.0, 1.0);\n"
    "        light += lampColors[i] * fade * fade * clamp(dot(n, to / d) * 0.8 + 0.2, 0.0, 1.0);\n"
    "    }\n"
    "    vec3 from = wpos - headPos;\n"
    "    float hd = length(from);\n"
    "    float cone = smoothstep(0.80, 0.97, dot(from / max(hd, 0.01), headDir));\n"
    "    light += vec3(1.0, 0.93, 0.75) * headPower * cone * clamp(1.0 - hd / 60.0, 0.0, 1.0)\n"
    "             * clamp(dot(n, -from / max(hd, 0.01)) * 0.6 + 0.4, 0.0, 1.0);\n"
    "    c.rgb *= mix(light, vec3(1.25, 1.0, 0.65), shine);\n"
    "    float f = 1.0 - exp(-pow(distance(wpos, camPos) * fogDensity, 2.0));\n"
    "    finalColor = vec4(mix(c.rgb, fogColor, f), c.a);\n"
    "}\n";

// ---------- Loading ----------

void LoadNight()
{
    nightShader  = LoadShaderFromMemory(NIGHT_VS, NIGHT_FS);
    lampLoc      = GetShaderLocation(nightShader, "lamps");
    lampColorLoc = GetShaderLocation(nightShader, "lampColors");
    lampCountLoc = GetShaderLocation(nightShader, "lampCount");
    cameraLoc    = GetShaderLocation(nightShader, "camPos");
    fogLoc       = GetShaderLocation(nightShader, "fogColor");
    densityLoc   = GetShaderLocation(nightShader, "fogDensity");
    ambientLoc   = GetShaderLocation(nightShader, "ambient");
    headPosLoc   = GetShaderLocation(nightShader, "headPos");
    headDirLoc   = GetShaderLocation(nightShader, "headDir");
    headPowerLoc = GetShaderLocation(nightShader, "headPower");
    shineLoc     = GetShaderLocation(nightShader, "shine");
    roundLoc     = GetShaderLocation(nightShader, "roundShape");

    Image glow  = GenImageGradientRadial(64, 64, 0.0f, WHITE, BLANK);
    glowTexture = LoadTextureFromImage(glow);
    UnloadImage(glow);
}

void UnloadNight()
{
    UnloadShader(nightShader);
    UnloadTexture(glowTexture);
}

void UseNight(Model *model)
{
    for (int i = 0; i < model->materialCount; i++) model->materials[i].shader = nightShader;
}

// ---------- Light ----------

void SetNight(Vector3 camera, Color fog, float density, Vector3 ambient)
{
    Vector3 color = { fog.r / 255.0f, fog.g / 255.0f, fog.b / 255.0f };
    SetShaderValue(nightShader, cameraLoc, &camera, SHADER_UNIFORM_VEC3);
    SetShaderValue(nightShader, fogLoc, &color, SHADER_UNIFORM_VEC3);
    SetShaderValue(nightShader, densityLoc, &density, SHADER_UNIFORM_FLOAT);
    SetShaderValue(nightShader, ambientLoc, &ambient, SHADER_UNIFORM_VEC3);
}

void SetLamps(const Lamp *lamps, int count)
{
    Vector4 places[NIGHT_LAMPS] = { 0 };
    Vector3 colors[NIGHT_LAMPS] = { 0 };
    if (count > NIGHT_LAMPS) count = NIGHT_LAMPS;
    for (int i = 0; i < count; i++) {
        places[i] = (Vector4){ lamps[i].pos.x, lamps[i].pos.y, lamps[i].pos.z, lamps[i].range };
        colors[i] = lamps[i].color;
    }
    SetShaderValueV(nightShader, lampLoc, places, SHADER_UNIFORM_VEC4, NIGHT_LAMPS);
    SetShaderValueV(nightShader, lampColorLoc, colors, SHADER_UNIFORM_VEC3, NIGHT_LAMPS);
    SetShaderValue(nightShader, lampCountLoc, &count, SHADER_UNIFORM_INT);
}

void SetHeadlights(Vector3 pos, Vector3 dir, float power)
{
    dir = Vector3Normalize(dir);
    SetShaderValue(nightShader, headPosLoc, &pos, SHADER_UNIFORM_VEC3);
    SetShaderValue(nightShader, headDirLoc, &dir, SHADER_UNIFORM_VEC3);
    SetShaderValue(nightShader, headPowerLoc, &power, SHADER_UNIFORM_FLOAT);
}

void SetRound(bool on)
{
    float value = on ? 1.0f : 0.0f;
    SetShaderValue(nightShader, roundLoc, &value, SHADER_UNIFORM_FLOAT);
}

// ---------- Drawing ----------

void DrawNightModel(Model model)
{
    for (int pass = 0; pass < 2; pass++) {
        for (int i = 0; i < model.meshCount; i++) {
            Material material = model.materials[model.meshMaterial[i]];
            int  alpha = material.maps[MATERIAL_MAP_DIFFUSE].color.a;
            bool glass = alpha < 200;
            if (glass != (pass == 1)) continue;

            float shine = (!glass && alpha < 255 && alpha > SHINING_ALPHA - 4) ? 1.0f : 0.0f;
            SetShaderValue(nightShader, shineLoc, &shine, SHADER_UNIFORM_FLOAT);
            DrawMesh(model.meshes[i], material, model.transform);
        }
    }
    float off = 0.0f;
    SetShaderValue(nightShader, shineLoc, &off, SHADER_UNIFORM_FLOAT);
}

void DrawGlow(Camera3D camera, Vector3 pos, float size, Color color)
{
    BeginBlendMode(BLEND_ADDITIVE);
    rlDisableDepthMask();
    DrawBillboard(camera, glowTexture, pos, size, color);
    EndBlendMode();
    rlEnableDepthMask();
}