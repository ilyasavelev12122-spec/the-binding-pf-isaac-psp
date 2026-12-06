#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <math.h>
#include <string.h>

PSP_MODULE_INFO("LastOfUsPSP", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define SCREEN_W 480
#define SCREEN_H 272
#define BUF_WIDTH 512
#define TILE_SIZE 32

unsigned int __attribute__((aligned(16))) frameBuffer[BUF_WIDTH * SCREEN_H];

// Карта 15x20 (0 - пол, 1 - стена, 2 - дверь)
int map[15][20] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,1,1,1,0,0,0,0,0,0,0,0,1,1,1,0,0,1},
    {1,0,0,1,0,1,0,0,0,0,0,0,0,0,1,0,1,0,0,1},
    {1,0,0,1,0,1,0,0,0,0,0,0,0,0,1,0,1,0,0,1},
    {1,0,0,1,1,1,0,0,0,0,0,0,0,0,1,1,1,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,1,1,1,1,1,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,1,0,0,0,1,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,1,0,2,0,1,0,0,0,0,0,0,0,1}, // 2 - дверь
    {1,0,0,0,0,0,0,1,0,0,0,1,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,1,1,1,1,1,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
};

// Координаты
float playerX = 100, playerY = 100;
float ellieX = 80, ellieY = 100;
float infectedX = 400, infectedY = 300;

// Отрисовка прямоугольника (с проверкой границ)
void drawRect(int x, int y, int w, int h, unsigned int color) {
    for (int i = y; i < y + h; i++) {
        for (int j = x; j < x + w; j++) {
            if (i >= 0 && i < SCREEN_H && j >= 0 && j < SCREEN_W) {
                frameBuffer[i * BUF_WIDTH + j] = color;
            }
        }
    }
}

// Отрисовка круга (для зараженного)
void drawCircle(int cx, int cy, int r, unsigned int color) {
    for (int y = -r; y <= r; y++) {
        for (int x = -r; x <= r; x++) {
            if (x*x + y*y <= r*r) {
                int px = cx + x, py = cy + y;
                if (px >= 0 && px < SCREEN_W && py >= 0 && py < SCREEN_H) {
                    frameBuffer[py * BUF_WIDTH + px] = color;
                }
            }
        }
    }
}

int main() {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    SceCtrlData pad;

    while (1) {
        sceCtrlReadBufferPositive(&pad, 1);
        
        // Очистка экрана (темный фон)
        for (int i = 0; i < BUF_WIDTH * SCREEN_H; i++) frameBuffer[i] = 0xFF151515;

        // 1. Движение игрока
        float speed = 2.5f;
        if (pad.Buttons & PSP_CTRL_LEFT) playerX -= speed;
        if (pad.Buttons & PSP_CTRL_RIGHT) playerX += speed;
        if (pad.Buttons & PSP_CTRL_UP) playerY -= speed;
        if (pad.Buttons & PSP_CTRL_DOWN) playerY += speed;

        // Коллизии (упрощенно)
        int gx = (int)(playerX / TILE_SIZE);
        int gy = (int)(playerY / TILE_SIZE);
        if (map[gy][gx] == 1) {
            if (pad.Buttons & PSP_CTRL_LEFT) playerX += speed;
            if (pad.Buttons & PSP_CTRL_RIGHT) playerX -= speed;
            if (pad.Buttons & PSP_CTRL_UP) playerY += speed;
            if (pad.Buttons & PSP_CTRL_DOWN) playerY -= speed;
        }

        // 2. Элли следует за игроком
        float dx = playerX - ellieX;
        float dy = playerY - ellieY;
        float dist = sqrtf(dx*dx + dy*dy);
        if (dist > 40) {
            ellieX += (dx / dist) * 2.0f;
            ellieY += (dy / dist) * 2.0f;
        }

        // 3. Зараженный преследует
        float dx2 = playerX - infectedX;
        float dy2 = playerY - infectedY;
        float dist2 = sqrtf(dx2*dx2 + dy2*dy2);
        if (dist2 > 0) {
            infectedX += (dx2 / dist2) * 1.0f;
            infectedY += (dy2 / dist2) * 1.0f;
        }

        // --- ОТРИСОВКА ---
        // Карта (тайлы)
        for (int y = 0; y < 15; y++) {
            for (int x = 0; x < 20; x++) {
                int px = x * TILE_SIZE;
                int py = y * TILE_SIZE;
                if (map[y][x] == 1) {
                    drawRect(px, py, TILE_SIZE, TILE_SIZE, 0xFF333333); // Стена
                    drawRect(px, py, TILE_SIZE, 2, 0xFF555555); // Блик
                } else if (map[y][x] == 2) {
                    drawRect(px, py, TILE_SIZE, TILE_SIZE, 0xFF000000); // Дверь (черная)
                    drawRect(px, py, TILE_SIZE, 2, 0xFF888888); // Рамка
                }
            }
        }

        // Зараженный (красный)
        drawCircle((int)infectedX + 15, (int)infectedY + 15, 12, 0xFF4444AA);
        
        // Элли (серая)
        drawRect((int)ellieX, (int)ellieY, 20, 20, 0xFFAAAAAA);
        
        // Джоэл (зеленый)
        drawRect((int)playerX, (int)playerY, 20, 20, 0xFF336633);

        // Вывод на экран
        sceDisplaySetFrameBuf(frameBuffer, BUF_WIDTH, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
        sceDisplayWaitVblankStart();
    }
    return 0;
}
