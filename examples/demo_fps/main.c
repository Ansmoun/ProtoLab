/* main.c — demo_fps FASE 1: FPS jugable con primitivas procedurales.
 *
 * Uses raylib directly for FASE 1 simplicity. Modules (ginput, gmath, etc.)
 * will be integrated in later phases.
 *
 * Compilar (desde examples/demo_fps/):
 *   make demo RAYLIB_HOME=/workspace/raylib-src-6 X11ROOT=/workspace/x11root
 *
 * Ejecutar:
 *   make -C examples/demo_fps run
 */
#include <raylib.h>
#include <math.h>

#define SCREEN_WIDTH 1280
#define SCREEN_HEIGHT 720

#ifndef Clamp
#define Clamp(v, min, max) ((v) < (min) ? (min) : ((v) > (max) ? (max) : (v)))
#endif

/* Player state */
typedef struct {
    Vector3 position;
    float yaw;
    float pitch;
    float velocityY;
    bool onGround;
    bool crouching;
    bool sprinting;
    float height;       /* camera height (crouch reduces 40%) */
    float speed;        /* current speed multiplier */
    int hp;
} Player;

/* Weapon state */
typedef struct {
    int ammo;
    int maxAmmo;
    float fireCooldown;
    float reloadTimer;
    float recoilPitch;
    float recoilTimer;
} Weapon;

/* Target */
typedef struct {
    Vector3 position;
    bool alive;
    float respawnTimer;
} Target;

static Player player;
static Weapon weapon;
static Target targets[5];
static int kills = 0;

static void InitPlayer(void) {
    player.position = (Vector3){0, 1.7f, 5};
    player.yaw = 0;
    player.pitch = 0;
    player.velocityY = 0;
    player.onGround = true;
    player.crouching = false;
    player.sprinting = false;
    player.height = 1.7f;
    player.speed = 1.0f;
    player.hp = 100;
}

static void InitWeapon(void) {
    weapon.ammo = 30;
    weapon.maxAmmo = 30;
    weapon.fireCooldown = 0;
    weapon.reloadTimer = 0;
    weapon.recoilPitch = 0;
    weapon.recoilTimer = 0;
}

static void InitTargets(void) {
    targets[0].position = (Vector3){0, 0.5f, -5};
    targets[1].position = (Vector3){3, 0.5f, -8};
    targets[2].position = (Vector3){-3, 0.5f, -10};
    targets[3].position = (Vector3){5, 0.5f, -12};
    targets[4].position = (Vector3){-5, 0.5f, -15};
    for (int i = 0; i < 5; i++) {
        targets[i].alive = true;
        targets[i].respawnTimer = 0;
    }
}

static void UpdatePlayer(float dt) {
    /* Crouch */
    player.crouching = IsKeyDown(KEY_LEFT_CONTROL);
    player.height = player.crouching ? 1.7f * 0.6f : 1.7f;

    /* Sprint */
    player.sprinting = IsKeyDown(KEY_LEFT_SHIFT) && !player.crouching;
    player.speed = player.crouching ? 0.5f : (player.sprinting ? 1.5f : 1.0f);

    /* Movement */
    float moveSpeed = 5.0f * player.speed;
    Vector3 forward = {sinf(player.yaw), 0, cosf(player.yaw)};
    Vector3 right = {cosf(player.yaw), 0, -sinf(player.yaw)};
    Vector3 move = {0, 0, 0};

    if (IsKeyDown(KEY_W)) { move.x += forward.x; move.z += forward.z; }
    if (IsKeyDown(KEY_S)) { move.x -= forward.x; move.z -= forward.z; }
    if (IsKeyDown(KEY_A)) { move.x -= right.x; move.z -= right.z; }
    if (IsKeyDown(KEY_D)) { move.x += right.x; move.z += right.z; }

    float len = sqrtf(move.x*move.x + move.z*move.z);
    if (len > 0) {
        move.x = (move.x / len) * moveSpeed * dt;
        move.z = (move.z / len) * moveSpeed * dt;
        player.position.x += move.x;
        player.position.z += move.z;
    }

    /* Clamp to level bounds (20x20) */
    player.position.x = Clamp(player.position.x, -10, 10);
    player.position.z = Clamp(player.position.z, -10, 10);

    /* Jump */
    if (IsKeyPressed(KEY_SPACE) && player.onGround) {
        player.velocityY = 5.0f;
        player.onGround = false;
    }

    /* Gravity */
    if (!player.onGround) {
        player.velocityY -= 9.8f * dt;
        player.position.y += player.velocityY * dt;
        if (player.position.y <= player.height) {
            player.position.y = player.height;
            player.velocityY = 0;
            player.onGround = true;
        }
    } else {
        player.position.y = player.height;
    }

    /* Mouse look */
    float mouseDeltaX = GetMouseDelta().x;
    float mouseDeltaY = GetMouseDelta().y;
    player.yaw -= mouseDeltaX * 0.003f;
    player.pitch -= mouseDeltaY * 0.003f;
    player.pitch = Clamp(player.pitch, -1.553f, 1.553f); /* ±89° */
}

static void UpdateWeapon(float dt) {
    /* Fire cooldown */
    if (weapon.fireCooldown > 0) weapon.fireCooldown -= dt;

    /* Reload */
    if (weapon.reloadTimer > 0) {
        weapon.reloadTimer -= dt;
        if (weapon.reloadTimer <= 0) {
            weapon.ammo = weapon.maxAmmo;
        }
    }
    if (IsKeyPressed(KEY_R) && weapon.ammo < weapon.maxAmmo && weapon.reloadTimer <= 0) {
        weapon.reloadTimer = 2.0f;
    }

    /* Recoil decay */
    if (weapon.recoilTimer > 0) {
        weapon.recoilTimer -= dt;
        if (weapon.recoilTimer <= 0) weapon.recoilPitch = 0;
    }

    /* Fire */
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
        weapon.fireCooldown <= 0 && weapon.reloadTimer <= 0 && weapon.ammo > 0) {
        weapon.ammo--;
        weapon.fireCooldown = 0.1f; /* 600 RPM */
        weapon.recoilPitch += 0.0087f; /* 0.5° */
        weapon.recoilTimer = 0.3f;

        /* Hitscan: check targets */
        Vector3 camPos = {player.position.x, player.position.y, player.position.z};
        Vector3 dir = {
            sinf(player.yaw) * cosf(player.pitch),
            sinf(player.pitch),
            cosf(player.yaw) * cosf(player.pitch)
        };
        for (int i = 0; i < 5; i++) {
            if (!targets[i].alive) continue;
            Vector3 toTarget = {
                targets[i].position.x - camPos.x,
                targets[i].position.y - camPos.y,
                targets[i].position.z - camPos.z
            };
            float dist = sqrtf(toTarget.x*toTarget.x + toTarget.y*toTarget.y + toTarget.z*toTarget.z);
            Vector3 norm = {toTarget.x/dist, toTarget.y/dist, toTarget.z/dist};
            float dot = norm.x*dir.x + norm.y*dir.y + norm.z*dir.z;
            if (dot > 0.95f) { /* within ~18° cone */
                targets[i].alive = false;
                targets[i].respawnTimer = 3.0f;
                kills++;
                break;
            }
        }
    }

    /* Target respawn */
    for (int i = 0; i < 5; i++) {
        if (!targets[i].alive) {
            targets[i].respawnTimer -= dt;
            if (targets[i].respawnTimer <= 0) {
                targets[i].alive = true;
            }
        }
    }
}

static void Render(void) {
    /* Camera */
    Camera3D camera = {0};
    camera.position = (Vector3){player.position.x, player.position.y, player.position.z};
    camera.target = (Vector3){
        camera.position.x + sinf(player.yaw) * cosf(player.pitch),
        camera.position.y + sinf(player.pitch),
        camera.position.z + cosf(player.yaw) * cosf(player.pitch)
    };
    camera.up = (Vector3){0, 1, 0};
    camera.fovy = 60.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    BeginDrawing();
    ClearBackground((Color){30, 30, 40, 255});

    BeginMode3D(camera);

    /* Ground (20x20) */
    DrawPlane((Vector3){0, 0, 0}, (Vector2){20, 20}, (Color){60, 60, 70, 255});

    /* Perimeter walls */
    DrawCube((Vector3){0, 1, -10}, 20, 2, 0.5f, (Color){80, 80, 90, 255});
    DrawCube((Vector3){0, 1, 10}, 20, 2, 0.5f, (Color){80, 80, 90, 255});
    DrawCube((Vector3){-10, 1, 0}, 0.5f, 2, 20, (Color){80, 80, 90, 255});
    DrawCube((Vector3){10, 1, 0}, 0.5f, 2, 20, (Color){80, 80, 90, 255});

    /* Cover boxes */
    DrawCube((Vector3){-3, 0.5f, -3}, 2, 1, 2, (Color){100, 80, 60, 255});
    DrawCube((Vector3){3, 0.5f, -5}, 2, 1, 2, (Color){100, 80, 60, 255});
    DrawCube((Vector3){-5, 0.5f, 2}, 2, 1, 2, (Color){100, 80, 60, 255});
    DrawCube((Vector3){5, 0.5f, 0}, 2, 1, 2, (Color){100, 80, 60, 255});
    DrawCube((Vector3){0, 0.5f, -7}, 2, 1, 2, (Color){100, 80, 60, 255});
    DrawCube((Vector3){-2, 0.5f, 5}, 2, 1, 2, (Color){100, 80, 60, 255});

    /* Targets */
    for (int i = 0; i < 5; i++) {
        if (targets[i].alive) {
            DrawCube(targets[i].position, 0.5f, 1, 0.5f, (Color){200, 50, 50, 255});
        } else {
            DrawCube(targets[i].position, 0.5f, 1, 0.5f, (Color){100, 100, 100, 255});
        }
    }

    EndMode3D();

    /* HUD */
    /* Crosshair */
    DrawLine(SCREEN_WIDTH/2 - 10, SCREEN_HEIGHT/2, SCREEN_WIDTH/2 + 10, SCREEN_HEIGHT/2, WHITE);
    DrawLine(SCREEN_WIDTH/2, SCREEN_HEIGHT/2 - 10, SCREEN_WIDTH/2, SCREEN_HEIGHT/2 + 10, WHITE);

    /* HP (bottom left) */
    DrawText(TextFormat("HP: %d", player.hp), 10, SCREEN_HEIGHT - 30, 20, GREEN);

    /* Ammo (bottom right) */
    if (weapon.reloadTimer > 0) {
        DrawText("RELOADING...", SCREEN_WIDTH - 150, SCREEN_HEIGHT - 30, 20, YELLOW);
    } else {
        DrawText(TextFormat("%d/%d", weapon.ammo, weapon.maxAmmo),
                 SCREEN_WIDTH - 100, SCREEN_HEIGHT - 30, 20, WHITE);
    }

    /* Kills (top right) */
    DrawText(TextFormat("Kills: %d", kills), SCREEN_WIDTH - 100, 10, 20, WHITE);

    EndDrawing();
}

int main(void) {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "demo_fps FASE 1");
    SetTargetFPS(60);
    DisableCursor();

    InitPlayer();
    InitWeapon();
    InitTargets();

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        UpdatePlayer(dt);
        UpdateWeapon(dt);
        Render();
    }

    CloseWindow();
    return 0;
}
