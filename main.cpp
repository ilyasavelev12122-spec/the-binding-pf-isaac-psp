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
float playerY = 200;
float playerSpeed = 2.0f;
int isMoving = 0;
float walkTimer = 0;

// Цвета (формат 0xAABBGGRR)
#define COLOR_BG 0xFF0A0A0A      // Темный фон
#define COLOR_WALL 0xFF222222    // Стены
#define COLOR_FLOOR 0xFF1A1A1A   // Пол
#define COLOR_CEILING 0xFF151515 // Потолок
#define COLOR_DOOR 0xFF000000    // Дверь
#define COLOR_BED 0xFF3E5C3E     // Кровать (зеленая)
#define COLOR_SKIN 0xFFB07A55    // Кожа (правильный цвет)
#define COLOR_PAJAMA 0xFFCC8888  // Пижама (розовая)
#define COLOR_HAIR 0xFF3B2612    // Волосы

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

// Рисуем комнату с мебелью (Спальня Сары)
void drawRoom() {
    // Очистка
    for (int i = 0; i < BUF_WIDTH * SCREEN_H; i++) frameBuffer[i] = COLOR_BG;

    // Потолок
    drawRect(0, 0, SCREEN_W, 80, COLOR_CEILING);
    
    // Левая стена (перспектива)
    for (int y = 0; y < SCREEN_H; y++) {
        int x = 80 - (y * 80 / SCREEN_H); 
        drawLine(x, y, x + 80, y, COLOR_WALL);
    }
    // Правая стена (перспектива)
    for (int y = 0; y < SCREEN_H; y++) {
        int x = 400 + (y * 80 / SCREEN_H);
        drawLine(x, y, x - 80, y, COLOR_WALL);
    }

    // Пол (светлее)
    for (int i = 0; i < 100; i++) {
        int y = 150 + i;
        int x = 80 - (i * 80 / 100);
        int w = 320 + (i * 160 / 100);
        drawRect(x, y, w, 1, COLOR_FLOOR);
    }

    // --- МЕБЕЛЬ ---
    // Кровать слева
    drawRect(120, 160, 80, 60, 0xFF444444); // Каркас
    drawRect(125, 165, 70, 50, COLOR_BED);  // Матрас
    drawRect(125, 165, 20, 20, 0xFFDDDDDD); // Подушка
    
    // Тумбочка справа
    drawRect(300, 170, 40, 50, 0xFF553311); 
    
    // Окно на дальней стене
    drawRect(200, 90, 60, 40, 0xFF00AAFF); // Стекло
    drawRect(200, 90, 60, 5, 0xFFAAAAAA);  // Рама

    // Дверь (в центре, на дальней стене)
    drawRect(220, 130, 40, 70, COLOR_DOOR);
    drawRect(245, 160, 5, 5, 0xFFFFFF00); // Ручка
}

void drawSarah(int x, int y, int moving) {
    // Тень
    drawRect(x - 12, y + 18, 24, 6, 0x88000000);
    
    // Ноги (анимация)
    int legOffset = moving ? (int)(sinf(walkTimer) * 4) : 0;
    drawRect(x - 6, y + 10, 5, 10 + legOffset, 0xFF2B1B10);
    drawRect(x + 1, y + 10, 5, 10 - legOffset, 0xFF2B1B10);

    // Тело (пижама)
    drawRect(x - 10, y - 10, 20, 20, COLOR_PAJAMA); 
    // Руки
    drawRect(x - 15, y - 5, 5, 15, COLOR_PAJAMA);
    drawRect(x + 10, y - 5, 5, 15, COLOR_PAJAMA);
    
    // Голова
    drawRect(x - 7, y - 25, 14, 15, COLOR_SKIN);
    // Волосы
    drawRect(x - 8, y - 28, 16, 5, COLOR_HAIR);
}

int main() {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    SceCtrlData pad;

    while (1) {
        sceCtrlReadBufferPositive(&pad, 1);

        drawRoom();

        // Управление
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

        // Ограничения (чтобы не уйти за пределы комнаты)
        if (playerX < 100) playerX = 100;
        if (playerX > 380) playerX = 380;
        if (playerY < 130) playerY = 130;
        if (playerY > 240) playerY = 240;

        drawSarah((int)playerX, (int)playerY, isMoving);

        // Вывод
        sceDisplaySetFrameBuf(frameBuffer, BUF_WIDTH, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
        sceDisplayWaitVblankStart();
        sceKernelDelayThread(16000); // Стабильность
    }
    return 0;
}
