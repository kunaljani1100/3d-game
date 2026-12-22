
#include <raylib.h>
#include "rlgl.h"
#include <math.h>

// World boundaries
#define RIGHT_BOUND 10.0f
#define UPPER_BOUND 5.0f
#define LEFT_BOUND -10.0f
#define LOWER_BOUND -10.0f

// Car configuration
#define CAR_WIDTH 2.0f
#define CAR_HEIGHT 1.3f
#define CAR_LENGTH 3.4f

#define CAR_MAX_SPEED 12.0f
#define CAR_REVERSE_SPEED 5.0f
#define CAR_ACCELERATION 8.0f
#define CAR_BRAKING 12.0f
#define CAR_FRICTION 3.0f

#define CAR_STEERING_SPEED 75.0f
#define CAR_MIN_STEERING_SPEED 0.5f

// Game structures
typedef struct Player {
    Vector3 position;
    float speed;
    float rotation;
} Player;

typedef struct Obstacle {
    Vector3 position;
    Vector3 size;
    Color color;
} Obstacle;

// Camera configuration
Camera3D createCamera(void) {
    Camera3D camera = { 0 };

    camera.position = (Vector3){ 10, 10, 0 };
    camera.target = (Vector3){ 0, 0, 0 };
    camera.up = (Vector3){ 0, 1, 0 };
    camera.fovy = 60;
    camera.projection = CAMERA_PERSPECTIVE;

    return camera;
}

// Create an axis-aligned bounding box
BoundingBox createBoundingBox(Vector3 position, Vector3 size) {
    BoundingBox box = {
        (Vector3){
            position.x - size.x / 2.0f,
            position.y - size.y / 2.0f,
            position.z - size.z / 2.0f
        },
        (Vector3){
            position.x + size.x / 2.0f,
            position.y + size.y / 2.0f,
            position.z + size.z / 2.0f
        }
    };

    return box;
}

// Get the four horizontal corners of the car
void getCarCorners(Player player, Vector2 corners[4]) {
    float angle = player.rotation * DEG2RAD;

    float sinAngle = sinf(angle);
    float cosAngle = cosf(angle);

    float halfWidth = CAR_WIDTH / 2.0f;
    float halfLength = CAR_LENGTH / 2.0f;

    // Local car corners
    Vector2 localCorners[4] = {
        { -halfWidth, -halfLength },
        {  halfWidth, -halfLength },
        {  halfWidth,  halfLength },
        { -halfWidth,  halfLength }
    };

    for (int i = 0; i < 4; i++) {
        corners[i].x =
            player.position.x +
            localCorners[i].x * cosAngle +
            localCorners[i].y * sinAngle;

        corners[i].y =
            player.position.z -
            localCorners[i].x * sinAngle +
            localCorners[i].y * cosAngle;
    }
}

// Get car bounding box
BoundingBox getPlayerBoundingBox(Player player) {
    Vector2 corners[4];
    getCarCorners(player, corners);

    float minX = corners[0].x;
    float maxX = corners[0].x;
    float minZ = corners[0].y;
    float maxZ = corners[0].y;

    for (int i = 1; i < 4; i++) {
        if (corners[i].x < minX) minX = corners[i].x;
        if (corners[i].x > maxX) maxX = corners[i].x;
        if (corners[i].y < minZ) minZ = corners[i].y;
        if (corners[i].y > maxZ) maxZ = corners[i].y;
    }

    BoundingBox box = {
        { minX, player.position.y, minZ },
        { maxX, player.position.y + CAR_HEIGHT, maxZ }
    };

    return box;
}

// Project four corners onto an axis
void projectCorners(
    Vector2 corners[4],
    Vector2 axis,
    float *min,
    float *max
) {
    *min = corners[0].x * axis.x + corners[0].y * axis.y;
    *max = *min;

    for (int i = 1; i < 4; i++) {
        float projection =
            corners[i].x * axis.x +
            corners[i].y * axis.y;

        if (projection < *min) *min = projection;
        if (projection > *max) *max = projection;
    }
}

// Check overlap on an axis
bool overlapsOnAxis(
    Vector2 cornersA[4],
    Vector2 cornersB[4],
    Vector2 axis
) {
    float minA, maxA;
    float minB, maxB;

    projectCorners(cornersA, axis, &minA, &maxA);
    projectCorners(cornersB, axis, &minB, &maxB);

    return !(maxA < minB || maxB < minA);
}

// Check horizontal collision using the separating axis theorem
bool checkHorizontalCollision(
    Player player,
    Obstacle obstacle
) {
    Vector2 carCorners[4];
    getCarCorners(player, carCorners);

    float halfX = obstacle.size.x / 2.0f;
    float halfZ = obstacle.size.z / 2.0f;

    Vector2 obstacleCorners[4] = {
        { obstacle.position.x - halfX, obstacle.position.z - halfZ },
        { obstacle.position.x + halfX, obstacle.position.z - halfZ },
        { obstacle.position.x + halfX, obstacle.position.z + halfZ },
        { obstacle.position.x - halfX, obstacle.position.z + halfZ }
    };

    Vector2 axes[4] = {
        { 1, 0 },
        { 0, 1 },
        {
            cosf(player.rotation * DEG2RAD),
            -sinf(player.rotation * DEG2RAD)
        },
        {
            sinf(player.rotation * DEG2RAD),
            cosf(player.rotation * DEG2RAD)
        }
    };

    for (int i = 0; i < 4; i++) {
        if (!overlapsOnAxis(carCorners, obstacleCorners, axes[i])) {
            return false;
        }
    }

    return true;
}

// Check collision with obstacles
bool checkCollision(
    Player player,
    Obstacle obstacles[],
    int obstacleCount
) {
    float carBottom = player.position.y;
    float carTop = carBottom + CAR_HEIGHT;

    for (int i = 0; i < obstacleCount; i++) {
        float obstacleBottom =
            obstacles[i].position.y - obstacles[i].size.y / 2.0f;

        float obstacleTop =
            obstacles[i].position.y + obstacles[i].size.y / 2.0f;

        // Check vertical overlap
        if (carTop < obstacleBottom || carBottom > obstacleTop) {
            continue;
        }

        if (checkHorizontalCollision(player, obstacles[i])) {
            return true;
        }
    }

    return false;
}

// Keep car inside world boundaries
void constrainPlayer(Player *player) {
    if (player->position.x < LOWER_BOUND)
        player->position.x = LOWER_BOUND;

    if (player->position.x > UPPER_BOUND)
        player->position.x = UPPER_BOUND;

    if (player->position.z < LEFT_BOUND)
        player->position.z = LEFT_BOUND;

    if (player->position.z > RIGHT_BOUND)
        player->position.z = RIGHT_BOUND;
}

// Update car physics and movement
// Update car physics and movement
void updatePlayer(
    Player *player,
    Obstacle obstacles[],
    int obstacleCount
) {
    float deltaTime = GetFrameTime();

    // Acceleration
    bool accelerating =
        IsKeyDown(KEY_W) || IsKeyDown(KEY_UP);

    bool braking =
        IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN);

    if (accelerating) {
        player->speed += CAR_ACCELERATION * deltaTime;
    }

    // Braking and reverse
    if (braking) {
        if (player->speed > 0.0f) {
            player->speed -= CAR_BRAKING * deltaTime;

            if (player->speed < 0.0f) {
                player->speed = 0.0f;
            }
        } else {
            player->speed -= CAR_ACCELERATION * deltaTime;
        }
    }

    // Speed limits
    if (player->speed > CAR_MAX_SPEED)
        player->speed = CAR_MAX_SPEED;

    if (player->speed < -CAR_REVERSE_SPEED)
        player->speed = -CAR_REVERSE_SPEED;

    // Friction
    if (!accelerating && !braking) {
        if (player->speed > 0.0f) {
            player->speed -= CAR_FRICTION * deltaTime;

            if (player->speed < 0.0f)
                player->speed = 0.0f;
        } else if (player->speed < 0.0f) {
            player->speed += CAR_FRICTION * deltaTime;

            if (player->speed > 0.0f)
                player->speed = 0.0f;
        }
    }

    // Handbrake
    if (IsKeyDown(KEY_SPACE)) {
        player->speed *= 0.90f;
    }

    // Save old state before steering and moving
    Vector3 oldPosition = player->position;
    float oldRotation = player->rotation;

    // Steering input (positive rotation turns left)
    float steering = 0.0f;

    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))
        steering += 1.0f;

    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT))
        steering -= 1.0f;

    // Steering only when moving
    if (fabsf(player->speed) > CAR_MIN_STEERING_SPEED) {
        float steeringFactor =
            fabsf(player->speed) / CAR_MAX_SPEED;

        if (steeringFactor > 1.0f)
            steeringFactor = 1.0f;

        // Reverse steering direction while reversing
        float reverseFactor =
            (player->speed >= 0.0f) ? 1.0f : -1.0f;

        player->rotation +=
            steering *
            CAR_STEERING_SPEED *
            steeringFactor *
            reverseFactor *
            deltaTime;
    }

    // Normalize rotation
    player->rotation = fmodf(player->rotation, 360.0f);

    if (player->rotation < 0.0f)
        player->rotation += 360.0f;

    // Calculate direction (matches the way the model faces)
    float angle = player->rotation * DEG2RAD;

    float directionX = -sinf(angle);
    float directionZ = -cosf(angle);

    // Move car
    player->position.x +=
        directionX * player->speed * deltaTime;

    player->position.z +=
        directionZ * player->speed * deltaTime;

    // World boundaries
    constrainPlayer(player);

    // Collision response
    if (checkCollision(*player, obstacles, obstacleCount)) {
        player->position = oldPosition;
        player->rotation = oldRotation;
        player->speed = 0.0f;
    }
}

// Draw car
void drawCar(Player player) {
    Vector3 position = player.position;

    rlPushMatrix();

    rlTranslatef(position.x, position.y, position.z);
    rlRotatef(player.rotation, 0, 1, 0);

    // Car body
    DrawCube(
        (Vector3){ 0, 0.65f, 0 },
        1.8f, 0.55f, 3.0f, RED
    );

    // Cabin
    DrawCube(
        (Vector3){ 0, 1.15f, 0.15f },
        1.4f, 0.65f, 1.5f, DARKBLUE
    );

    // Hood
    DrawCube(
        (Vector3){ 0, 0.85f, -1.0f },
        1.7f, 0.25f, 0.8f, MAROON
    );

    // Wheels
    float wheelX[] = { -0.95f, 0.95f };
    float wheelZ[] = { -1.0f, 1.0f };

    for (int i = 0; i < 2; i++) {
        for (int j = 0; j < 2; j++) {
            float x = wheelX[i];
            float z = wheelZ[j];
            float y = 0.35f;

            DrawCylinderEx(
                (Vector3){ x - 0.15f, y, z },
                (Vector3){ x + 0.15f, y, z },
                0.38f, 0.38f, 12, BLACK
            );

            DrawCylinderEx(
                (Vector3){ x - 0.16f, y, z },
                (Vector3){ x + 0.16f, y, z },
                0.18f, 0.18f, 12, LIGHTGRAY
            );
        }
    }

    // Headlights
    DrawCube(
        (Vector3){ -0.6f, 0.7f, -1.52f },
        0.35f, 0.2f, 0.05f, YELLOW
    );

    DrawCube(
        (Vector3){ 0.6f, 0.7f, -1.52f },
        0.35f, 0.2f, 0.05f, YELLOW
    );

    rlPopMatrix();
}

// Draw roads
void drawRoads(void) {

    // Main road along Z axis
    DrawPlane(
        (Vector3){ 0, 0.02f, 0 },
        (Vector2){ 8, 50 },
        DARKGRAY
    );

    // Cross road along X axis
    DrawPlane(
        (Vector3){ 0, 0.025f, 0 },
        (Vector2){ 50, 8 },
        DARKGRAY
    );

    // White road edges along Z
    DrawCube(
        (Vector3){ -3.8f, 0.04f, 0 },
        0.12f, 0.03f, 50, WHITE
    );

    DrawCube(
        (Vector3){ 3.8f, 0.04f, 0 },
        0.12f, 0.03f, 50, WHITE
    );

    // White road edges along X
    DrawCube(
        (Vector3){ 0, 0.045f, -3.8f },
        50, 0.03f, 0.12f, WHITE
    );

    DrawCube(
        (Vector3){ 0, 0.045f, 3.8f },
        50, 0.03f, 0.12f, WHITE
    );

    // Yellow dashed center line along Z
    for (int z = -24; z <= 24; z += 4) {
        DrawCube(
            (Vector3){ 0, 0.06f, (float)z },
            0.15f, 0.04f, 2.0f, YELLOW
        );
    }

    // Yellow dashed center line along X
    for (int x = -24; x <= 24; x += 4) {
        DrawCube(
            (Vector3){ (float)x, 0.065f, 0 },
            2.0f, 0.04f, 0.15f, YELLOW
        );
    }
}

// Draw obstacles
void drawObstacles(Obstacle obstacles[], int obstacleCount) {
    for (int i = 0; i < obstacleCount; i++) {
        DrawCube(
            obstacles[i].position,
            obstacles[i].size.x,
            obstacles[i].size.y,
            obstacles[i].size.z,
            obstacles[i].color
        );
    }
}

// Draw world
void drawWorld(
    Camera3D camera,
    Player player,
    Obstacle obstacles[],
    int obstacleCount
) {
    BeginMode3D(camera);

    // Grass ground
    DrawPlane(
        (Vector3){ 0, 0, 0 },
        (Vector2){ 50, 50 },
        DARKGREEN
    );

    // Roads
    drawRoads();

    // Car
    drawCar(player);

    // Obstacles
    drawObstacles(obstacles, obstacleCount);

    // Tree foliage
    DrawSphere(
        (Vector3){ 4, 3, 4 },
        1,
        GREEN
    );

    EndMode3D();

    // HUD
    DrawText("MY GTA GAME", 20, 20, 30, BLACK);

    DrawText(
        TextFormat("Speed: %.1f", player.speed),
        20, 60, 20, BLACK
    );

    DrawFPS(20, 90);
}

// Main function
int main(void) {
    InitWindow(1280, 720, "My GTA Project");
    SetTargetFPS(60);

    Camera3D camera = createCamera();

    Player player = {
        .position = { 0, 0, 0 },
        .speed = 0.0f,
        .rotation = 0.0f
    };

    Obstacle obstacles[] = {
        {
            .position = { 4, 1, 4 },
            .size = { 1, 5, 1 },
            .color = BROWN
        }
    };

    int obstacleCount =
        sizeof(obstacles) / sizeof(obstacles[0]);

    while (!WindowShouldClose()) {
        updatePlayer(&player, obstacles, obstacleCount);

        BeginDrawing();

        ClearBackground(SKYBLUE);

        drawWorld(camera, player, obstacles, obstacleCount);

        EndDrawing();
    }

    CloseWindow();

    return 0;
}
