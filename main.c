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
#define MAX_OBSTACLES 30
Obstacle obstacles[MAX_OBSTACLES];
int obstacleCount = 0;

float gameSpeed = 6.0f;
int score = 0;
int gameOver = 0;
int win = 0;
int stars = 0; // Счетчик звезд
int currentChunk = 0;
int totalChunks = 10; // Всего 10 чанков (около 150 секунд игры)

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

// Генератор одного 15-секундного чанка
void generateChunk(int chunkIndex) {
    obstacleCount = 0;
    float startX = SCREEN_W + 50.0f; // Начинаем спавнить за экраном
    
    // В каждом чанке генерируем 4-5 паттернов
    int patternsInChunk = 5;
    for (int i = 0; i < patternsInChunk; i++) {
        int pattern = rand() % 5; // 5 видов паттернов

        if (pattern == 0) { // Одиночный шип
            addObstacle(startX, 220, 20, 20, 1);
        } 
        else if (pattern == 1) { // Блок для прыжка
            addObstacle(startX, 200, 40, 40, 2);
            addObstacle(startX + 20, 220, 20, 20, 1);
        } 
        else if (pattern == 2) { // Двойной шип
            addObstacle(startX, 220, 20, 20, 1);
            addObstacle(startX + 20, 220, 20, 20, 1);
        } 
        else if (pattern == 3) { // Высокая платформа
            addObstacle(startX, 140, 80, 20, 3);
            addObstacle(startX + 20, 220, 20, 20, 1);
        } 
        else if (pattern == 4) { // Лесенка
            addObstacle(startX, 200, 40, 40, 2);
            addObstacle(startX + 60, 160, 40, 40, 2);
            addObstacle(startX + 60, 200, 40, 40, 2);
        }

        startX += 150.0f; // Расстояние между паттернами
    }
}

int main() {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    srand(time(NULL));
    
    generateChunk(currentChunk);

    SceCtrlData pad;
    int jumpReleased = 1;

    while (1) {
        sceCtrlReadBufferPositive(&pad, 1);
        
        // Фон
        for (int i = 0; i < BUF_WIDTH * SCREEN_H; i++) frameBuffer[i] = 0xFF1A0033;

        if (!gameOver && !win) {
            // Физика
            if ((pad.Buttons & PSP_CTRL_CROSS) && player.isGrounded && jumpReleased) {
                player.vy = -9.0f; player.isGrounded = 0; jumpReleased = 0;
            }
            if (!(pad.Buttons & PSP_CTRL_CROSS)) jumpReleased = 1;

            player.vy += 0.6f;
            player.y += player.vy;

            // Земля
            player.isGrounded = 0;
            if (player.y >= 220.0f) {
                player.y = 220.0f; player.vy = 0.0f; player.isGrounded = 1;
            }

            // Коллизии
            for (int i = 0; i < obstacleCount; i++) {
                if (obstacles[i].active) {
                    if (obstacles[i].type == 2 || obstacles[i].type == 3) {
                        if (checkCollision(player.x + 2, player.y + 2, 24, 24, obstacles[i].x, obstacles[i].y, obstacles[i].w, obstacles[i].h)) {
                            if (player.vy >= 0 && (player.y + 24) <= (obstacles[i].y + 15)) {
                                player.y = obstacles[i].y - 28;
                                player.vy = 0.0f;
                                player.isGrounded = 1;
                            } else {
                                gameOver = 1;
                            }
                        }
                    } else if (obstacles[i].type == 1) {
                        if (checkCollision(player.x + 4, player.y + 4, 20, 20, obstacles[i].x, obstacles[i].y, obstacles[i].w, obstacles[i].h)) {
                            gameOver = 1;
                        }
                    }
                }
            }

            // Движение препятствий
            for (int i = 0; i < obstacleCount; i++) {
                obstacles[i].x -= gameSpeed;
            }
            
            // Проверка, прошел ли игрок чанк (все препятствия ушли за экран)
            int allPassed = 1;
            for (int i = 0; i < obstacleCount; i++) {
                if (obstacles[i].active && obstacles[i].x > -50) {
                    allPassed = 0;
                    break;
                }
            }
            
            // Если все препятствия ушли — загружаем следующий чанк
            if (allPassed) {
                currentChunk++;
                if (currentChunk >= totalChunks) {
                    win = 1; // Уровень пройден
                } else {
                    generateChunk(currentChunk); // Генерируем новый чанк
                }
            }
            
            score += 1;
            if (score % 300 == 0) gameSpeed += 0.1f; // Постепенное ускорение
            
        } else if (gameOver) {
            drawRect(0, 0, SCREEN_W, SCREEN_H, 0x88FF0000);
            if (pad.Buttons & PSP_CTRL_START) {
                gameOver = 0; score = 0; player.y = 200.0f; player.vy = 0.0f; player.isGrounded = 1;
                currentChunk = 0; gameSpeed = 6.0f;
                generateChunk(currentChunk);
            }
        } else if (win) {
            drawRect(0, 0, SCREEN_W, SCREEN_H, 0x8800FF00);
            stars++; // Даем звезду за прохождение
            if (pad.Buttons & PSP_CTRL_START) {
                win = 0; score = 0; player.y = 200.0f; player.vy = 0.0f; player.isGrounded = 1;
                currentChunk = 0; gameSpeed = 6.0f;
                generateChunk(currentChunk);
            }
        }

        // Земля
        drawRect(0, 240, SCREEN_W, 32, 0xFF0000AA);
        drawRect(0, 240, SCREEN_W, 2, 0xFF00FFFF);

        // Кубик
        int px = (int)player.x;
        int py = (int)player.y;
        
        drawRect(px + 4, py + 4, 28, 28, 0x44000000);
        drawRect(px, py, 28, 28, 0xFF000000);
        drawRect(px + 2, py + 2, 24, 24, 0xFF00FF00);
        drawRect(px + 6, py + 6, 16, 16, 0xFF000000);
        drawRect(px + 8, py + 8, 12, 12, 0xFF00FF00);
        
        // Глаза
        drawRect(px + 16, py + 12, 5, 6, 0xFF000000);
        drawRect(px + 20, py + 12, 5, 6, 0xFF000000);
        drawRect(px + 17, py + 13, 2, 2, 0xFFFFFFFF);
        drawRect(px + 21, py + 13, 2, 2, 0xFFFFFFFF);

        // Препятствия
        for (int i = 0; i < obstacleCount; i++) {
            if (obstacles[i].active) {
                if (obstacles[i].type == 1) {
                    drawRect(obstacles[i].x, obstacles[i].y, obstacles[i].w, obstacles[i].h, 0xFF000000);
                    drawRect(obstacles[i].x + 2, obstacles[i].y + 2, obstacles[i].w - 4, obstacles[i].h - 4, 0xFF00FFFF);
                } else if (obstacles[i].type == 2) {
                    drawRect(obstacles[i].x, obstacles[i].y, obstacles[i].w, obstacles[i].h, 0xFF000000);
                    drawRect(obstacles[i].x + 2, obstacles[i].y + 2, obstacles[i].w - 4, obstacles[i].h - 4, 0xFF00FFFF);
                } else if (obstacles[i].type == 3) {
                    drawRect(obstacles[i].x, obstacles[i].y, obstacles[i].w, obstacles[i].h, 0xFF000000);
                    drawRect(obstacles[i].x, obstacles[i].y + 2, obstacles[i].w, obstacles[i].h - 4, 0xFF00FFFF);
                }
            }
        }

        // Интерфейс: Счет (полоска), Звезды (квадратики), Чанки (счетчик)
        drawRect(10, 10, score / 5, 5, 0xFF00FF00);
        
        // Рисуем звезды (маленькие желтые квадраты в правом верхнем углу)
        for (int i = 0; i < stars; i++) {
            drawRect(SCREEN_W - 20 - (i * 15), 10, 10, 10, 0xFFFFFF00);
        }

        sceDisplaySetFrameBuf(frameBuffer, BUF_WIDTH, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
        sceDisplayWaitVblankStart();
    }
    return 0;
}
