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

// Цвета (AABBGGRR)
#define COLOR_BG 0xFF000000
#define COLOR_WALL_TOP 0xFF111111
#define COLOR_WALL_BOT 0xFF222222
#define COLOR_FLOOR 0xFF0A0A0A
#define COLOR_DOOR 0xFF3B2612 // Коричневая дверь
#define COLOR_BED_FRAME 0xFF332211
#define COLOR_BED_SHEET 0xFF3E5C3E
#define COLOR_SKIN 0xFF5A7AB0 // Кожа
#define COLOR_PAJAMA 0xFFAA7766 // Коричневая пижама
#define COLOR_HAIR 0xFF12263B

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
    // Очистка
    for (int i = 0; i < BUF_WIDTH * SCREEN_H; i++) frameBuffer[i] = COLOR_BG;

    // Потолок
    drawRect(0, 0, SCREEN_W, 60, COLOR_WALL_TOP);
    
    // Левая стена
    for (int y = 0; y < SCREEN_H; y++) {
        int x = 80 - (y * 80 / SCREEN_H); 
        if (y % 10 < 5) drawLine(x, y, x + 80, y, COLOR_WALL_BOT);
        else drawLine(x, y, x + 80, y, COLOR_WALL_TOP);
    }
    // Правая стена
    for (int y = 0; y < SCREEN_H; y++) {
        int x = 400 + (y * 80 / SCREEN_H);
        if (y % 10 < 5) drawLine(x, y, x - 80, y, COLOR_WALL_BOT);
        else drawLine(x, y, x - 80, y, COLOR_WALL_TOP);
    }

    // Пол
    for (int i = 0; i < 120; i++) {
        int y = 130 + i;
        int x = 80 - (i * 80 / 120);
        int w = 320 + (i * 160 / 120);
        drawRect(x, y, w, 1, COLOR_FLOOR);
    }

    // --- ДВЕРЬ (Центр) ---
    drawRect(210, 90, 60, 100, COLOR_DOOR);
    drawRect(260, 140, 5, 5, 0xFFFFFF00); // Ручка

    // --- КРОВАТЬ (Внизу) ---
    drawRect(180, 200, 120, 40, COLOR_BED_FRAME); 
    drawRect(190, 210, 100, 20, COLOR_BED_SHEET); 
    drawRect(190, 205, 20, 15, 0xFFDDDDDD); // Подушка
}

void drawSarah(int x, int y, int moving) {
    drawRect(x - 12, y + 18, 24, 6, 0x88000000);
    
    int legOffset = moving ? (int)(sinf(walkTimer) * 4) : 0;
    drawRect(x - 6, y + 10, 5, 10 + legOffset, 0xFF2B1B10);
    drawRect(x + 1, y + 10, 5, 10 - legOffset, 0xFF2B1B10);

    drawRect(x - 10, y - 10, 20, 20, COLOR_PAJAMA); 
    drawRect(x - 15, y - 5, 5, 15, COLOR_PAJAMA);
    drawRect(x + 10, y - 5, 5, 15, COLOR_PAJAMA);
    
    drawRect(x - 7, y - 25, 14, 15, COLOR_SKIN);
    drawRect(x - 8, y - 28, 16, 5, COLOR_HAIR);
}

int main() {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    SceCtrlData pad;

    while (1) {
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
        if (playerY < 130) playerY = 130;
        if (playerY > 240) playerY = 240;

        drawSarah((int)playerX, (int)playerY, isMoving);

        sceDisplaySetFrameBuf(frameBuffer, BUF_WIDTH, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
        sceDisplayWaitVblankStart();
        sceKernelDelayThread(16000); 
    }
    return 0;
}
