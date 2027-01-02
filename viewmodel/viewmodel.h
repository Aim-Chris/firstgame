#pragma once
#include <raylib.h>

// Everything that's in her hands. This file has what all weapons share: her arms, recoil, sounds and
// the muzzle flash. Each weapon itself is one file in items/ (pistol.c, shotgun.c, pipe.c).
// Everything is seen from the camera: x = left, y = up, z = forward. Side: 1 = left, -1 = right.

// ---------- One weapon ----------

// Every weapon fills in one of these
typedef struct {
    bool (*load)();
    void (*unload)();
    void (*reset)();              // a new game: fully loaded
    void (*equip)();              // she takes it in her hands
    void (*update)(float dt);     // the mouse, the reload and the pose
    void (*draw)(Matrix view);
    void (*landed)(bool alive);   // a swing hit an enemy, or a wall. NULL for guns
    int  (*loaded)();             // how many shots are in it. NULL when it doesn't need ammo
    const int *ammo;              // the item it is loaded with
    int   lowAmmo;                // the counter turns red from here
} Weapon;

// ---------- What it does to enemies ----------

typedef struct {
    int   pellets;                // how many bullets come out at once
    float spread;                 // how far they fly apart, in degrees
    float range;
    int   damage;                 // of one pellet
    int   headDamage;
    float stagger;                // seconds the enemy stops
    bool  melee;                  // a swing, it hits what is right in front of her
} Attack;

void StartAttack(Attack a);       // the enemies pick it up in the same frame
bool TakeAttack(Attack *a);       // true once after each shot or swing

// ---------- Sounds that can play on top of each other ----------

#define SOUND_COPIES 4

typedef struct {
    Sound copies[SOUND_COPIES];   // the first one is the sound, the others share it
    int   next;
} WeaponSound;

void LoadWeaponSound(WeaponSound *s, const char *path, float volume);
void UnloadWeaponSound(WeaponSound *s);
void PlayWeaponSound(WeaponSound *s);     // a little higher or lower every time

// ---------- Moving ----------

// How the weapon is held right now, on top of where it normally is
typedef struct {
    Vector3 move;
    float   pitch;                // in radians, above 0 points it down
    float   yaw;                  // above 0 points it to the left
    float   roll;                 // above 0 turns its bottom to the left
} Hold;

bool   Raising();                 // she is still taking it out
void   KickWeapon();              // recoil, once per shot
float  Kick();                    // 1 right after a shot, then back to 0
Matrix WeaponPlace(Vector3 pos, Hold h);      // with swaying, and the way up when she takes it out

// Draws one piece of a weapon model, moved by "move" (in meters)
void   DrawWeaponPiece(Model *m, int mesh, Vector3 move, Matrix place);

// ---------- Muzzle flash ----------

void StartFlash(float size);
void DrawFlash(Vector3 muzzle, Matrix place); // call last, the gun hides the part that is behind it

// ---------- Her hands ----------

// How one hand holds something, measured from the middle of the handle
typedef struct {
    Vector3 wrist;
    Vector3 fingers;       // where the back of the hand points to
    Vector3 up;            // from the little finger to the index finger
    float   bend[4][3];    // index, middle, ring, little finger: how far each joint is bent, in radians
    float   thumb[3];      // toward the palm, up or down, and its outer joint
} Grip;

void MoveShoulders(float forward);                  // both arms. For things that are held far away from her
void MoveArm(int side, Vector3 shoulder, Vector3 elbow);       // or one arm: where it starts, and where the elbow points to
void PoseHand(int side, Grip g, Matrix place, Vector3 away);   // place = where the handle is right now
Grip MixGrips(Grip a, Grip b, float t);             // t = 0 is a, 1 is b
Grip MoveGrip(Grip g, Matrix m);                    // turns and moves the whole hand
float Ease(float t, float from, float to);          // 0 before "from", 1 after "to", and smooth in between

// ---------- For the rest of the game ----------

void InitViewmodel();                         // before the weapons
void AddWeapon(const Weapon *w);              // loads it
void UnloadViewmodel();
void ResetAmmo();                             // everything fully loaded, for a new game

void HoldWeapon(const Weapon *w);             // brings it up. NULL = empty hands
bool HoldingGun();                            // false for the pipe and for empty hands
void UpdateViewmodel(float dt);               // left click = fire or swing, R = reload
void AttackLanded(bool alive);                // a swing hit an enemy (true) or a wall (false)
void DrawViewmodel();                         // call inside BeginMode3D with the fixed gun camera
void DrawAmmo();                              // 2D, the bullet counter