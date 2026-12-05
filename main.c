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

// Один буфер для рисования
unsigned int __attribute__((aligned(16))) frameBuffer[BUF_WIDTH * SCREEN_H];

// Игрок
typedef struct { float x, y; float vy; int isGrounded; } Player;
Player player = { 100.0f, 200.0f, 0.0f, 1 };

// Препятствия
typedef struct { float x, y; float w, h; int type; int active; } Obstacle;
#define MAX_OBSTACLES 12
Obstacle obstacles[MAX_OBSTACLES];

float gameSpeed = 5.0f;
int score = 0;
int gameOver = 0;
float spawnTimer = 0.0f;

// Быстрая отрисовка прямоугольника
void drawRect(int x, int y, int w, int h, unsigned int color) {
    if (x >= SCREEN_W || y >= SCREEN_H || x + w <= 0 || y + h <= 0) return;
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > SCREEN_W) w = SCREEN_W - x;
    if (y + h > SCREEN_H) h = SCREEN_H - y;
    
    unsigned int *ptr = &frameBuffer[y * BUF_WIDTH + x];
    for (int i = 0; i < h; i++) {
        for (int j = 0; j < w; j++) {
            ptr[j] = color;
        }
        ptr += BUF_WIDTH;
    }
}

int checkCollision(float x1, float y1, float w1, float h1, float x2, float y2, float w2, float h2) {
    return (x1 < x2 + w2 && x1 + w1 > x2 && y1 < y2 + h2 && y1 + h1 > y2);
}

void spawnObstacle() {
    for (int i = 0; i < MAX_OBSTACLES; i++) {
        if (!obstacles[i].active) {
            int type = rand() % 3; // 0 - шип, 1 - блок, 2 - платформа
            
            if (type == 0) { // Шип (треугольник, но рисуем как блок для оптимизации)
                obstacles[i].x = SCREEN_W + 20; obstacles[i].y = 220;
                obstacles[i].w = 20; obstacles[i].h = 20; obstacles[i].type = 1;
            } else if (type == 1) { // Блок
                obstacles[i].x = SCREEN_W + 20; obstacles[i].y = 200;
                obstacles[i].w = 20; obstacles[i].h = 20; obstacles[i].type = 2;
            } else if (type == 2) { // Платформа
                obstacles[i].x = SCREEN_W + 20; obstacles[i].y = 150;
                obstacles[i].w = 60; obstacles[i].h = 10; obstacles[i].type = 3;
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
        
        // Быстрая заливка фона (однотонный цвет, без циклов for)
        // Используем memset для скорости
        for (int i = 0; i < BUF_WIDTH * SCREEN_H; i++) frameBuffer[i] = 0xFF1A0033;

        if (!gameOver) {
            if ((pad.Buttons & PSP_CTRL_CROSS) && player.isGrounded && jumpReleased) {
                player.vy = -9.0f; player.isGrounded = 0; jumpReleased = 0;
            }
            if (!(pad.Buttons & PSP_CTRL_CROSS)) jumpReleased = 1;

            player.vy += 0.6f;
            player.y += player.vy;

            player.isGrounded = 0;
            if (player.y >= 220.0f) {
                player.y = 220.0f; player.vy = 0.0f; player.isGrounded = 1;
            }

            // Коллизии
            for (int i = 0; i < MAX_OBSTACLES; i++) {
                if (obstacles[i].active) {
                    if (obstacles[i].type == 3) { // Платформа
                        if (checkCollision(player.x + 4, player.y + 24, 20, 4, obstacles[i].x, obstacles[i].y, obstacles[i].w, obstacles[i].h)) {
                            if (player.vy >= 0) {
                                player.y = obstacles[i].y - 28; player.vy = 0.0f; player.isGrounded = 1;
                            }
                        }
                    } else if (obstacles[i].type == 1 || obstacles[i].type == 2) { // Убивают
                        if (checkCollision(player.x + 4, player.y + 4, 20, 20, obstacles[i].x, obstacles[i].y, obstacles[i].w, obstacles[i].h)) {
                            gameOver = 1;
                        }
                    }
                }
            }

            // Движение
            spawnTimer += 1.0f;
            if (spawnTimer > 70.0f) { spawnObstacle(); spawnTimer = 0.0f; gameSpeed += 0.05f; }

            for (int i = 0; i < MAX_OBSTACLES; i++) {
                if (obstacles[i].active) {
                    obstacles[i].x -= gameSpeed;
                    if (obstacles[i].x < -60) { obstacles[i].active = 0; score += 10; }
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

        // Земля
        drawRect(0, 240, SCREEN_W, 32, 0xFF0000AA);
        drawRect(0, 240, SCREEN_W, 2, 0xFF00FFFF); // Неоновая линия

        // Игрок (Простой желтый квадрат с черным контуром)
        drawRect((int)player.x, (int)player.y, 28, 28, 0xFF000000);
        drawRect((int)player.x + 2, (int)player.y + 2, 24, 24, 0xFFFFD700);
        
        // Глаза
        drawRect((int)player.x + 16, (int)player.y + 8, 6, 6, 0xFFFFFFFF);
        drawRect((int)player.x + 18, (int)player.y + 10, 4, 4, 0xFF000000);

        // Препятствия
        for (int i = 0; i < MAX_OBSTACLES; i++) {
            if (obstacles[i].active) {
                if (obstacles[i].type == 1) { // Шип (рисуем как блок с обводкой)
                    drawRect(obstacles[i].x, obstacles[i].y, obstacles[i].w, obstacles[i].h, 0xFF000000);
                    drawRect(obstacles[i].x + 2, obstacles[i].y + 2, obstacles[i].w - 4, obstacles[i].h - 4, 0xFF00FFFF);
                } else if (obstacles[i].type == 2) { // Блок
                    drawRect(obstacles[i].x, obstacles[i].y, obstacles[i].w, obstacles[i].h, 0xFF000000);
                    drawRect(obstacles[i].x + 2, obstacles[i].y + 2, obstacles[i].w - 4, obstacles[i].h - 4, 0xFF00FFFF);
                } else if (obstacles[i].type == 3) { // Платформа
                    drawRect(obstacles[i].x, obstacles[i].y, obstacles[i].w, obstacles[i].h, 0xFF000000);
                    drawRect(obstacles[i].x, obstacles[i].y + 2, obstacles[i].w, obstacles[i].h - 4, 0xFF00FFFF);
                }
            }
        }

        // Счет
        drawRect(10, 10, score, 5, 0xFF00FF00);

        sceDisplaySetFrameBuf(frameBuffer, BUF_WIDTH, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
        sceDisplayWaitVblankStart();
    }
    return 0;
}
