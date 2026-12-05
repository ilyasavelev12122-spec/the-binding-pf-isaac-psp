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

typedef struct { float x, y; float vy; int isGrounded; } Player;
Player player = { 100.0f, 200.0f, 0.0f, 1 };

// 0 - шип, 1 - блок, 2 - платформа
typedef struct { float x, y; float w, h; int type; int active; } Obstacle;
#define MAX_OBSTACLES 50
Obstacle obstacles[MAX_OBSTACLES];
int obstacleCount = 0;

float gameSpeed = 6.0f;
int score = 0;
int gameOver = 0;
int win = 0;
int stars = 0; 
int currentChunk = 0;
int totalChunks = 10; 

// Быстрая отрисовка прямоугольника
void drawRect(int x, int y, int w, int h, unsigned int color) {
    if (x >= SCREEN_W || y >= SCREEN_H || x + w <= 0 || y + h <= 0) return;
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > SCREEN_W) w = SCREEN_W - x;
    if (y + h > SCREEN_H) h = SCREEN_H - y;
    
    unsigned int *ptr = &frameBuffer[y * BUF_WIDTH + x];
    for (int i = 0; i < h; i++) {
        for (int j = 0; j < w; j++) ptr[j] = color;
        ptr += BUF_WIDTH;
    }
}

// Отрисовка треугольника (для шипов)
void drawTriangle(float x, float y, int size, unsigned int color) {
    for (int i = 0; i < size; i++) {
        for (int j = 0; j <= i; j++) {
            int px = (int)x + (size / 2) - (i / 2) + j;
            int py = (int)y + i;
            if (px >= 0 && px < SCREEN_W && py >= 0 && py < SCREEN_H) {
                frameBuffer[py * BUF_WIDTH + px] = color;
            }
        }
    }
}

int checkCollision(float x1, float y1, float w1, float h1, float x2, float y2, float w2, float h2) {
    return (x1 < x2 + w2 && x1 + w1 > x2 && y1 < y2 + h2 && y1 + h1 > y2);
}

void addObstacle(float x, float y, float w, float h, int type) {
    if (obstacleCount < MAX_OBSTACLES) {
        obstacles[obstacleCount].x = x;
        obstacles[obstacleCount].y = y;
        obstacles[obstacleCount].w = w;
        obstacles[obstacleCount].h = h;
        obstacles[obstacleCount].type = type;
        obstacles[obstacleCount].active = 1;
        obstacleCount++;
    }
}

// Фиксированная генерация чанков
void generateChunk(int chunkIndex) {
    obstacleCount = 0;
    // Запас 200 пикселей, чтобы объекты появлялись далеко за экраном
    float startX = SCREEN_W + 200.0f; 

    if (chunkIndex % 3 == 0) {
        // Чанк 1: Одиночные шипы
        addObstacle(startX, 220, 20, 20, 1);
        addObstacle(startX + 150, 220, 20, 20, 1);
        addObstacle(startX + 300, 220, 20, 20, 1);
        addObstacle(startX + 450, 220, 20, 20, 1);
    } 
    else if (chunkIndex % 3 == 1) {
        // Чанк 2: Блоки и шипы
        addObstacle(startX, 200, 40, 40, 2);
        addObstacle(startX + 40, 220, 20, 20, 1);
        addObstacle(startX + 250, 200, 40, 40, 2);
        addObstacle(startX + 250, 160, 40, 40, 2); 
        addObstacle(startX + 450, 220, 20, 20, 1);
    } 
    else {
        // Чанк 3: Платформы
        addObstacle(startX, 150, 80, 20, 3);
        addObstacle(startX + 250, 150, 80, 20, 3);
        addObstacle(startX + 500, 150, 80, 20, 3);
    }
}

int main() {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    
    generateChunk(0);

    SceCtrlData pad;
    int jumpReleased = 1;

    while (1) {
        sceCtrlReadBufferPositive(&pad, 1);
        
        // ФОН: Темно-синий (для контраста)
        for (int i = 0; i < BUF_WIDTH * SCREEN_H; i++) frameBuffer[i] = 0xFF0A0A2A;

        if (!gameOver && !win) {
            // ФИЗИКА
            if ((pad.Buttons & PSP_CTRL_CROSS) && player.isGrounded && jumpReleased) {
                player.vy = -9.0f; 
                player.isGrounded = 0; 
                jumpReleased = 0;
            }
            if (!(pad.Buttons & PSP_CTRL_CROSS)) jumpReleased = 1;

            player.vy += 0.7f; 
            player.y += player.vy;

            // Земля
            player.isGrounded = 0;
            if (player.y >= 220.0f) {
                player.y = 220.0f; player.vy = 0.0f; player.isGrounded = 1;
            }

            // КОЛЛИЗИИ
            for (int i = 0; i < obstacleCount; i++) {
                if (obstacles[i].active) {
                    if (obstacles[i].type == 2 || obstacles[i].type == 3) {
                        if (checkCollision(player.x + 2, player.y + 2, 24, 24, obstacles[i].x, obstacles[i].y, obstacles[i].w, obstacles[i].h)) {
                            if (player.vy >= 0 && (player.y + 24) <= (obstacles[i].y + 20)) {
                                player.y = obstacles[i].y - 28;
                                player.vy = 0.0f;
                                player.isGrounded = 1;
                            } else {
                                gameOver = 1;
                            }
                        }
                    } else if (obstacles[i].type == 1) {
                        if (checkCollision(player.x + 6, player.y + 6, 16, 20, obstacles[i].x + 4, obstacles[i].y + 4, obstacles[i].w - 8, obstacles[i].h - 4)) {
                            gameOver = 1;
                        }
                    }
                }
            }

            // ДВИЖЕНИЕ
            for (int i = 0; i < obstacleCount; i++) {
                obstacles[i].x -= gameSpeed;
            }
            
            // СМЕНА ЧАНКА
            int allPassed = 1;
            for (int i = 0; i < obstacleCount; i++) {
                if (obstacles[i].active && obstacles[i].x > -50) {
                    allPassed = 0; break;
                }
            }
            
            if (allPassed) {
                currentChunk++;
                if (currentChunk >= totalChunks) {
                    win = 1;
                } else {
                    generateChunk(currentChunk);
                }
            }
            
            score += 1;
            if (score % 300 == 0) gameSpeed += 0.05f;
            
        } else if (gameOver) {
            drawRect(0, 0, SCREEN_W, SCREEN_H, 0x88FF0000);
            if (pad.Buttons & PSP_CTRL_START) {
                gameOver = 0; score = 0; player.y = 200.0f; player.vy = 0.0f; player.isGrounded = 1;
                currentChunk = 0; gameSpeed = 6.0f;
                generateChunk(0);
            }
        } else if (win) {
            drawRect(0, 0, SCREEN_W, SCREEN_H, 0x8800FF00);
            stars++; 
            if (pad.Buttons & PSP_CTRL_START) {
                win = 0; score = 0; player.y = 200.0f; player.vy = 0.0f; player.isGrounded = 1;
                currentChunk = 0; gameSpeed = 6.0f;
                generateChunk(0);
            }
        }

        // ЗЕМЛЯ
        drawRect(0, 240, SCREEN_W, 32, 0xFF0000AA);
        drawRect(0, 240, SCREEN_W, 2, 0xFF00FFFF);

        // ИГРОК
        int px = (int)player.x;
        int py = (int)player.y;
        
        drawRect(px + 4, py + 4, 28, 28, 0x44000000);
        drawRect(px, py, 28, 28, 0xFF000000);
        drawRect(px + 2, py + 2, 24, 24, 0xFF00FF00);
        drawRect(px + 6, py + 6, 16, 16, 0xFF000000);
        drawRect(px + 8, py + 8, 12, 12, 0xFF00FF00);
        
        drawRect(px + 16, py + 12, 5, 6, 0xFF000000);
        drawRect(px + 20, py + 12, 5, 6, 0xFF000000);
        drawRect(px + 17, py + 13, 2, 2, 0xFFFFFFFF);
        drawRect(px + 21, py + 13, 2, 2, 0xFFFFFFFF);

        // ПРЕПЯТСТВИЯ
        for (int i = 0; i < obstacleCount; i++) {
            if (obstacles[i].active) {
                if (obstacles[i].type == 1) { 
                    // Шип (Красный треугольник с белой обводкой)
                    drawTriangle(obstacles[i].x - 2, obstacles[i].y - 2, 24, 0xFFFFFFFF);
                    drawTriangle(obstacles[i].x, obstacles[i].y, 20, 0xFFFF0000);
                } 
                else if (obstacles[i].type == 2) { 
                    // Блок (Синий с белой обводкой)
                    drawRect(obstacles[i].x - 2, obstacles[i].y - 2, obstacles[i].w + 4, obstacles[i].h + 4, 0xFFFFFFFF);
                    drawRect(obstacles[i].x, obstacles[i].y, obstacles[i].w, obstacles[i].h, 0xFF000000);
                    drawRect(obstacles[i].x + 2, obstacles[i].y + 2, obstacles[i].w - 4, obstacles[i].h - 4, 0xFF0088FF);
                } 
                else if (obstacles[i].type == 3) { 
                    // Платформа (Синяя с белой обводкой)
                    drawRect(obstacles[i].x - 2, obstacles[i].y - 2, obstacles[i].w + 4, obstacles[i].h + 4, 0xFFFFFFFF);
                    drawRect(obstacles[i].x, obstacles[i].y, obstacles[i].w, obstacles[i].h, 0xFF000000);
                    drawRect(obstacles[i].x + 2, obstacles[i].y + 2, obstacles[i].w - 4, obstacles[i].h - 4, 0xFF0088FF);
                }
            }
        }

        // ИНТЕРФЕЙС
        // Прогресс-бар на самом верху (длинная полоска)
        drawRect(0, 0, SCREEN_W, 6, 0xFF333333); // Фон бара
        float progress = (float)currentChunk / totalChunks;
        drawRect(0, 0, (int)(SCREEN_W * progress), 6, 0xFF00FF00); // Заполнение

        // Звезды (в правом верхнем углу, чуть ниже бара)
        for (int i = 0; i < stars; i++) {
            drawRect(SCREEN_W - 20 - (i * 15), 15, 10, 10, 0xFFFFFF00);
        }

        sceDisplaySetFrameBuf(frameBuffer, BUF_WIDTH, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
        sceDisplayWaitVblankStart();
    }
    return 0;
}
