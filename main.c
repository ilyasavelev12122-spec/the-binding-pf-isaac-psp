#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <math.h>
#include <stdlib.h>
#include <time.h>

PSP_MODULE_INFO("RaycasterPSP", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define SCREEN_W 480
#define SCREEN_H 272
#define BUF_WIDTH 512

unsigned int __attribute__((aligned(16))) frameBuffer[BUF_WIDTH * SCREEN_H];

// Карта (1 - стена, 0 - пусто)
#define MAP_W 16
#define MAP_H 16
int map[MAP_H][MAP_W] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,1,1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,1,1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,1,1,1,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,1,0,1,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,1,0,1,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,1,1,1,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
};

// Игрок
float playerX = 2.0f;
float playerY = 2.0f;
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
        
        // Очистка экрана (Небо и Земля)
        for (int i = 0; i < BUF_WIDTH * SCREEN_H; i++) {
            if (i < BUF_WIDTH * (SCREEN_H / 2)) frameBuffer[i] = 0xFF444444; // Небо
            else frameBuffer[i] = 0xFF222222; // Пол
        }

        // 1. Управление (Стик - движение, L/R - поворот)
        float moveSpeed = 0.05f;
        float rotSpeed = 0.05f;

        if (pad.Ly < 64) {
            float nextX = playerX + cosf(playerAngle) * moveSpeed;
            float nextY = playerY + sinf(playerAngle) * moveSpeed;
            if (map[(int)nextY][(int)nextX] == 0) {
                playerX = nextX;
                playerY = nextY;
            }
        }
        if (pad.Ly > 192) {
            float nextX = playerX - cosf(playerAngle) * moveSpeed;
            float nextY = playerY - sinf(playerAngle) * moveSpeed;
            if (map[(int)nextY][(int)nextX] == 0) {
                playerX = nextX;
                playerY = nextY;
            }
        }
        if (pad.Lx < 64) playerAngle -= rotSpeed;
        if (pad.Lx > 192) playerAngle += rotSpeed;
        
        // Поворот кнопками L/R
        if (pad.Buttons & PSP_CTRL_LTRIGGER) playerAngle -= rotSpeed;
        if (pad.Buttons & PSP_CTRL_RTRIGGER) playerAngle += rotSpeed;

        // 2. Raycasting (Рендер)
        // Проходим по каждому столбцу экрана
        for (int x = 0; x < SCREEN_W; x++) {
            // Вычисляем угол луча
            float rayAngle = (playerAngle - 0.5f) + ((float)x / SCREEN_W);
            
            float rayDirX = cosf(rayAngle);
            float rayDirY = sinf(rayAngle);
            
            // DDA (Digital Differential Analyzer) алгоритм
            int mapX = (int)playerX;
            int mapY = (int)playerY;
            
            float sideDistX;
            float sideDistY;
            
            float deltaDistX = fabsf(1 / rayDirX);
            float deltaDistY = fabsf(1 / rayDirY);
            
            int stepX;
            int stepY;
            int hit = 0;
            int side;
            
            if (rayDirX < 0) {
                stepX = -1;
                sideDistX = (playerX - mapX) * deltaDistX;
            } else {
                stepX = 1;
                sideDistX = (mapX + 1.0f - playerX) * deltaDistX;
            }
            if (rayDirY < 0) {
                stepY = -1;
                sideDistY = (playerY - mapY) * deltaDistY;
            } else {
                stepY = 1;
                sideDistY = (mapY + 1.0f - playerY) * deltaDistY;
            }
            
            // Луч летит, пока не врежется в стену
            while (hit == 0) {
                if (sideDistX < sideDistY) {
                    sideDistX += deltaDistX;
                    mapX += stepX;
                    side = 0;
                } else {
                    sideDistY += deltaDistY;
                    mapY += stepY;
                    side = 1;
                }
                if (map[mapY][mapX] > 0) hit = 1;
            }
            
            // Вычисляем расстояние до стены
            float perpWallDist;
            if (side == 0) perpWallDist = (mapX - playerX + (1 - stepX) / 2) / rayDirX;
            else           perpWallDist = (mapY - playerY + (1 - stepY) / 2) / rayDirY;
            
            // Высота стены на экране
            int lineHeight = (int)(SCREEN_H / perpWallDist);
            
            int drawStart = -lineHeight / 2 + SCREEN_H / 2;
            if(drawStart < 0) drawStart = 0;
            int drawEnd = lineHeight / 2 + SCREEN_H / 2;
            if(drawEnd >= SCREEN_H) drawEnd = SCREEN_H - 1;
            
            // Цвет стены (зависит от стороны и расстояния)
            unsigned int color = 0xFFFFFFFF; // Белый
            if (side == 1) color = 0xFFAAAAAA; // Темнее для другой стороны
            
            // Затемнение по расстоянию
            int intensity = (int)(255 / (perpWallDist * 0.5f));
            if (intensity > 255) intensity = 255;
            if (intensity < 0) intensity = 0;
            unsigned int r = (color >> 16) & 0xFF;
            unsigned int g = (color >> 8) & 0xFF;
            unsigned int b = color & 0xFF;
            color = 0xFF000000 | ((r * intensity / 255) << 16) | ((g * intensity / 255) << 8) | (b * intensity / 255);
            
            // Рисуем вертикальную линию
            drawRect(x, drawStart, 1, drawEnd - drawStart, color);
        }

        sceDisplaySetFrameBuf(frameBuffer, BUF_WIDTH, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
        sceDisplayWaitVblankStart();
    }
    return 0;
}
