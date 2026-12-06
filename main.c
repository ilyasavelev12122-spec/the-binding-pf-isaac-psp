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

// Цвета
#define COLOR_BG 0xFFD0D0D0
#define COLOR_FLOOR 0xFFA0A0A0
#define COLOR_CARPET 0xFF502A3A
#define COLOR_WINDOW 0xFF00AAFF
#define COLOR_SEAT 0xFF666666
#define COLOR_SKIN 0xFFCBE5F5
#define COLOR_HAIR 0xFF1A2A4A
#define COLOR_SHIRT 0xFFE74C3C
#define COLOR_PANTS 0xFF2C3E50
#define COLOR_PASSERBY 0xFF888888

int selectedItem = 0;
int isSelecting = 0; 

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

// Функция рисования облачка
void drawCloud(int x, int y, int type) {
    // Белое облачко
    drawRect(x - 20, y - 15, 40, 30, 0xFFFFFFFF);
    drawRect(x - 15, y - 20, 30, 10, 0xFFFFFFFF);
    drawRect(x - 10, y + 15, 20, 5, 0xFFFFFFFF); // Хвостик

    // Иконка заказа
    if (type == 0) { // Багаж
        drawRect(x - 10, y - 10, 20, 20, 0xFF1A2A5A);
        drawRect(x - 5, y - 15, 10, 5, 0xFF000000); // Ручка
    } else if (type == 1) { // Еда (бургер)
        drawRect(x - 12, y - 8, 24, 6, 0xFFF4A460); // Верх булки
        drawRect(x - 12, y - 2, 24, 4, 0xFF00AA00); // Салат
        drawRect(x - 12, y + 2, 24, 6, 0xFF8B0000); // Котлета
        drawRect(x - 12, y + 8, 24, 6, 0xFFF4A460); // Низ
    } else if (type == 2) { // Напиток (стакан)
        drawRect(x - 8, y - 10, 16, 20, 0xFFFF8800);
        drawRect(x - 10, y - 12, 20, 4, 0xFFFFFFFF); // Крышка
    } else if (type == 3) { // Ремень
        drawRect(x - 15, y - 5, 30, 10, 0xFF222222);
        drawRect(x - 5, y - 8, 10, 16, 0xFFFFCC00); // Пряжка
    }
}

int main() {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    
    SceCtrlData pad;
    int score = 0;
    int currentPassenger = 0;
    int maxPassengers = 5;

    float passerbyX = -100.0f;
    int passerbyDir = 1;

    while (1) {
        sceCtrlReadBufferPositive(&pad, 1);
        
        // Очистка
        for (int i = 0; i < BUF_WIDTH * SCREEN_H; i++) frameBuffer[i] = COLOR_BG;

        // 1. Фон
        drawRect(0, 0, SCREEN_W, 50, 0xFFB0B0B0); 
        drawRect(0, 200, SCREEN_W, 72, COLOR_FLOOR); 
        drawRect(0, 220, SCREEN_W, 40, COLOR_CARPET); 
        
        // Окна
        for (int i = 0; i < 4; i++) {
            drawRect(40 + i * 120, 60, 60, 80, COLOR_WINDOW);
            drawRect(40 + i * 120, 60, 60, 10, 0xFFFFFFFF); 
        }

        // 2. Прохожий (строго сбоку)
        if (!isSelecting) {
            passerbyX += passerbyDir * 1.5f;
            if (passerbyX > SCREEN_W + 50) passerbyX = -50;
            
            int px = (int)passerbyX;
            int py = 140;
            // Голова (профиль)
            drawRect(px, py, 15, 15, COLOR_PASSERBY);
            drawRect(px + 15, py + 5, 3, 3, 0xFF000000); // Глаз
            // Тело
            drawRect(px + 2, py + 15, 15, 25, COLOR_PASSERBY);
            // Рука
            drawRect(px - 5, py + 20, 7, 5, COLOR_PASSERBY);
            drawRect(px + 15, py + 20, 7, 5, COLOR_PASSERBY);
            // Ноги
            drawRect(px + 2, py + 40, 5, 20, COLOR_PASSERBY);
            drawRect(px + 12, py + 40, 5, 20, COLOR_PASSERBY);
        }

        // 3. Пассажир (строго сбоку)
        if (currentPassenger < maxPassengers) {
            int px = SCREEN_W / 2 - 30;
            int py = 140;

            // Кресло (профиль)
            // Спинка
            drawRect(px - 20, py - 20, 20, 80, COLOR_SEAT);
            // Сиденье
            drawRect(px - 20, py + 40, 60, 15, COLOR_SEAT);
            // Ножки
            drawRect(px - 15, py + 55, 5, 20, 0xFF333333);
            drawRect(px + 30, py + 55, 5, 20, 0xFF333333);

            // Пассажир (профиль)
            // Нога (бедро и голень)
            drawRect(px, py + 40, 30, 15, COLOR_PANTS); // Бедро
            drawRect(px + 20, py + 40, 10, 25, COLOR_PANTS); // Голень
            drawRect(px + 15, py + 65, 15, 5, 0xFF000000); // Обувь

            // Тело (спина)
            drawRect(px + 5, py, 15, 40, COLOR_SHIRT);
            // Рука
            drawRect(px + 20, py + 10, 15, 5, COLOR_SKIN);
            
            // Голова (профиль)
            drawRect(px + 2, py - 25, 15, 25, COLOR_SKIN);
            // Волосы
            drawRect(px - 2, py - 30, 15, 15, COLOR_HAIR);
            // Глаз
            drawRect(px + 15, py - 15, 3, 3, 0xFF000000);

            // 4. Облачко с заказом
            int order = currentPassenger % 4;
            drawCloud(px + 10, py - 70, order);
            
            // 5. Хотбар
            drawRect(0, SCREEN_H - 40, SCREEN_W, 40, 0xFF222222);
            
            drawRect(20, SCREEN_H - 30, 20, 20, selectedItem == 0 ? 0xFFFF00 : 0xFF888888);
            drawRect(120, SCREEN_H - 30, 20, 20, selectedItem == 1 ? 0xFFFF00 : 0xFF888888);
            drawRect(220, SCREEN_H - 30, 20, 20, selectedItem == 2 ? 0xFFFF00 : 0xFF888888);
            drawRect(320, SCREEN_H - 30, 20, 20, selectedItem == 3 ? 0xFFFF00 : 0xFF888888);

            // Логика выбора
            if (pad.Buttons & PSP_CTRL_CROSS) { selectedItem = 0; isSelecting = 1; }
            if (pad.Buttons & PSP_CTRL_CIRCLE) { selectedItem = 1; isSelecting = 1; }
            if (pad.Buttons & PSP_CTRL_SQUARE) { selectedItem = 2; isSelecting = 1; }
            if (pad.Buttons & PSP_CTRL_TRIANGLE) { selectedItem = 3; isSelecting = 1; }

            // Отдать предмет (стрелка вверх)
            if ((pad.Buttons & PSP_CTRL_UP) && isSelecting) {
                if (selectedItem == order) {
                    score += 50;
                }
                currentPassenger++;
                isSelecting = 0; 
                sceKernelDelayThread(200000);
            }
        }

        sceDisplaySetFrameBuf(frameBuffer, BUF_WIDTH, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
        sceDisplayWaitVblankStart();
    }
    return 0;
}
