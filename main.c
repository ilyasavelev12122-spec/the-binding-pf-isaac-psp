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
typedef struct {
    float x, y;
    float vy; // Скорость по Y (гравитация)
    int isGrounded;
} Player;

Player player = { 100.0f, 200.0f, 0.0f, 1 };

// Препятствия (Шипы)
typedef struct {
    float x, y;
    float w, h;
    int active;
} Spike;

#define MAX_SPIKES 10
Spike spikes[MAX_SPIKES];

// Параметры игры
float gameSpeed = 5.0f;
int score = 0;
int gameOver = 0;
float spawnTimer = 0.0f;

// Функция рисования прямоугольника
void drawRect(int x, int y, int w, int h, unsigned int color) {
    for (int i = y; i < y + h; i++) {
        for (int j = x; j < x + w; j++) {
            if (i >= 0 && i < SCREEN_H && j >= 0 && j < SCREEN_W) {
                frameBuffer[i * BUF_WIDTH + j] = color;
            }
        }
    }
}

// Проверка коллизий (AABB)
int checkCollision(float x1, float y1, float w1, float h1, float x2, float y2, float w2, float h2) {
    return (x1 < x2 + w2 && x1 + w1 > x2 && y1 < y2 + h2 && y1 + h1 > y2);
}

// Спавн нового шипа
void spawnSpike() {
    for (int i = 0; i < MAX_SPIKES; i++) {
        if (!spikes[i].active) {
            spikes[i].x = SCREEN_W + 20;
            spikes[i].y = 220; // На земле
            spikes[i].w = 20;
            spikes[i].h = 20;
            spikes[i].active = 1;
            break;
        }
    }
}

int main() {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    srand(time(NULL));
    
    // Инициализация шипов
    for (int i = 0; i < MAX_SPIKES; i++) {
        spikes[i].active = 0;
    }

    SceCtrlData pad;
    int jumpReleased = 1; // Флаг для защиты от зажатия кнопки

    while (1) {
        sceCtrlReadBufferPositive(&pad, 1);
        
        // Очистка экрана (темно-синий фон как в оригинале)
        for (int i = 0; i < BUF_WIDTH * SCREEN_H; i++) frameBuffer[i] = 0xFF1A1A2E;

        if (!gameOver) {
            // 1. Управление и физика игрока
            if ((pad.Buttons & PSP_CTRL_CROSS) && player.isGrounded && jumpReleased) {
                player.vy = -9.0f; // Сила прыжка
                player.isGrounded = 0;
                jumpReleased = 0; // Блокируем прыжок, пока не отпустят кнопку
            }
            if (!(pad.Buttons & PSP_CTRL_CROSS)) {
                jumpReleased = 1; // Разрешаем прыжок при отпускании
            }

            // Гравитация
            player.vy += 0.6f; // Ускорение падения
            player.y += player.vy;

            // Проверка земли
            if (player.y >= 220.0f) {
                player.y = 220.0f;
                player.vy = 0.0f;
                player.isGrounded = 1;
            }

            // 2. Движение шипов и спавн
            spawnTimer += 1.0f;
            if (spawnTimer > 90.0f) { // Спавн раз в 1.5 секунды
                spawnSpike();
                spawnTimer = 0.0f;
                gameSpeed += 0.1f; // Постепенно ускоряем игру
            }

            for (int i = 0; i < MAX_SPIKES; i++) {
                if (spikes[i].active) {
                    spikes[i].x -= gameSpeed;
                    
                    // Если шип улетел за экран — отключаем и добавляем очки
                    if (spikes[i].x < -30) {
                        spikes[i].active = 0;
                        score += 10;
                    }

                    // Проверка столкновения с игроком
                    // (Немного уменьшаем хитбокс игрока для честности)
                    if (checkCollision(player.x + 4, player.y + 4, 24, 24, spikes[i].x, spikes[i].y + 4, spikes[i].w, spikes[i].h - 4)) {
                        gameOver = 1;
                    }
                }
            }
        } else {
            // Экран смерти
            drawRect(0, 0, SCREEN_W, SCREEN_H, 0x88FF0000); // Красная вспышка
            drawRect(SCREEN_W/2 - 100, SCREEN_H/2 - 40, 200, 80, 0xFF222222);
            
            if (pad.Buttons & PSP_CTRL_START) {
                // Рестарт
                gameOver = 0;
                score = 0;
                gameSpeed = 5.0f;
                player.y = 200.0f;
                player.vy = 0.0f;
                player.isGrounded = 1;
                for (int i = 0; i < MAX_SPIKES; i++) spikes[i].active = 0;
            }
        }

        // 3. Отрисовка
        // Земля (серый блок)
        drawRect(0, 240, SCREEN_W, SCREEN_H - 240, 0xFF444444);
        
        // Игрок (Ярко-желтый квадрат с черным контуром)
        drawRect((int)player.x, (int)player.y, 28, 28, 0xFF000000); // Контур
        drawRect((int)player.x + 2, (int)player.y + 2, 24, 24, 0xFFFFD700); // Тело
        // Глаза
        drawRect((int)player.x + 16, (int)player.y + 8, 6, 6, 0xFFFFFFFF);
        drawRect((int)player.x + 18, (int)player.y + 10, 4, 4, 0xFF000000);

        // Шипы (Треугольники)
        for (int i = 0; i < MAX_SPIKES; i++) {
            if (spikes[i].active) {
                // Рисуем треугольник по пикселям
                for (int y = 0; y < spikes[i].h; y++) {
                    for (int x = 0; x < spikes[i].w; x++) {
                        if (x <= y && x >= spikes[i].w - y - 1) { // Логика треугольника
                            int px = spikes[i].x + x;
                            int py = spikes[i].y + y;
                            if (px >= 0 && px < SCREEN_W && py >= 0 && py < SCREEN_H) {
                                frameBuffer[py * BUF_WIDTH + px] = 0xFFCCCCCC;
                            }
                        }
                    }
                }
            }
        }

        // Счет (рисуем белые пиксели для цифр - упрощенно, просто полоски)
        // (Для реального счета нужен шрифт, но пока просто рисуем счетчик прогресса)
        drawRect(10, 10, score, 10, 0xFFFFFFFF);

        sceDisplaySetFrameBuf(frameBuffer, BUF_WIDTH, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
        sceDisplayWaitVblankStart();
    }
    return 0;
}
