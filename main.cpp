#include <pspkernel.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>

PSP_MODULE_INFO("LastOfUs3D", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define SCREEN_W 480
#define SCREEN_H 272
#define BUF_WIDTH 512
#define MAP_W 24
#define MAP_H 24

int map[MAP_H][MAP_W] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,1},
    {1,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,1},
    {1,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,1},
    {1,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,1,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,1,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
};

unsigned int __attribute__((aligned(16))) frameBuffer[BUF_WIDTH * SCREEN_H];

float playerX = 12.0f, playerY = 12.0f;
float playerAngle = 0.0f;

void drawRect(int x, int y, int w, int h, unsigned int color) {
    for (int i = y; i < y + h; i++) {
        for (int j = x; j < x + w; j++) {
            if (i >= 0 && i < SCREEN_H && j >= 0 && j < SCREEN_W) {
                frameBuffer[i * BUF_WIDTH + j] = color;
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

        // --- 1. СКАЙБОКС (Градиент неба) ---
        // Верх - темно-синий, низ (горизонт) - оранжевый (закат)
        for (int y = 0; y < SCREEN_H; y++) {
            for (int x = 0; x < SCREEN_W; x++) {
                if (y < SCREEN_H / 2) {
                    // Небо (градиент от синего к фиолетовому)
                    unsigned int skyColor = 0xFF332211 + (y * 3); 
                    frameBuffer[y * BUF_WIDTH + x] = skyColor;
                } else {
                    // Земля/Пол
                    frameBuffer[y * BUF_WIDTH + x] = 0xFF221100; 
                }
            }
        }

        // Управление
        float moveSpeed = 0.05f;
        float rotSpeed = 0.05f;
        float moveX = 0, moveY = 0;

        if (pad.Ly < 64) { moveX = cosf(playerAngle) * moveSpeed; moveY = sinf(playerAngle) * moveSpeed; }
        if (pad.Ly > 192) { moveX = -cosf(playerAngle) * moveSpeed; moveY = -sinf(playerAngle) * moveSpeed; }
        if (pad.Lx < 64) playerAngle -= rotSpeed;
        if (pad.Lx > 192) playerAngle += rotSpeed;

        // Коллизии
        float nextX = playerX + moveX;
        float nextY = playerY + moveY;
        if (map[(int)playerY][(int)nextX] == 0) playerX = nextX;
        if (map[(int)nextY][(int)playerX] == 0) playerY = nextY;

        // Камера сзади и сверху
        float cameraDist = 1.8f; 
        float cameraHeight = 0.3f; 
        float cameraX = playerX - cosf(playerAngle) * cameraDist;
        float cameraY = playerY - sinf(playerAngle) * cameraDist;

        // --- 2. RAYCASTING (Стены с текстурой) ---
        for (int x = 0; x < SCREEN_W; x++) {
            float camPlane = 2 * x / (float)SCREEN_W - 1;
            float rayDirX = cosf(playerAngle) - sinf(playerAngle) * camPlane;
            float rayDirY = sinf(playerAngle) + cosf(playerAngle) * camPlane;

            int mapX = (int)cameraX;
            int mapY = (int)cameraY;
            float sideDistX, sideDistY;
            float deltaDistX = fabsf(1 / rayDirX);
            float deltaDistY = fabsf(1 / rayDirY);
            int stepX, stepY, hit = 0, side;

            if (rayDirX < 0) { stepX = -1; sideDistX = (cameraX - mapX) * deltaDistX; }
            else { stepX = 1; sideDistX = (mapX + 1.0f - cameraX) * deltaDistX; }
            if (rayDirY < 0) { stepY = -1; sideDistY = (cameraY - mapY) * deltaDistY; }
            else { stepY = 1; sideDistY = (mapY + 1.0f - cameraY) * deltaDistY; }

            while (hit == 0) {
                if (sideDistX < sideDistY) { sideDistX += deltaDistX; mapX += stepX; side = 0; }
                else { sideDistY += deltaDistY; mapY += stepY; side = 1; }
                if (map[mapY][mapX] > 0) hit = 1;
            }

            float perpWallDist;
            if (side == 0) perpWallDist = (mapX - cameraX + (1 - stepX) / 2) / rayDirX;
            else           perpWallDist = (mapY - cameraY + (1 - stepY) / 2) / rayDirY;

            int lineHeight = (int)(SCREEN_H / perpWallDist);
            int drawStart = -lineHeight / 2 + SCREEN_H / 2 + (int)(cameraHeight * 100 / perpWallDist);
            if(drawStart < 0) drawStart = 0;
            int drawEnd = lineHeight / 2 + SCREEN_H / 2 + (int)(cameraHeight * 100 / perpWallDist);
            if(drawEnd >= SCREEN_H) drawEnd = SCREEN_H - 1;

            // ТЕКСТУРА КИРПИЧА
            // Цвет основы
            unsigned int baseColor = (side == 0) ? 0xFFAA8888 : 0xFF886666;
            // Затемнение по расстоянию
            if (perpWallDist > 5) baseColor = 0xFF443333;
            else if (perpWallDist > 3) baseColor = 0xFF664444;

            // Рисуем полосы (кирпичи)
            for (int y = drawStart; y < drawEnd; y++) {
                // Горизонтальные швы каждые 8 пикселей
                if (y % 8 == 0) {
                    frameBuffer[y * BUF_WIDTH + x] = 0xFF222222; // Шов (темный)
                } else {
                    // Вертикальные швы (зависит от x и y)
                    if ((x + (y / 8) * 4) % 8 == 0) {
                        frameBuffer[y * BUF_WIDTH + x] = 0xFF222222; 
                    } else {
                        frameBuffer[y * BUF_WIDTH + x] = baseColor;
                    }
                }
            }
        }

        // --- 3. ДЖОЭЛ (Спиной к нам) ---
        int px = SCREEN_W / 2 - 20;
        int py = SCREEN_H - 60;
        
        // Рюкзак
        drawRect(px + 5, py, 30, 30, 0xFF4A2A1A);
        // Куртка
        drawRect(px, py + 25, 40, 30, 0xFF336633);
        // Голова
        drawRect(px + 12, py - 15, 16, 15, 0xFF8B4513);

        // Вывод
        sceDisplaySetFrameBuf(frameBuffer, BUF_WIDTH, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
        sceDisplayWaitVblankStart();
    }
    return 0;
}
