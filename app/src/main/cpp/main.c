#include "raymob.h"
#include "raymath.h"
#include "weapon.h"
#include <stdlib.h>
#include <time.h>

int main(void)
{
    srand((unsigned int)time(NULL));

    InitWindow(0, 0, "JustKill!");
    InitAudioDevice();

    // values
    const int screenWidth = GetScreenWidth();
    const int screenHeight = GetScreenHeight();
    float sensitivity = 0.003f;
    float yaw = 0.0f;
    float pitch = 0.0f;
    float baseSpeed = 0.03f;

    Vector3 velocity = {0};
    Vector2 lastTocuh = {0};

    // touch id
    int moveTid = -1;
    int lookTid = -1;
    bool touching = false;

    float joyStickRad = 200;
    Vector2 joyStickCen = {joyStickRad + 70, screenHeight - joyStickRad - 70};
    Vector2 joyStickInput = {0};

    // fire button
    int fireTid = -1;
    float fireRad = 130;
    Vector2 fireCen = {screenWidth - fireRad - 100, screenHeight - fireRad - 100};

    // reload button
    int reloadTid = -1;
    float reloadRad = 90;
    Vector2 reloadCen = {fireCen.x - 300, fireCen.y + 40};

    // Camera
    Camera camera = { 0 };
    camera.position = (Vector3){ 0.2f, 0.4f, 0.2f };    // Camera position
    camera.target = (Vector3){ 0.185f, 0.4f, 0.0f };    // Camera looking at point
    camera.up = (Vector3){ 0.0f, 1.0f, 0.0f };          // Camera up vector (rotation towards target)
    camera.fovy = 45.0f;                                // Camera field-of-view Y
    camera.projection = CAMERA_PERSPECTIVE;

    // Map
    Image imMap = LoadImage("texture/cubicmap.png");
    Texture2D cubicmap = LoadTextureFromImage(imMap);
    Mesh mesh = GenMeshCubicmap(imMap, (Vector3){ 1.0f, 1.0f, 1.0f });
    Model model = LoadModelFromMesh(mesh);

    // NOTE: By default each cube is mapped to one part of texture atlas
    Texture2D texAtlas = LoadTexture("texture/Wall_Tex1.jpeg");    // Load map texture
    model.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = texAtlas;    // Set map diffuse texture

    // lightining
    Shader lightShader = LoadShader("shaders/vertex/dark.vs", "shaders/fragments/dark.fs");
    lightShader.locs[SHADER_LOC_MATRIX_MODEL] = GetShaderLocation(lightShader, "matModel");
    int lightPosLoc = GetShaderLocation(lightShader, "lightPos");
    model.materials[0].shader = lightShader;

    Weapon weapons[3] = {0};
    weapons[0] = WeaponLoad((WeaponInfo){
            .file = "models/guns/pistol.glb",
            .type = WEPON_GUN,
            .AtcSound = "audio/guns/shot.wav",
            .relSound = "audio/guns/reload.wav",
            .maxAmmo = 20
    });
    weapons[1] = WeaponLoad((WeaponInfo){
            .file = "models/guns/firearm.glb",
            .type = WEPON_GUN,
            .AtcSound = "audio/guns/shot.wav",
            .relSound = "audio/guns/reload.wav",
            .maxAmmo = 20
    });

    weapons[2] = WeaponLoad((WeaponInfo){
            .maxDurability = 10.0f,
            .file = "models/swords/katana.glb",
            .type = WEPOUN_SWORD,
            .AtcSound = "audio/swords/slash.wav",
            .relSound = "audio/swords/unsheathe.wav"
    });
    int rW = 0 + rand() % (2 - 0 + 1);

    // Get map image data to be used for collision detection
    Color *mapPixels = LoadImageColors(imMap);
    UnloadImage(imMap);             // Unload image from RAM

    Vector3 mapPosition = { -16.0f, 0.0f, -8.0f };  // Set model position

    DisableCursor();

    SetTargetFPS(60);

    while (!WindowShouldClose())
    {
        Vector3 oldCamPos = camera.position;

        // touch assinging
        int touchCount = GetTouchPointCount();
        bool moveAlive = false;
        bool lookAlive = false;
        bool fireAlive = false;
        bool reloadAlive = false;

        // if they are same then they are alive
        for (int i = 0; i < touchCount; i++)
        {
            int id = GetTouchPointId(i);
            if (id == moveTid) moveAlive = true;
            if (id == lookTid) lookAlive = true;
            if (id == fireTid) fireAlive = true;
            if (id == reloadTid) reloadAlive = true;
        }
        if (!moveAlive) moveTid = -1;
        if (!lookAlive) lookTid = -1;
        if (!fireAlive) fireTid = -1;
        if (!reloadAlive) reloadTid = -1;

        for (int i = 0; i < touchCount; i++)
        {
            int id = GetTouchPointId(i);
            if (id == moveTid || id == lookTid || id == fireTid || id == reloadTid)
                continue;   // already owned

            Vector2 touch = GetTouchPosition(i);

            if (moveTid == -1 && CheckCollisionPointCircle(touch, joyStickCen, joyStickRad))
                moveTid = id;
            else if (fireTid == -1 && CheckCollisionPointCircle(touch, fireCen, fireRad))
            {
                fireTid = id;
                WeaponAttack(&weapons[rW]);      // one shot per tap
            }
            else if (reloadTid == -1 && CheckCollisionPointCircle(touch, reloadCen, reloadRad))
            {
                reloadTid = id;
                WeaponReload(&weapons[rW]);
            }
            else if (lookTid == -1)
            {
                lookTid = id;
                lastTocuh = touch;   // reset so there's no jump on first frame
            }
        }

        // Manual camera movments
        if(lookTid >= 0)
        {
            Vector2 touch = GetTouchPosition(lookTid);

            if(!touching)
            {
                lastTocuh = touch;
                touching = true;
            }
            else
            {
                Vector2 delta = Vector2Subtract(touch, lastTocuh);

                yaw -= delta.x * sensitivity;
                pitch -= delta.y * sensitivity;

                if(pitch > 1.5f) pitch = 1.5f;
                if(pitch < -1.5f) pitch = -1.5f;

                Vector3 forw = {
                        cosf(pitch) * sinf(yaw),
                        sinf(pitch),
                        cosf(pitch) * cosf(yaw)
                };
                camera.target = Vector3Add(camera.position, forw);

                lastTocuh = touch;
            }
        }
        else
            touching = false;


        // Joystick
        Vector2 moveIn = {0};
        if(moveTid >= 0)
        {
            Vector2 touch = GetTouchPosition((moveTid)); // first we get the touch x,y

            float distance = Vector2Distance(touch, joyStickCen); // how far the knob was draggedd
            Vector2 direction = Vector2Subtract(touch, joyStickCen); // which direction the knob was dragged
            moveIn = Vector2Scale(direction, 1.0f / joyStickRad); // now if the joystick was full dragged (to the radius) if would be 1 (100%) so for "direction" it was dragged the vector multi 1/radius
            if(Vector2Length(moveIn) > 1.0f) // the length tell us how much the knob was moved
                moveIn = Vector2Normalize(moveIn); // value stays less than 1
        }
        else
            moveIn = (Vector2){0};

        Vector3 forward = Vector3Subtract(camera.target, camera.position);
        forward.y = 0; // the player stays on the ground
        forward = Vector3Normalize(forward); // just the direction
        Vector3 right = Vector3Normalize(
                Vector3CrossProduct(forward, camera.up)
                ); // the 2nd direction
        float speed = baseSpeed;
        Vector3 move = Vector3Add(
                Vector3Scale(forward, -moveIn.y * speed),
                Vector3Scale(right, moveIn.x * speed)
        );
        velocity = Vector3Lerp(velocity, move, 0.2f);
        Vector2 playerPos = { camera.position.x, camera.position.z };
        float playerRadius = 0.1f; // Collision radius (player is modelled as a cilinder for collision)

        int playerCellX = (int)(playerPos.x - mapPosition.x + 0.5f);
        int playerCellY = (int)(playerPos.y - mapPosition.z + 0.5f);

        Vector3 newPos = camera.position;

        // movement for x
        newPos.x += velocity.x;
        Vector2 playerPosX = {
                newPos.x,
                camera.position.z
        };

        bool collideX = false;
        for (int y = playerCellY - 1; y <= playerCellY + 1 ; y++)
            if ((y >= 0) && (y < cubicmap.height))
                for(int x = playerCellX - 1; x <= playerCellX + 1; x++)
                    if (((x >= 0) && (x < cubicmap.width)) &&
                        (mapPixels[y * cubicmap.width + x].r == 255) &&
                        (CheckCollisionCircleRec(
                                playerPosX,
                                playerRadius,
                                (Rectangle){
                                    mapPosition.x - 0.5f + x * 1.0f,
                                    mapPosition.z - 0.5f + y * 1.0f,
                                    1.0f,
                                    1.0f })))
                    {
                        collideX = true;
                    }

        if(collideX)
            velocity.x = 0;
        else
        {
            camera.position.x += velocity.x;
            camera.target.x += velocity.x;
        }

        newPos = camera.position;

        // movement for z
        newPos.z += velocity.z;
        Vector2 playerPosZ = {
                camera.position.x,
                newPos.z
        };

        bool collideZ = false;
        for (int y = playerCellY - 1; y <= playerCellY + 1 ; y++)
            if ((y >= 0) && (y < cubicmap.height))
                for(int x = playerCellX - 1; x <= playerCellX + 1; x++)
                    if (((x >= 0) && (x < cubicmap.width)) &&
                        (mapPixels[y * cubicmap.width + x].r == 255) &&
                        (CheckCollisionCircleRec(
                                playerPosZ,
                                playerRadius,
                                (Rectangle){
                                        mapPosition.x - 0.5f + x * 1.0f,
                                        mapPosition.z - 0.5f + y * 1.0f,
                                        1.0f,
                                        1.0f })))
                    {
                        collideZ = true;
                    }

        if(collideZ)
            velocity.z = 0;
        else
        {
            camera.position.z += velocity.z;
            camera.target.z += velocity.z;
        }

        // update
        playerPos.x = camera.position.x;
        playerPos.y = camera.position.z;

        if (playerCellX < 0) playerCellX = 0;
        else if (playerCellX >= cubicmap.width) playerCellX = cubicmap.width - 1;

        if (playerCellY < 0) playerCellY = 0;
        else if (playerCellY >= cubicmap.height) playerCellY = cubicmap.height - 1;

        // Check map collisions using image data and player position against surrounding cells only
        for (int y = playerCellY - 1; y <= playerCellY + 1; y++)
        {
            // Avoid map accessing out of bounds
            if ((y >= 0) && (y < cubicmap.height))
            {
                for (int x = playerCellX - 1; x <= playerCellX + 1; x++)
                {
                    // NOTE: Collision: Only checking R channel for white pixel
                    if (((x >= 0) && (x < cubicmap.width)) &&
                        (mapPixels[y*cubicmap.width + x].r == 255) &&
                        (CheckCollisionCircleRec(playerPos, playerRadius,
                                                 (Rectangle){ mapPosition.x - 0.5f + x*1.0f, mapPosition.z - 0.5f + y*1.0f, 1.0f, 1.0f })))
                    {
                        // Collision detected, reset camera position
                        camera.position = oldCamPos;
                        camera.target = Vector3Add(
                                camera.position,
                                (Vector3){
                                    cosf(pitch) * sinf(yaw),
                                    sinf(pitch),
                                    cosf(pitch) * cosf(yaw)
                                }
                                );
                        velocity = (Vector3){0}; // stop the momentum
                    }
                }
            }
        }

        SetShaderValue(lightShader, lightPosLoc, &camera.position, SHADER_UNIFORM_VEC3);

        BeginDrawing();
        ClearBackground(BLACK);

        BeginMode3D(camera);
        DrawModel(model, mapPosition, 1.0f, WHITE);                     // Draw maze map
        EndMode3D();

        WeaponDraw(&weapons[rW], Vector3Length(velocity) > baseSpeed*0.2f);
        if(weapons[rW].info.type == WEPON_GUN)
            DrawText(TextFormat(" Ammo: %d", weapons[rW].currAmmo), 20, 20, 40, WHITE);
        else
            DrawText(TextFormat(" Durability: %.0f", weapons[rW].currDurability), 20, 20, 40, WHITE);

        // Focus point
        DrawCircle(GetScreenWidth() / 2, GetScreenHeight() / 2, 20, Fade(WHITE, 0.1));

        // Map
        DrawTextureEx(cubicmap, (Vector2){ GetScreenWidth() - cubicmap.width*4.0f - 20, 20.0f }, 0.0f, 4.0f, WHITE);
        DrawRectangleLines(GetScreenWidth() - cubicmap.width*4 - 20, 20, cubicmap.width*4, cubicmap.height*4, GREEN);
        DrawRectangle(GetScreenWidth() - cubicmap.width*4 - 20 + playerCellX*4, 20 + playerCellY*4, 4, 4, RED); // player radar

        // Joystick
        DrawCircleV(joyStickCen, joyStickRad, Fade(GRAY, 0.4f));
        Vector2 knob = Vector2Add(joyStickCen, Vector2Scale(moveIn, joyStickRad));
        DrawCircleV(knob, joyStickRad * 0.4f, DARKGRAY);

        // buttons
        DrawCircleV(reloadCen, reloadRad, Fade(SKYBLUE, (reloadTid >= 0) ? 0.7f : 0.4f));
        DrawCircleV(fireCen, fireRad, Fade(RED, (fireTid >= 0) ? 0.7f : 0.4f));

        EndDrawing();
    }

    UnloadImageColors(mapPixels);
    UnloadTexture(cubicmap);
    UnloadTexture(texAtlas);
    UnloadShader(lightShader);
    WeaponUnload(&weapons[0]);
    WeaponUnload(&weapons[1]);
    WeaponUnload(&weapons[2]);
    UnloadShader(weaponShader);
    UnloadModel(model);
    CloseAudioDevice();
    CloseWindow();

    return 0;
}