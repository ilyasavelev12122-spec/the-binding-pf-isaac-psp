#include <pspkernel.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>

PSP_MODULE_INFO("LastOfUs_Prologue", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define SCREEN_W 480
#define SCREEN_H 272
#define BUF_WIDTH 512

unsigned int __attribute__((aligned(16))) frameBuffer[BUF_WIDTH * SCREEN_H];

// Локации (0 - Спальня, 1 - Коридор, 2 - Кухня)
int currentRoom = 0;
float playerX = 240, playerY = 200;
float playerSpeed = 2.5f;
int isMoving = 0;
float walkTimer = 0;

// Для переходов
int transitionTimer = 0;
int isTransitioning = 0;

void drawRect(int x, int y, int w, int h, unsigned int color) {
    for (int i = y; i < y + h; i++) {
        for (int j = x; j < x + w; j++) {
            if (i >= 0 && i < SCREEN_H && j >= 0 && j < SCREEN_W) {
                frameBuffer[i * BUF_WIDTH + j] = color;
            }
        }
    }
}

void drawSarah(int x, int y, int moving) {
    // Тень
    drawRect(x - 12, y + 15, 24, 5, 0xFF222222);
    
    // Ноги
    int legOffset = moving ? (int)(sinf(walkTimer) * 4) : 0;
    drawRect(x - 6, y + 10, 5, 10 + legOffset, 0xFF2B1B10);
    drawRect(x + 1, y + 10, 5, 10 - legOffset, 0xFF2B1B10);

    // Тело (пижама)
    drawRect(x - 10, y - 10, 20, 20, 0xFF8888CC); // Светло-синяя пижама
    // Руки
    drawRect(x - 15, y - 5, 5, 15, 0xFF8888CC);
    drawRect(x + 10, y - 5, 5, 15, 0xFF8888CC);
    
    // Голова
    drawRect(x - 7, y - 25, 14, 15, 0xFFD2A679);
    // Волосы
    drawRect(x - 8, y - 28, 16, 5, 0xFF4A3B2A);
}

// --- ОТРИСОВКА КОМНАТ ---
void drawRoom0() { // Спальня
    drawRect(0, 0, SCREEN_W, SCREEN_H, 0xFF2A2A2A); // Стены
    drawRect(100, 50, 280, 150, 0xFF111111); // Окно
    drawRect(200, 200, 80, 60, 0xFF3E5C3E); // Кровать
    // Дверь (Выход)
    drawRect(350, 100, 40, 80, 0xFF000000); 
    drawRect(350, 100, 40, 2, 0xFFFFFFFF); // Ручка
}

void drawRoom1() { // Коридор
    drawRect(0, 0, SCREEN_W, SCREEN_H, 0xFF1A1A1A);
    // Ковер
    drawRect(50, 0, 380, SCREEN_H, 0xFF881111);
    // Двери слева и справа
    drawRect(50, 100, 20, 80, 0xFF000000); 
    drawRect(410, 100, 20, 80, 0xFF000000);
}

void drawRoom2() { // Кухня
    drawRect(0, 0, SCREEN_W, SCREEN_H, 0xFF444444);
    drawRect(100, 100, 100, 80, 0xFFAAAAAA); // Стол
    drawRect(300, 50, 50, 100, 0xFF222222); // Холодильник
    // Выход
    drawRect(200, 200, 80, 40, 0xFF000000);
}

int main() {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    SceCtrlData pad;

    while (1) {
        sceCtrlReadBufferPositive(&pad, 1);

        if (isTransitioning) {
            // Логика перехода (затемнение)
            transitionTimer++;
            if (transitionTimer > 30) {
                isTransitioning = 0;
                transitionTimer = 0;
                // Меняем комнату
                if (currentRoom == 0) { currentRoom = 1; playerX = 100; playerY = 150; } // В коридор
                else if (currentRoom == 1) { currentRoom = 2; playerX = 240; playerY = 200; } // На кухню
                else { currentRoom = 0; playerX = 240; playerY = 200; } // Обратно в спальню
            }
        } else {
            // --- ОТРИСОВКА ТЕКУЩЕЙ КОМНАТЫ ---
            if (currentRoom == 0) drawRoom0();
            else if (currentRoom == 1) drawRoom1();
            else drawRoom2();

            // --- УПРАВЛЕНИЕ ---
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
            if (playerX < 50) playerX = 50;
            if (playerX > 430) playerX = 430;
            if (playerY < 50) playerY = 50;
            if (playerY > 230) playerY = 230;

            // Проверка на переход
            if (currentRoom == 0 && playerX > 380 && playerY > 100 && playerY < 180) {
                isTransitioning = 1;
            }
            if (currentRoom == 1 && playerX > 400) {
                isTransitioning = 1;
            }
            if (currentRoom == 2 && playerY > 200 && playerX > 200 && playerX < 280) {
                isTransitioning = 1;
            }

            drawSarah((int)playerX, (int)playerY, isMoving);
        }

        // Затемнение (эффект перехода)
        if (isTransitioning) {
            int alpha = (transitionTimer < 15) ? (transitionTimer * 15) : ((30 - transitionTimer) * 15);
            for (int i = 0; i < BUF_WIDTH * SCREEN_H; i++) {
                unsigned int c = frameBuffer[i];
                unsigned int r = ((c >> 0) & 0xFF) * (255 - alpha) / 255;
                unsigned int g = ((c >> 8) & 0xFF) * (255 - alpha) / 255;
                unsigned int b = ((c >> 16) & 0xFF) * (255 - alpha) / 255;
                frameBuffer[i] = 0xFF000000 | (b << 16) | (g << 8) | r;
            }
        }

        // Вывод
        sceDisplaySetFrameBuf(frameBuffer, BUF_WIDTH, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
        sceDisplayWaitVblankStart();
    }
    return 0;
}
