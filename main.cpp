#include <pspkernel.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>

PSP_MODULE_INFO("LastOfUsFixed", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define SCREEN_W 480
#define SCREEN_H 272
#define BUF_WIDTH 512

unsigned int __attribute__((aligned(16))) frameBuffer[BUF_WIDTH * SCREEN_H];

float playerX = 240;
float playerY = 180;
float playerSpeed = 2.0f;
int isMoving = 0;
float walkTimer = 0;

void drawRect(int x, int y, int w, int h, unsigned int color) {
    for (int i = y; i < y + h; i++) {
        for (int j = x; j < x + w; j++) {
            if (i >= 0 && i < SCREEN_H && j >= 0 && j < SCREEN_W) {
                frameBuffer[i * BUF_WIDTH + j] = color;
            }
        }
    }
}

void drawLine(int x0, int y0, int x1, int y1, unsigned int color) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy, e2;
    while (1) {
        if (x0 >= 0 && x0 < SCREEN_W && y0 >= 0 && y0 < SCREEN_H)
            frameBuffer[y0 * BUF_WIDTH + x0] = color;
        if (x0 == x1 && y0 == y1) break;
        e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

void drawRoom() {
    // Очистка (темный фон)
    for (int i = 0; i < BUF_WIDTH * SCREEN_H; i++) frameBuffer[i] = 0xFF0A0A0A;

    // Потолок
    drawRect(0, 0, SCREEN_W, 80, 0xFF151515);
    
    // Левая стена (с наклоном)
    for (int y = 0; y < SCREEN_H; y++) {
        int x = 80 - (y * 80 / SCREEN_H); 
        drawLine(x, y, x + 80, y, 0xFF222222);
    }
    // Правая стена
    for (int y = 0; y < SCREEN_H; y++) {
        int x = 400 + (y * 80 / SCREEN_H);
        drawLine(x, y, x - 80, y, 0xFF222222);
    }

    // Пол (светлее)
    for (int i = 0; i < 100; i++) {
        int y = 150 + i;
        int x = 80 - (i * 80 / 100);
        int w = 320 + (i * 160 / 100);
        drawRect(x, y, w, 1, 0xFF1A1A1A);
    }

    // Ковровая дорожка (темно-красная)
    for (int i = 0; i < 50; i++) {
        int y = 180 + i;
        int x = 200 - (i * 20 / 50);
        int w = 80 + (i * 40 / 50);
        drawRect(x, y, w, 1, 0xFF551111);
    }

    // Дверь в конце (темная)
    drawRect(210, 120, 60, 80, 0xFF000000);
    // Ручка двери
    drawRect(260, 150, 5, 5, 0xFFAAAAAA);
}

void drawSarah(int x, int y, int moving) {
    // Тень (падает на пол)
    drawRect(x - 12, y + 18, 24, 6, 0x88000000);
    
    // Ноги
    int legOffset = moving ? (int)(sinf(walkTimer) * 4) : 0;
    drawRect(x - 6, y + 10, 5, 10 + legOffset, 0xFF2B1B10);
    drawRect(x + 1, y + 10, 5, 10 - legOffset, 0xFF2B1B10);

    // Тело
    drawRect(x - 10, y - 10, 20, 20, 0xFFCC8888); 
    drawRect(x - 15, y - 5, 5, 15, 0xFFCC8888);
    drawRect(x + 10, y - 5, 5, 15, 0xFFCC8888);
    
    // Голова
    drawRect(x - 7, y - 25, 14, 15, 0xFFD2A679);
    // Волосы
    drawRect(x - 8, y - 28, 16, 5, 0xFF4A3B2A);
}

int main() {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    SceCtrlData pad;

    // Переменные для таймера (для 30 FPS)
    uint64_t lastTime = sceKernelGetProcessTimeWide();
    uint64_t frameTime = 33333; // 33.333 мс (30 FPS)

    while (1) {
        // Проверка на 30 FPS
        uint64_t currentTime = sceKernelGetProcessTimeWide();
        if (currentTime - lastTime < frameTime) {
            // Если кадр прошел слишком быстро, ждем
            sceKernelDelayThread(1000);
            continue;
        }
        lastTime = currentTime;

        sceCtrlReadBufferPositive(&pad, 1);

        drawRoom();

        float moveX = 0, moveY = 0;
        isMoving = 0;
        
        if (pad.Lx < 64) moveX = -playerSpeed;
        if (pad.Lx > 192) moveX = playerSpeed;
        if (pad.Ly < 64) moveY = -playerSpeed;
        if (pad.Ly > 192) moveY = playerSpeed;

        if (moveX != 0 || moveY != 0) isMoving = 1;
        if (isMoving) walkTimer += 0.2f;

        playerX += moveX;
        playerY += moveY;

        if (playerX < 100) playerX = 100;
        if (playerX > 380) playerX = 380;
        if (playerY < 120) playerY = 120;
        if (playerY > 240) playerY = 240;

        drawSarah((int)playerX, (int)playerY, isMoving);

        // Вывод
        sceDisplaySetFrameBuf(frameBuffer, BUF_WIDTH, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
        sceDisplayWaitVblankStart();
    }
    return 0;
}
