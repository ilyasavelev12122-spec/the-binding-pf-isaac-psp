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

// Цвета в формате PSP (AABBGGRR)
#define COLOR_BG 0xFF0A0A0A      
#define COLOR_WALL 0xFF2A2A2A    
#define COLOR_WALL_DARK 0xFF1A1A1A 
#define COLOR_FLOOR 0xFF151515   
#define COLOR_CEILING 0xFF111111 
#define COLOR_DOOR 0xFF050505    
#define COLOR_BED 0xFF3E5C3E     
#define COLOR_SKIN 0xFF5A7AB0    // ИСПРАВЛЕННЫЙ ЦВЕТ КОЖИ (не синий!)
#define COLOR_PAJAMA 0xFFAA7766  // Розово-коричневая пижама
#define COLOR_HAIR 0xFF12263B    // Темные волосы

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

// Рисуем комнату с мебелью
void drawRoom() {
    // Очистка
    for (int i = 0; i < BUF_WIDTH * SCREEN_H; i++) frameBuffer[i] = COLOR_BG;

    // Потолок
    drawRect(0, 0, SCREEN_W, 80, COLOR_CEILING);
    
    // Левая стена (перспектива) с текстурой
    for (int y = 0; y < SCREEN_H; y++) {
        int x = 80 - (y * 80 / SCREEN_H); 
        // Полосы на стене (обои)
        if (y % 10 < 5) drawLine(x, y, x + 80, y, COLOR_WALL);
        else drawLine(x, y, x + 80, y, COLOR_WALL_DARK);
    }
    // Правая стена (перспектива)
    for (int y = 0; y < SCREEN_H; y++) {
        int x = 400 + (y * 80 / SCREEN_H);
        if (y % 10 < 5) drawLine(x, y, x - 80, y, COLOR_WALL);
        else drawLine(x, y, x - 80, y, COLOR_WALL_DARK);
    }

    // Пол (паркет)
    for (int i = 0; i < 100; i++) {
        int y = 150 + i;
        int x = 80 - (i * 80 / 100);
        int w = 320 + (i * 160 / 100);
        // Полосы паркета
        if (y % 8 < 4) drawRect(x, y, w, 1, COLOR_FLOOR);
        else drawRect(x, y, w, 1, 0xFF202020);
    }

    // --- МЕБЕЛЬ (ИЗМЕНЕНО МЕСТАМИ) ---
    
    // Окно (справа, где Сара на 3 фото)
    drawRect(320, 100, 60, 50, 0xFF00AAFF); // Стекло
    drawRect(320, 100, 60, 5, 0xFFAAAAAA);  // Рама
    drawRect(320, 125, 60, 5, 0xFFAAAAAA);  // Рама
    
    // Дверь (слева, где Сара на 2 фото)
    drawRect(140, 110, 40, 80, COLOR_DOOR);
    drawRect(170, 145, 5, 5, 0xFFFFFF00); // Ручка

    // Кровать (в центре)
    drawRect(200, 160, 80, 60, 0xFF444444); 
    drawRect(205, 165, 70, 50, COLOR_BED);  
    drawRect(205, 165, 20, 20, 0xFFDDDDDD); 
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
    
    // Голова (НОРМАЛЬНЫЙ ЦВЕТ КОЖИ)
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

        // Ограничения
        if (playerX < 100) playerX = 100;
        if (playerX > 380) playerX = 380;
        if (playerY < 130) playerY = 130;
        if (playerY > 240) playerY = 240;

        drawSarah((int)playerX, (int)playerY, isMoving);

        // Вывод
        sceDisplaySetFrameBuf(frameBuffer, BUF_WIDTH, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
        sceDisplayWaitVblankStart();
        sceKernelDelayThread(16000); 
    }
    return 0;
}
