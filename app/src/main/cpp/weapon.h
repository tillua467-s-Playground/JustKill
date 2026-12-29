#pragma once
#include <string.h>
#include "raylib.h"
#include "raymob.h"
#include "raymath.h"
#include "rlgl.h"
#include <GLES2/gl2.h>

typedef enum PLAYER_STATE {
    STATE_IDLE,
    STATE_WALK,
    STATE_ATTACK,
    STATE_RELOAD,
    STATE_COUNT
} PLAYER_STATE;

// god i just noticed weapon is wrong spelling no way i am gonna chage it
typedef enum WEPON_TYPE {
    WEPON_GUN,
    WEPOUN_SWORD,
    WEPON_MAGIC
} WEPON_TYPE;

typedef struct {
    int maxAmmo;
    const char *file;
    WEPON_TYPE type;
    float maxDurability;
    const char *AtcSound;
    const char *relSound;
    float right, up, tilt;
    float size;
} WeaponInfo;

typedef struct {
    WeaponInfo info;
    Model model;
    ModelAnimation *anims;
    int animCount;
    int anim[STATE_COUNT];
    int currAmmo;
    PLAYER_STATE state;
    float frame;
    float currDurability;
    Sound atc, rel;
    Vector3 center;
    float brightness;
} Weapon;

static Shader weaponShader;
static int weaponBrightLoc;

static Weapon WeaponLoad(WeaponInfo info)
{
    static const char *names[STATE_COUNT] = { "idle", "walk", "attack", "reload" };

    if (weaponShader.id == 0)
    {
        weaponShader = LoadShader("shaders/vertex/dark.vs", "shaders/fragments/weapon.fs");
        weaponShader.locs[SHADER_LOC_MATRIX_MODEL] = GetShaderLocation(weaponShader, "matModel");
        weaponBrightLoc = GetShaderLocation(weaponShader, "brightness");
    }

    Weapon w = { 0 };
    w.info = info;
    w.info.size = info.size > 0 ? info.size : 1.0f;
    w.currDurability = info.maxDurability;
    w.currAmmo = info.maxAmmo;
    w.model = LoadModel(info.file);
    w.brightness = 1.5f;        // plain colour models are usually very dark

    for (int i = 0; i < w.model.materialCount; i++)
    {
        w.model.materials[i].shader = weaponShader;
        unsigned int tex = w.model.materials[i].maps[MATERIAL_MAP_DIFFUSE].texture.id;
        if (tex > 0 && tex != rlGetTextureIdDefault()) w.brightness = 1.0f;     // textured
    }

    w.anims = LoadModelAnimations(info.file, &w.animCount);
    for (int s = 0; s < STATE_COUNT; s++)
    {
        w.anim[s] = -1;
        for (int i = 0; i < w.animCount; i++)
            if (strcmp(w.anims[i].name, names[s]) == 0)
                w.anim[s] = i;
    }

    if (info.AtcSound)
        w.atc = LoadSound(info.AtcSound);
    if (info.relSound)
        w.rel = LoadSound(info.relSound);

    BoundingBox box = GetModelBoundingBox(w.model);
    w.center = Vector3Scale(Vector3Add(box.min, box.max), 0.5f);
    TraceLog(LOG_INFO, "DURABILITY: max=%.1f curr=%.1f type=%d",
             w.info.maxDurability, w.currDurability, w.info.type);
    return w;
}

static void WeaponSetState(Weapon *w, PLAYER_STATE state)
{
    w->state = state;
    w->frame = 0.0f;
}

static void WeaponReload(Weapon *w)
{
    if (w->state == STATE_RELOAD)
        return;

    PlaySound(w->rel);
    if (w->anim[STATE_RELOAD] >= 0)
        WeaponSetState(w, STATE_RELOAD);
    else
    {
        w->currAmmo = w->info.maxAmmo;
        w->currDurability = w->info.maxDurability;
        WeaponSetState(w, STATE_IDLE);
    }
}

// fire a gun, swing a katana
static void WeaponAttack(Weapon *w)
{
    if (w->state == STATE_RELOAD)
        return;

    if(w->info.type == WEPON_GUN)
    {
        if(w->currAmmo <= 0)
        {
            WeaponReload(w);
            return;
        }
        w->currAmmo--;
    }

    if (w->info.type == WEPOUN_SWORD)
    {
        if (w->currDurability <= 0.0f)
        {
            WeaponReload(w);
            return;
        }
        w->currDurability--;
    }
    VibrateExMS(300, 0.3);
    PlaySound(w->atc);
    if (w->anim[STATE_ATTACK] >= 0)
        WeaponSetState(w, STATE_ATTACK);
}

static void WeaponUpdate(Weapon *w, bool walking)
{
    bool busy = (w->state == STATE_ATTACK) || (w->state == STATE_RELOAD);
    if (!busy)
    {
        PLAYER_STATE wanted = walking ? STATE_WALK : STATE_IDLE;
        if (wanted != w->state)
            WeaponSetState(w, wanted);
    }

    int a = w->anim[w->state] >= 0 ? w->anim[w->state] : w->anim[STATE_IDLE];

    bool finished = busy;       // a busy state with no animation ends at once
    if (a >= 0)
    {
        int frames = w->anims[a].frameCount;
        w->frame += GetFrameTime()*60.0f;
        finished = (w->frame >= frames);
        if (finished) w->frame = 0.0f;
        UpdateModelAnimation(w->model, w->anims[a], (int)w->frame);
    }

    if (finished && w->state == STATE_RELOAD)
    {
        w->currAmmo = w->info.maxAmmo;
        w->currDurability = w->info.maxDurability;     // fresh katana
        WeaponSetState(w, STATE_IDLE);
    }
    else if (finished && w->state == STATE_ATTACK)
    {
        WeaponSetState(w, STATE_IDLE);
        if (w->info.type == WEPOUN_SWORD && w->currDurability <= 0.0f)
            WeaponReload(w);
        else if (w->info.type == WEPON_GUN && w->currAmmo <= 0)
            WeaponReload(w);
    }
}

// call after EndMode3D()
static void WeaponDraw(Weapon *w, bool walking)
{
    WeaponUpdate(w, walking);

    Camera cam = { 0 };
    cam.target = (Vector3){ 0.0f, 0.0f, -1.0f };
    cam.up = (Vector3){ 0.0f, 1.0f, 0.0f };
    cam.fovy = 45.0f;
    cam.projection = CAMERA_PERSPECTIVE;

    // screen fractions -> 3D units at the weapon's distance
    float viewH = 2.0f*fabsf(w->center.z)*tanf(cam.fovy*0.5f*DEG2RAD);
    float viewW = viewH*(float)GetScreenWidth()/(float)GetScreenHeight();
    Vector3 c = w->center;
    float s = w->info.size;

    // it works i guess?
    w->model.transform = MatrixMultiply(MatrixTranslate(-c.x, -c.y, -c.z),
                                        MatrixMultiply(MatrixScale(s, s, s),
                                                       MatrixMultiply(MatrixRotateZ(w->info.tilt*DEG2RAD),
                                                                      MatrixTranslate(c.x + w->info.right*viewW, c.y + w->info.up*viewH, c.z))));

    SetShaderValue(weaponShader, weaponBrightLoc, &w->brightness, SHADER_UNIFORM_FLOAT);
    rlDrawRenderBatchActive();
    glClear(GL_DEPTH_BUFFER_BIT);
    BeginMode3D(cam);
    DrawModel(w->model, (Vector3){ 0 }, 1.0f, WHITE);
    EndMode3D();
}

static void WeaponUnload(Weapon *w)
{
    UnloadSound(w->atc);
    UnloadSound(w->rel);
    UnloadModelAnimations(w->anims, w->animCount);
    UnloadModel(w->model);
}