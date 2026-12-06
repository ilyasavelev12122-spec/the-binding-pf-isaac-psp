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
#define COLOR_BG 0xFFD0D0D0      // Светло-серый (стены)
#define COLOR_FLOOR 0xFFA0A0A0   // Пол
#define COLOR_CARPET 0xFF502A3A  // Ковровая дорожка
#define COLOR_WINDOW 0xFF00AAFF  // Окна
#define COLOR_SEAT 0xFF666666    // Кресло
#define COLOR_SKIN 0xFFF5CBA7    // Кожа
#define COLOR_HAIR 0xFF4A2A1A    // Волосы
#define COLOR_SHIRT 0xFFE74C3C   // Красная футболка
#define COLOR_PANTS 0xFF2C3E50   // Синие джинсы
#define COLOR_PASSERBY 0xFF888888 // Серые прохожие

// Выбранный предмет (0 - багаж, 1 - еда, 2 - напиток, 3 - ремень)
int selectedItem = 0;
int isSelecting = 0; // Флаг, что мы выбираем предмет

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

int main() {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    
    SceCtrlData pad;
    int score = 0;
    int currentPassenger = 0;
    int maxPassengers = 5;

    // Прохожие
    float passerbyX[3] = {-100.0f, -200.0f, -300.0f};
    int passerbyDir[3] = {1, 1, 1};

    while (1) {
        sceCtrlReadBufferPositive(&pad, 1);
        
        // Очистка экрана
        for (int i = 0; i < BUF_WIDTH * SCREEN_H; i++) frameBuffer[i] = COLOR_BG;

        // 1. Фон (Салон)
        drawRect(0, 0, SCREEN_W, 50, 0xFFB0B0B0); // Потолок
        drawRect(0, 200, SCREEN_W, 72, COLOR_FLOOR); // Пол
        drawRect(0, 220, SCREEN_W, 40, COLOR_CARPET); // Дорожка
        
        // Окна
        for (int i = 0; i < 4; i++) {
            drawRect(40 + i * 120, 60, 60, 80, COLOR_WINDOW);
            drawRect(40 + i * 120, 60, 60, 10, 0xFFFFFFFF); // Блик
        }

        // 2. Прохожие (если не выбираем предмет)
        if (!isSelecting) {
            for (int i = 0; i < 3; i++) {
                passerbyX[i] += passerbyDir[i] * 1.5f;
                if (passerbyX[i] > SCREEN_W + 50) passerbyX[i] = -50;
                if (passerbyX[i] < -50) passerbyX[i] = SCREEN_W + 50;
                
                // Рисуем детализированного прохожего (сбоку)
                int px = (int)passerbyX[i];
                int py = 150;
                // Голова
                drawRect(px + 10, py, 15, 15, 0xFF222222);
                // Тело
                drawRect(px + 5, py + 15, 25, 30, COLOR_PASSERBY);
                // Руки
                drawRect(px, py + 20, 5, 15, COLOR_PASSERBY);
                drawRect(px + 30, py + 20, 5, 15, COLOR_PASSERBY);
                // Ноги
                drawRect(px + 8, py + 45, 8, 20, 0xFF333333);
                drawRect(px + 20, py + 45, 8, 20, 0xFF333333);
            }
        }

        // 3. Пассажир (Вид сбоку)
        if (currentPassenger < maxPassengers) {
            int px = SCREEN_W / 2 - 30;
            int py = 140;

            // Кресло
            drawRect(px - 20, py - 20, 100, 80, COLOR_SEAT);
            drawRect(px - 30, py + 60, 120, 20, 0xFF555555);

            // Пассажир (Профиль)
            // Нога
            drawRect(px + 10, py + 40, 40, 20, COLOR_PANTS);
            drawRect(px + 45, py + 40, 15, 30, COLOR_PANTS);
            drawRect(px + 40, py + 65, 20, 10, 0xFF555555); // Обувь
            
            // Тело
            drawRect(px + 5, py, 30, 40, COLOR_SHIRT);
            
            // Рука
            drawRect(px + 30, py + 15, 20, 10, COLOR_SKIN);
            
            // Голова (В профиль)
            drawRect(px + 10, py - 25, 20, 25, COLOR_SKIN);
            // Волосы (сзади)
            drawRect(px + 5, py - 30, 15, 15, COLOR_HAIR);
            // Глаз
            drawRect(px + 25, py - 15, 4, 4, 0xFF000000);

            // 4. Отрисовка хотбара внизу
            drawRect(0, SCREEN_H - 40, SCREEN_W, 40, 0xFF222222);
            
            // Иконки в хотбаре
            // Багаж (X)
            drawRect(20, SCREEN_H - 30, 20, 20, selectedItem == 0 ? 0xFFFF00 : 0xFF888888);
            // Еда (O)
            drawRect(120, SCREEN_H - 30, 20, 20, selectedItem == 1 ? 0xFFFF00 : 0xFF888888);
            // Напиток (Квадрат)
            drawRect(220, SCREEN_H - 30, 20, 20, selectedItem == 2 ? 0xFFFF00 : 0xFF888888);
            // Ремень (Треугольник)
            drawRect(320, SCREEN_H - 30, 20, 20, selectedItem == 3 ? 0xFFFF00 : 0xFF888888);

            // Логика выбора
            if (pad.Buttons & PSP_CTRL_CROSS) { selectedItem = 0; isSelecting = 1; }
            if (pad.Buttons & PSP_CTRL_CIRCLE) { selectedItem = 1; isSelecting = 1; }
            if (pad.Buttons & PSP_CTRL_SQUARE) { selectedItem = 2; isSelecting = 1; }
            if (pad.Buttons & PSP_CTRL_TRIANGLE) { selectedItem = 3; isSelecting = 1; }

            // Если выбрали предмет и нажали вверх (или что-то еще) - отдаем
            if ((pad.Buttons & PSP_CTRL_UP) && isSelecting) {
                score += 50;
                currentPassenger++;
                isSelecting = 0; // Сбрасываем выбор
                sceKernelDelayThread(200000);
            }
        }

        // Вывод на экран
        sceDisplaySetFrameBuf(frameBuffer, BUF_WIDTH, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
        sceDisplayWaitVblankStart();
    }
    return 0;
}
