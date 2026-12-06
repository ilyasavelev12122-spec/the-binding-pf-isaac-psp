#include "raylib.h"
#include <vector>
#include <string>

const int TILE_SIZE = 40;
const int MAP_COLS = 20;
const int MAP_ROWS = 15;

// Структура локации
struct Room {
    int map[MAP_ROWS][MAP_COLS];
    Vector2 doorIn;
    Vector2 doorOut;
    Vector2 enemyStart;
};

std::vector<Room> rooms;
int currentRoomIndex = 0;
bool isTransitioning = false;
float transitionTimer = 0.0f;

Vector2 playerPos = { 100, 100 };
Vector2 elliePos = { 80, 100 };

// --- ПИКСЕЛЬ-АРТ (16x16) ---
// 0 - прозрачный, 1 - темный (контур), 2 - кожа, 3 - одежда (Джоэл), 4 - волосы, 5 - рюкзак
unsigned char joelSprite[16][16] = {
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,4,4,4,4,4,0,0,0,0,0,0,0},
    {0,0,0,4,4,4,4,4,4,4,0,0,0,0,0,0},
    {0,0,0,0,2,2,2,2,2,0,0,0,0,0,0,0},
    {0,0,0,0,2,1,2,1,2,0,0,0,0,0,0,0}, // Глаза
    {0,0,0,0,3,3,3,3,3,0,0,0,0,0,0,0},
    {0,0,0,3,3,3,3,3,3,3,3,0,0,0,0,0},
    {0,0,3,3,5,5,5,5,3,3,3,3,0,0,0,0}, // Рюкзак
    {0,0,3,3,5,5,5,5,3,3,3,3,0,0,0,0},
    {0,0,0,3,3,3,3,3,3,3,3,0,0,0,0,0},
    {0,0,0,0,3,3,3,3,3,0,0,0,0,0,0,0},
    {0,0,0,0,1,1,0,1,1,0,0,0,0,0,0,0}, // Ноги
    {0,0,0,0,1,1,0,1,1,0,0,0,0,0,0,0},
    {0,0,0,1,1,1,0,1,1,1,0,0,0,0,0,0}, // Ботинки
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

// 6 - одежда Элли (красная), 7 - волосы Элли (светлые)
unsigned char ellieSprite[16][16] = {
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,7,7,7,7,7,0,0,0,0,0,0,0},
    {0,0,0,7,7,7,7,7,7,7,0,0,0,0,0,0},
    {0,0,0,0,2,2,2,2,2,0,0,0,0,0,0,0},
    {0,0,0,0,2,1,2,1,2,0,0,0,0,0,0,0},
    {0,0,0,0,6,6,6,6,6,0,0,0,0,0,0,0},
    {0,0,0,6,6,6,6,6,6,6,6,0,0,0,0,0},
    {0,0,6,6,6,6,6,6,6,6,6,6,0,0,0,0},
    {0,0,6,6,6,6,6,6,6,6,6,6,0,0,0,0},
    {0,0,0,6,6,6,6,6,6,6,6,0,0,0,0,0},
    {0,0,0,0,6,6,6,6,6,0,0,0,0,0,0,0},
    {0,0,0,0,1,1,0,1,1,0,0,0,0,0,0,0},
    {0,0,0,0,1,1,0,1,1,0,0,0,0,0,0,0},
    {0,0,0,1,1,1,0,1,1,1,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

// 8 - грибная плоть (зараженный)
unsigned char infectedSprite[16][16] = {
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,8,8,8,8,8,0,0,0,0,0,0,0},
    {0,0,0,8,8,8,8,8,8,8,0,0,0,0,0,0},
    {0,0,0,8,8,8,8,8,8,8,0,0,0,0,0,0},
    {0,0,0,8,8,1,1,8,8,8,0,0,0,0,0,0},
    {0,0,0,8,8,1,1,8,8,8,0,0,0,0,0,0},
    {0,0,8,8,8,8,8,8,8,8,8,8,0,0,0,0},
    {0,0,8,8,8,8,8,8,8,8,8,8,0,0,0,0},
    {0,0,8,8,8,8,8,8,8,8,8,8,0,0,0,0},
    {0,0,0,8,8,8,8,8,8,8,8,0,0,0,0,0},
    {0,0,0,0,8,8,8,8,8,0,0,0,0,0,0,0},
    {0,0,0,0,8,8,0,8,8,0,0,0,0,0,0,0},
    {0,0,0,0,8,8,0,8,8,0,0,0,0,0,0,0},
    {0,0,0,8,8,8,0,8,8,8,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

// Функция отрисовки спрайта (масштабируем 16x16 в 40x40)
void DrawSprite(unsigned char sprite[16][16], float x, float y, float scale) {
    for (int row = 0; row < 16; row++) {
        for (int col = 0; col < 16; col++) {
            int pixel = sprite[row][col];
            if (pixel != 0) {
                Color c = WHITE;
                if (pixel == 1) c = BLACK;       // Контур
                else if (pixel == 2) c = (Color){ 245, 203, 167, 255 }; // Кожа
                else if (pixel == 3) c = (Color){ 40, 80, 40, 255 };    // Одежда Джоэла
                else if (pixel == 4) c = (Color){ 80, 50, 30, 255 };    // Волосы Джоэла
                else if (pixel == 5) c = (Color){ 100, 60, 20, 255 };   // Рюкзак
                else if (pixel == 6) c = (Color){ 200, 50, 50, 255 };   // Одежда Элли
                else if (pixel == 7) c = (Color){ 200, 150, 100, 255 }; // Волосы Элли
                else if (pixel == 8) c = (Color){ 150, 150, 120, 255 }; // Грибница

                DrawRectangle(x + col * scale, y + row * scale, scale, scale, c);
            }
        }
    }
}

void LoadRooms() {
    Room room1, room2;

    int map1[MAP_ROWS][MAP_COLS] = {
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,0,0,1,1,1,0,0,0,0,0,0,0,0,1,1,1,0,0,1},
        {1,0,0,1,0,1,0,0,0,0,0,0,0,0,1,0,1,0,0,1},
        {1,0,0,1,0,1,0,0,0,0,0,0,0,0,1,0,1,0,0,1},
        {1,0,0,1,1,1,0,0,0,0,0,0,0,0,1,1,1,0,0,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,0,0,0,0,0,0,1,1,1,1,1,0,0,0,0,0,0,0,1},
        {1,0,0,0,0,0,0,1,0,0,0,1,0,0,0,0,0,0,0,1},
        {1,0,0,0,0,0,0,1,0,3,0,1,0,0,0,0,0,0,0,1},
        {1,0,0,0,0,0,0,1,0,0,0,1,0,0,0,0,0,0,0,1},
        {1,0,0,0,0,0,0,1,1,1,1,1,0,0,0,0,0,0,0,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
    };
    for(int y=0; y<MAP_ROWS; y++) for(int x=0; x<MAP_COLS; x++) room1.map[y][x] = map1[y][x];
    room1.doorOut = { 9 * TILE_SIZE + 20, 10 * TILE_SIZE + 20 };
    room1.doorIn = { 100, 100 };
    room1.enemyStart = { 500, 400 };

    int map2[MAP_ROWS][MAP_COLS] = {
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,0,0,1,1,0,0,0,0,0,0,0,0,0,0,1,1,0,0,1},
        {1,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,1},
        {1,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,1},
        {1,0,0,1,1,0,0,0,0,0,0,0,0,0,0,1,1,0,0,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,0,0,0,0,0,0,1,1,1,1,1,0,0,0,0,0,0,0,1},
        {1,0,0,0,0,0,0,1,0,0,0,1,0,0,0,0,0,0,0,1},
        {1,3,0,0,0,0,0,1,0,0,0,1,0,0,0,0,0,0,0,1},
        {1,0,0,0,0,0,0,1,0,0,0,1,0,0,0,0,0,0,0,1},
        {1,0,0,0,0,0,0,1,1,1,1,1,0,0,0,0,0,0,0,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
    };
    for(int y=0; y<MAP_ROWS; y++) for(int x=0; x<MAP_COLS; x++) room2.map[y][x] = map2[y][x];
    room2.doorIn = { 2 * TILE_SIZE, 10 * TILE_SIZE };
    room2.doorOut = { 18 * TILE_SIZE, 2 * TILE_SIZE };
    room2.enemyStart = { 600, 200 };

    rooms.push_back(room1);
    rooms.push_back(room2);
}

int main() {
    InitWindow(800, 600, "The Last of Us 2D - Pixel Art");
    SetTargetFPS(60);

    LoadRooms();

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        if (!isTransitioning) {
            // Движение
            if (IsKeyDown(KEY_W)) playerPos.y -= 150 * dt;
            if (IsKeyDown(KEY_S)) playerPos.y += 150 * dt;
            if (IsKeyDown(KEY_A)) playerPos.x -= 150 * dt;
            if (IsKeyDown(KEY_D)) playerPos.x += 150 * dt;

            // Коллизии со стенами (упрощенно)
            Room& currentRoom = rooms[currentRoomIndex];
            int gridX = (int)(playerPos.x + 20) / TILE_SIZE;
            int gridY = (int)(playerPos.y + 20) / TILE_SIZE;
            if (currentRoom.map[gridY][gridX] == 1) {
                // Откат
                if (IsKeyDown(KEY_W)) playerPos.y += 5;
                if (IsKeyDown(KEY_S)) playerPos.y -= 5;
                if (IsKeyDown(KEY_A)) playerPos.x += 5;
                if (IsKeyDown(KEY_D)) playerPos.x -= 5;
            }

            // Переход через дверь
            if (CheckCollisionPointRec(playerPos, (Rectangle){ currentRoom.doorOut.x - 20, currentRoom.doorOut.y - 20, 60, 60 })) {
                isTransitioning = true;
                transitionTimer = 0.0f;
            }
        }

        if (isTransitioning) {
            transitionTimer += dt;
            if (transitionTimer > 1.0f) {
                isTransitioning = false;
                currentRoomIndex = (currentRoomIndex + 1) % rooms.size();
                playerPos = rooms[currentRoomIndex].doorIn;
                elliePos = playerPos;
            }
        }

        // Элли следует за игроком
        float dx = playerPos.x - elliePos.x;
        float dy = playerPos.y - elliePos.y;
        float dist = sqrtf(dx*dx + dy*dy);
        if (dist > 50) {
            elliePos.x += (dx / dist) * 140 * dt;
            elliePos.y += (dy / dist) * 140 * dt;
        }

        BeginDrawing();
        ClearBackground((Color){ 15, 15, 15, 255 });

        if (isTransitioning) {
            float alpha = (transitionTimer < 0.5f) ? (transitionTimer * 2) : (2 - transitionTimer * 2);
            DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, alpha));
            DrawText("LOADING...", 300, 280, 40, DARKGRAY);
        } else {
            Room& currentRoom = rooms[currentRoomIndex];
            for (int y = 0; y < MAP_ROWS; y++) {
                for (int x = 0; x < MAP_COLS; x++) {
                    if (currentRoom.map[y][x] == 1) {
                        DrawRectangle(x * TILE_SIZE, y * TILE_SIZE, TILE_SIZE, TILE_SIZE, (Color){ 30, 30, 30, 255 });
                        DrawRectangleLines(x * TILE_SIZE, y * TILE_SIZE, TILE_SIZE, TILE_SIZE, (Color){ 50, 50, 50, 255 });
                    } else if (currentRoom.map[y][x] == 3) {
                        DrawRectangle(x * TILE_SIZE, y * TILE_SIZE, TILE_SIZE, TILE_SIZE, BLACK);
                        DrawRectangleLines(x * TILE_SIZE, y * TILE_SIZE, TILE_SIZE, TILE_SIZE, DARKGRAY);
                    }
                }
            }

            // Отрисовка персонажей
            DrawSprite(infectedSprite, currentRoom.enemyStart.x, currentRoom.enemyStart.y, 2.5f);
            DrawSprite(ellieSprite, elliePos.x, elliePos.y, 2.5f);
            DrawSprite(joelSprite, playerPos.x, playerPos.y, 2.5f);
        }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
