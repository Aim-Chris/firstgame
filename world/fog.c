#include <raylib.h>
#include <raymath.h>
#include <world/world.h>

#define FOG_DENSITY 0.03f

Shader fogShader;
int    camPosLoc;
int    fogColorLoc;
int    fogDensityLoc;
int    saturationLoc;
Color  startColor;       // the color given to InitFog

static const char *FOG_VS =
    "#version 330\n"
    "in vec3 vertexPosition;\n"
    "in vec2 vertexTexCoord;\n"
    "in vec4 vertexColor;\n"
    "uniform mat4 mvp;\n"
    "uniform mat4 matModel;\n"
    "out vec2 uv;\n"
    "out vec4 col;\n"
    "out vec3 wpos;\n"
    "void main() {\n"
    "    uv = vertexTexCoord;\n"
    "    col = vertexColor;\n"
    "    wpos = vec3(matModel * vec4(vertexPosition, 1.0));\n"
    "    gl_Position = mvp * vec4(vertexPosition, 1.0);\n"
    "}\n";

static const char *FOG_FS =
    "#version 330\n"
    "in vec2 uv;\n"
    "in vec4 col;\n"
    "in vec3 wpos;\n"
    "uniform sampler2D texture0;\n"
    "uniform vec4 colDiffuse;\n"
    "uniform vec3 camPos;\n"
    "uniform vec3 fogColor;\n"
    "uniform float fogDensity;\n"
    "uniform float saturation;\n"
    "out vec4 finalColor;\n"
    "void main() {\n"
    "    vec4 c = texture(texture0, uv) * colDiffuse * col;\n"
    "    float grey = dot(c.rgb, vec3(0.299, 0.587, 0.114));\n"
    "    c.rgb = clamp(mix(vec3(grey), c.rgb, saturation), 0.0, 1.0);\n"
    "    float d = distance(wpos, camPos);\n"
    "    float f = clamp(1.0 - exp(-pow(d * fogDensity, 2.0)), 0.0, 1.0);\n"
    "    finalColor = vec4(mix(c.rgb, fogColor, f), c.a);\n"
    "}\n";

void InitFog(Color color)
{
    fogShader = LoadShaderFromMemory(FOG_VS, FOG_FS);
    camPosLoc = GetShaderLocation(fogShader, "camPos");

    fogColorLoc   = GetShaderLocation(fogShader, "fogColor");
    fogDensityLoc = GetShaderLocation(fogShader, "fogDensity");
    saturationLoc = GetShaderLocation(fogShader, "saturation");

    startColor = color;
    ResetFog();
}

// density: higher = you see less far. saturation: 1 = full color, 0 = black and white
void SetFog(Color color, float density, float saturation)
{
    float fogColor[3] = { color.r / 255.0f, color.g / 255.0f, color.b / 255.0f };
    SetShaderValue(fogShader, fogColorLoc, fogColor, SHADER_UNIFORM_VEC3);
    SetShaderValue(fogShader, fogDensityLoc, &density, SHADER_UNIFORM_FLOAT);
    SetShaderValue(fogShader, saturationLoc, &saturation, SHADER_UNIFORM_FLOAT);
}

void ResetFog()
{
    SetFog(startColor, FOG_DENSITY, 1.0f);
}

void ApplyFog(Model *model)
{
    if (model->meshCount == 0) return;
    for (int i = 0; i < model->materialCount; i++)
        model->materials[i].shader = fogShader;
}

void UpdateFog(Vector3 cameraPos)
{
    SetShaderValue(fogShader, camPosLoc, &cameraPos, SHADER_UNIFORM_VEC3);
}

void UnloadFog()
{
    UnloadShader(fogShader);
}