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
#define MAX_OBSTACLES 40
Obstacle obstacles[MAX_OBSTACLES];
int obstacleCount = 0;

float gameSpeed = 6.0f;
int score = 0;
int gameOver = 0;
int win = 0;
int stars = 0; 
int currentChunk = 0;
int totalChunks = 10; 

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

// Рисуем треугольник (для шипов)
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

// ФИКСИРОВАННЫЙ генератор чанков (без рандома)
void generateChunk(int chunkIndex) {
    obstacleCount = 0;
    float startX = SCREEN_W + 100.0f; 

    // Уровень построен так, чтобы его можно было пройти в ритме
    if (chunkIndex % 3 == 0) {
        // Чанк с одиночными шипами
        addObstacle(startX, 220, 20, 20, 1);
        addObstacle(startX + 150, 220, 20, 20, 1);
        addObstacle(startX + 300, 220, 20, 20, 1);
        addObstacle(startX + 450, 220, 20, 20, 1);
    } 
    else if (chunkIndex % 3 == 1) {
        // Чанк с блоками и шипами
        addObstacle(startX, 200, 40, 40, 2);
        addObstacle(startX + 40, 220, 20, 20, 1);
        
        addObstacle(startX + 250, 200, 40, 40, 2);
        addObstacle(startX + 250, 160, 40, 40, 2); // Двойной блок
        
        addObstacle(startX + 450, 220, 20, 20, 1);
    } 
    else {
        // Чанк с платформами
        addObstacle(startX, 150, 80, 20, 3);
        addObstacle(startX + 250, 150, 80, 20, 3);
        addObstacle(startX + 500, 150, 80, 20, 3);
    }
}

int main() {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    // srand(time(NULL)); // УБРАНО! Теперь генерация всегда одинаковая
    
    generateChunk(0);

    SceCtrlData pad;
    int jumpReleased = 1;

    while (1) {
        sceCtrlReadBufferPositive(&pad, 1);
        
        for (int i = 0; i < BUF_WIDTH * SCREEN_H; i++) frameBuffer[i] = 0xFF1A0033;

        if (!gameOver && !win) {
            // ФИЗИКА: Прыжок чуть слабее, гравитация чуть сильнее для четкости
            if ((pad.Buttons & PSP_CTRL_CROSS) && player.isGrounded && jumpReleased) {
                player.vy = -8.5f; 
                player.isGrounded = 0; 
                jumpReleased = 0;
            }
            if (!(pad.Buttons & PSP_CTRL_CROSS)) jumpReleased = 1;

            player.vy += 0.7f; // Чуть быстрее падаем
            player.y += player.vy;

            // Земля
            player.isGrounded = 0;
            if (player.y >= 220.0f) {
                player.y = 220.0f; player.vy = 0.0f; player.isGrounded = 1;
            }

            // Коллизии
            for (int i = 0; i < obstacleCount; i++) {
                if (obstacles[i].active) {
                    // Блоки и платформы (можно стоять)
                    if (obstacles[i].type == 2 || obstacles[i].type == 3) {
                        if (checkCollision(player.x + 2, player.y + 2, 24, 24, obstacles[i].x, obstacles[i].y, obstacles[i].w, obstacles[i].h)) {
                            // Если падаем на блок
                            if (player.vy >= 0 && (player.y + 24) <= (obstacles[i].y + 20)) {
                                player.y = obstacles[i].y - 28;
                                player.vy = 0.0f;
                                player.isGrounded = 1;
                            } else {
                                gameOver = 1; // Удар боком
                            }
                        }
                    } 
                    // Шипы (смерть)
                    else if (obstacles[i].type == 1) {
                        // У шипов уменьшен хитбокс, чтобы было честнее
                        if (checkCollision(player.x + 6, player.y + 6, 16, 20, obstacles[i].x + 4, obstacles[i].y + 4, obstacles[i].w - 8, obstacles[i].h - 4)) {
                            gameOver = 1;
                        }
                    }
                }
            }

            // Движение
            for (int i = 0; i < obstacleCount; i++) {
                obstacles[i].x -= gameSpeed;
            }
            
            // Проверка прохождения чанка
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
                generateChunk(0); // При рестарте загружаем ПЕРВЫЙ чанк
            }
        } else if (win) {
            drawRect(0, 0, SCREEN_W, SCREEN_H, 0x8800FF00);
            stars++; 
            if (pad.Buttons & PSP_CTRL_START) {
                win = 0; score = 0; player.y = 200.0f; player.vy = 0.0f; player.isGrounded = 1;
                currentChunk = 0; gameSpeed = 6.0f;
                generateChunk(0); // При рестарте загружаем ПЕРВЫЙ чанк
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
        
        drawRect(px + 16, py + 12, 5, 6, 0xFF000000);
        drawRect(px + 20, py + 12, 5, 6, 0xFF000000);
        drawRect(px + 17, py + 13, 2, 2, 0xFFFFFFFF);
        drawRect(px + 21, py + 13, 2, 2, 0xFFFFFFFF);

        // Отрисовка препятствий с новыми текстурами
        for (int i = 0; i < obstacleCount; i++) {
            if (obstacles[i].active) {
                if (obstacles[i].type == 1) { 
                    // ШИП: Треугольник с красным контуром (опасность)
                    drawTriangle(obstacles[i].x, obstacles[i].y, 20, 0xFFFF0000); // Красный
                    drawTriangle(obstacles[i].x + 2, obstacles[i].y + 2, 16, 0xFF000000); // Черный внутри
                } 
                else if (obstacles[i].type == 2) { 
                    // БЛОК: Квадрат с синим неоном
                    drawRect(obstacles[i].x, obstacles[i].y, obstacles[i].w, obstacles[i].h, 0xFF000000);
                    drawRect(obstacles[i].x + 2, obstacles[i].y + 2, obstacles[i].w - 4, obstacles[i].h - 4, 0xFF0088FF); // Синий
                } 
                else if (obstacles[i].type == 3) { 
                    // ПЛАТФОРМА: Длинный прямоугольник
                    drawRect(obstacles[i].x, obstacles[i].y, obstacles[i].w, obstacles[i].h, 0xFF000000);
                    drawRect(obstacles[i].x, obstacles[i].y + 2, obstacles[i].w, obstacles[i].h - 4, 0xFF0088FF);
                }
            }
        }

        // Интерфейс
        drawRect(10, 10, score / 5, 5, 0xFF00FF00);
        for (int i = 0; i < stars; i++) {
            drawRect(SCREEN_W - 20 - (i * 15), 10, 10, 10, 0xFFFFFF00);
        }

        sceDisplaySetFrameBuf(frameBuffer, BUF_WIDTH, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
        sceDisplayWaitVblankStart();
    }
    return 0;
}
