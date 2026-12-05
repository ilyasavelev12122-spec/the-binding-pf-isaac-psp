#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <math.h>
#include <stdlib.h>
#include <time.h>

PSP_MODULE_INFO("GeometryDashPSP", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define SCREEN_W 480
#define SCREEN_H 272
#define BUF_WIDTH 512

unsigned int __attribute__((aligned(16))) frameBuffer[BUF_WIDTH * SCREEN_H];

// Игрок
typedef struct { float x, y; float vy; int isGrounded; } Player;
Player player = { 100.0f, 200.0f, 0.0f, 1 };

// Препятствия (0 - пусто, 1 - шип, 2 - блок, 3 - платформа)
typedef struct { float x, y; float w, h; int type; int active; } Obstacle;

#define MAX_OBSTACLES 15
Obstacle obstacles[MAX_OBSTACLES];

float gameSpeed = 5.0f;
int score = 0;
int gameOver = 0;
float spawnTimer = 0.0f;

void drawRect(int x, int y, int w, int h, unsigned int color) {
    for (int i = y; i < y + h; i++) {
        for (int j = x; j < x + w; j++) {
            if (i >= 0 && i < SCREEN_H && j >= 0 && j < SCREEN_W) {
                frameBuffer[i * BUF_WIDTH + j] = color;
            }
        }
    }
}

int checkCollision(float x1, float y1, float w1, float h1, float x2, float y2, float w2, float h2) {
    return (x1 < x2 + w2 && x1 + w1 > x2 && y1 < y2 + h2 && y1 + h1 > y2);
}

void spawnObstacle() {
    for (int i = 0; i < MAX_OBSTACLES; i++) {
        if (!obstacles[i].active) {
            int type = rand() % 4; // 0,1 - шипы, 2 - блок, 3 - платформа
            
            if (type == 0) { // Одиночный шип
                obstacles[i].x = SCREEN_W + 20;
                obstacles[i].y = 220;
                obstacles[i].w = 20;
                obstacles[i].h = 20;
                obstacles[i].type = 1;
            } else if (type == 1) { // Двойной шип
                obstacles[i].x = SCREEN_W + 20;
                obstacles[i].y = 220;
                obstacles[i].w = 40;
                obstacles[i].h = 20;
                obstacles[i].type = 1;
            } else if (type == 2) { // Блок (квадрат)
                obstacles[i].x = SCREEN_W + 20;
                obstacles[i].y = 200;
                obstacles[i].w = 20;
                obstacles[i].h = 20;
                obstacles[i].type = 2;
            } else if (type == 3) { // Платформа (длинная)
                obstacles[i].x = SCREEN_W + 20;
                obstacles[i].y = 160;
                obstacles[i].w = 60;
                obstacles[i].h = 10;
                obstacles[i].type = 3;
            }
            obstacles[i].active = 1;
            break;
        }
    }
}

int main() {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    srand(time(NULL));
    
    for (int i = 0; i < MAX_OBSTACLES; i++) obstacles[i].active = 0;

    SceCtrlData pad;
    int jumpReleased = 1;

    while (1) {
        sceCtrlReadBufferPositive(&pad, 1);
        
        for (int i = 0; i < BUF_WIDTH * SCREEN_H; i++) frameBuffer[i] = 0xFF1A1A2E;

        if (!gameOver) {
            // 1. Физика и прыжок
            if ((pad.Buttons & PSP_CTRL_CROSS) && player.isGrounded && jumpReleased) {
                player.vy = -9.0f;
                player.isGrounded = 0;
                jumpReleased = 0;
            }
            if (!(pad.Buttons & PSP_CTRL_CROSS)) jumpReleased = 1;

            player.vy += 0.6f;
            player.y += player.vy;

            // 2. Коллизии с землей и платформами
            player.isGrounded = 0;
            if (player.y >= 220.0f) { // Земля
                player.y = 220.0f;
                player.vy = 0.0f;
                player.isGrounded = 1;
            }

            for (int i = 0; i < MAX_OBSTACLES; i++) {
                if (obstacles[i].active) {
                    // Проверка на платформу (тип 3)
                    if (obstacles[i].type == 3) {
                        // Если игрок падает сверху на платформу
                        if (checkCollision(player.x + 4, player.y + 24, 20, 4, obstacles[i].x, obstacles[i].y, obstacles[i].w, obstacles[i].h)) {
                            if (player.vy >= 0) {
                                player.y = obstacles[i].y - 28;
                                player.vy = 0.0f;
                                player.isGrounded = 1;
                            }
                        }
                    }
                }
            }

            // 3. Движение препятствий и спавн
            spawnTimer += 1.0f;
            if (spawnTimer > 70.0f) { // Спавн чуть чаще
                spawnObstacle();
                spawnTimer = 0.0f;
                gameSpeed += 0.05f;
            }

            for (int i = 0; i < MAX_OBSTACLES; i++) {
                if (obstacles[i].active) {
                    obstacles[i].x -= gameSpeed;
                    
                    if (obstacles[i].x < -60) {
                        obstacles[i].active = 0;
                        score += 10;
                    }

                    // Смерть от шипов или блоков (типы 1 и 2)
                    if (obstacles[i].type == 1 || obstacles[i].type == 2) {
                        if (checkCollision(player.x + 4, player.y + 4, 20, 20, obstacles[i].x, obstacles[i].y, obstacles[i].w, obstacles[i].h)) {
                            gameOver = 1;
                        }
                    }
                }
            }
        } else {
            drawRect(0, 0, SCREEN_W, SCREEN_H, 0x88FF0000);
            if (pad.Buttons & PSP_CTRL_START) {
                gameOver = 0; score = 0; gameSpeed = 5.0f;
                player.y = 200.0f; player.vy = 0.0f; player.isGrounded = 1;
                for (int i = 0; i < MAX_OBSTACLES; i++) obstacles[i].active = 0;
            }
        }

        // 4. Отрисовка
        drawRect(0, 240, SCREEN_W, SCREEN_H - 240, 0xFF444444); // Земля
        
        // Отрисовка игрока
        drawRect((int)player.x, (int)player.y, 28, 28, 0xFF000000);
        drawRect((int)player.x + 2, (int)player.y + 2, 24, 24, 0xFFFFD700);
        drawRect((int)player.x + 16, (int)player.y + 8, 6, 6, 0xFFFFFFFF);
        drawRect((int)player.x + 18, (int)player.y + 10, 4, 4, 0xFF000000);

        // Отрисовка препятствий
        for (int i = 0; i < MAX_OBSTACLES; i++) {
            if (obstacles[i].active) {
                if (obstacles[i].type == 1) { // Шипы (треугольники)
                    for (int y = 0; y < obstacles[i].h; y++) {
                        for (int x = 0; x < obstacles[i].w; x++) {
                            // Для двойных шипов рисуем два треугольника
                            int localX = x;
                            if (obstacles[i].w == 40 && x >= 20) localX = x - 20;
                            
                            if (localX <= y && localX >= 20 - y - 1) {
                                int px = obstacles[i].x + x;
                                int py = obstacles[i].y + y;
                                if (px >= 0 && px < SCREEN_W && py >= 0 && py < SCREEN_H) {
                                    frameBuffer[py * BUF_WIDTH + px] = 0xFFCCCCCC;
                                }
                            }
                        }
                    }
                } else if (obstacles[i].type == 2) { // Блок (квадрат)
                    drawRect(obstacles[i].x, obstacles[i].y, obstacles[i].w, obstacles[i].h, 0xFFAAAAAA);
                    drawRect(obstacles[i].x + 2, obstacles[i].y + 2, obstacles[i].w - 4, obstacles[i].h - 4, 0xFF666666);
                } else if (obstacles[i].type == 3) { // Платформа
                    drawRect(obstacles[i].x, obstacles[i].y, obstacles[i].w, obstacles[i].h, 0xFF888888);
                    drawRect(obstacles[i].x, obstacles[i].y, obstacles[i].w, 2, 0xFFCCCCCC); // Блик
                }
            }
        }

        // Индикатор счета (полоска)
        drawRect(10, 10, score, 10, 0xFFFFFFFF);

        sceDisplaySetFrameBuf(frameBuffer, BUF_WIDTH, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
        sceDisplayWaitVblankStart();
    }
    return 0;
}
