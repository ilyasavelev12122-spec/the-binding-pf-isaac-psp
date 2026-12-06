#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <stdlib.h>
#include <stdio.h>

PSP_MODULE_INFO("FlightSimPSP", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define SCREEN_W 480
#define SCREEN_H 272
#define BUF_WIDTH 512

unsigned int __attribute__((aligned(16))) frameBuffer[BUF_WIDTH * SCREEN_H];

// Цвета (в формате 0xAABBGGRR)
#define COLOR_BG 0xFF222222
#define COLOR_WALL 0xFF444444
#define COLOR_FLOOR 0xFF333333
#define COLOR_CARPET 0xFF2A1A4A
#define COLOR_WINDOW 0xFFAA8800
#define COLOR_SKIN 0xFFCBE5F5
#define COLOR_HAIR 0xFF1A2A4A
#define COLOR_SHIRT 0xFF3C40E7
#define COLOR_PANTS 0xFF502C3E

int main() {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    
    SceCtrlData pad;
    int score = 0;
    int currentPassenger = 0;
    int maxPassengers = 5;
    int gameState = 0;
    
    // Анимация прохожих
    float passerbyX = -50.0f;
    int passerbyDir = 1;
    int passerbyColor = 0xFF888888;

    while (1) {
        sceCtrlReadBufferPositive(&pad, 1);
        
        // Очистка экрана
        for (int i = 0; i < BUF_WIDTH * SCREEN_H; i++) frameBuffer[i] = COLOR_BG;

        // 1. Рисуем задник (стены, пол, окна)
        for (int y = 0; y < SCREEN_H; y++) {
            for (int x = 0; x < SCREEN_W; x++) {
                if (y < 50) frameBuffer[y * BUF_WIDTH + x] = COLOR_WALL; // Верхняя стена
                else if (y > 200) frameBuffer[y * BUF_WIDTH + x] = COLOR_FLOOR; // Пол
            }
        }
        // Ковровая дорожка
        for (int y = 220; y < 260; y++) {
            for (int x = 0; x < SCREEN_W; x++) {
                frameBuffer[y * BUF_WIDTH + x] = COLOR_CARPET;
            }
        }
        // Окна
        for (int i = 0; i < 4; i++) {
            for (int y = 60; y < 140; y++) {
                for (int x = 40 + i * 120; x < 100 + i * 120; x++) {
                    frameBuffer[y * BUF_WIDTH + x] = COLOR_WINDOW;
                }
            }
        }

        // 2. Рисуем прохожих (силуэты в проходе)
        passerbyX += passerbyDir * 2.0f;
        if (passerbyX > SCREEN_W + 50) { passerbyX = -50; passerbyDir = 1; }
        if (passerbyX < -50) { passerbyX = SCREEN_W + 50; passerbyDir = -1; }
        
        for (int y = 150; y < 220; y++) {
            for (int x = (int)passerbyX; x < (int)passerbyX + 20; x++) {
                if (x >= 0 && x < SCREEN_W) {
                    frameBuffer[y * BUF_WIDTH + x] = passerbyColor;
                }
            }
        }

        // 3. Рисуем пассажира в кресле (перед нами)
        int px = SCREEN_W / 2 - 40; // Центр экрана
        int py = 160;
        
        // Кресло
        for (int y = py - 10; y < py + 60; y++) {
            for (int x = px - 20; x < px + 60; x++) {
                frameBuffer[y * BUF_WIDTH + x] = 0xFF555555; 
            }
        }

        // Тело пассажира
        for (int y = py; y < py + 40; y++) {
            for (int x = px + 10; x < px + 40; x++) {
                frameBuffer[y * BUF_WIDTH + x] = COLOR_SHIRT;
            }
        }
        // Голова
        for (int y = py - 20; y < py + 10; y++) {
            for (int x = px + 15; x < px + 35; x++) {
                frameBuffer[y * BUF_WIDTH + x] = COLOR_SKIN;
            }
        }
        // Волосы
        for (int y = py - 25; y < py - 15; y++) {
            for (int x = px + 12; x < px + 38; x++) {
                frameBuffer[y * BUF_WIDTH + x] = COLOR_HAIR;
            }
        }

        // 4. Отрисовка заказа (геометрические фигуры вместо смайликов)
        int order = currentPassenger % 4;
        int bx = px + 20; // Центр облачка
        int by = py - 60;

        // Белое облачко
        for (int y = by - 15; y < by + 15; y++) {
            for (int x = bx - 20; x < bx + 20; x++) {
                frameBuffer[y * BUF_WIDTH + x] = 0xFFFFFFFF;
            }
        }

        if (order == 0) { 
            // БАГАЖ (Коричневый чемодан)
            for (int y = by - 5; y < by + 10; y++) {
                for (int x = bx - 10; x < bx + 10; x++) frameBuffer[y * BUF_WIDTH + x] = 0xFF1A2A5A;
            }
        } else if (order == 1) { 
            // ЕДА (Бургер)
            for (int y = by - 5; y < by; y++) for (int x = bx - 10; x < bx + 10; x++) frameBuffer[y * BUF_WIDTH + x] = 0xFF00AA00;
            for (int y = by; y < by + 5; y++) for (int x = bx - 10; x < bx + 10; x++) frameBuffer[y * BUF_WIDTH + x] = 0xFF0000AA;
        } else if (order == 2) { 
            // НАПИТОК (Стакан)
            for (int y = by - 5; y < by + 5; y++) {
                for (int x = bx - 5; x < bx + 5; x++) frameBuffer[y * BUF_WIDTH + x] = 0xFFFF8800;
            }
        } else if (order == 3) { 
            // РЕМЕНЬ (Пряжка)
            for (int y = by - 2; y < by + 2; y++) {
                for (int x = bx - 10; x < bx + 10; x++) frameBuffer[y * BUF_WIDTH + x] = 0xFF00FFFF;
            }
        }

        // 5. Управление
        if (gameState == 0) {
            if (pad.Buttons & PSP_CTRL_CROSS) {
                score += 50;
                currentPassenger++;
                sceKernelDelayThread(200000);
            }
            if (pad.Buttons & PSP_CTRL_CIRCLE) {
                currentPassenger++;
                sceKernelDelayThread(200000);
            }
        }

        // Вывод на экран
        sceDisplaySetFrameBuf(frameBuffer, BUF_WIDTH, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
        sceDisplayWaitVblankStart();
    }
    return 0;
}
