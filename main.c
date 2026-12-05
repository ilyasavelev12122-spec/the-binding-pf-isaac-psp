#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <math.h>
#include <oslib/oslib.h>

PSP_MODULE_INFO("HotlinePSP", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define SCREEN_W 480
#define SCREEN_H 272

typedef struct { float x, y, angle; int hp; int lastShot; } Player;
typedef struct { float x, y; int hp; int lastShot; } Enemy;
typedef struct { float x, y, dx, dy; int life, enemy; } Bullet;

Player player = { 240, 136, 0, 100, 0 };
Enemy enemies[2] = { {100, 100, 1, 0}, {380, 200, 1, 0} };
Bullet bullets[30];
int bulletCount = 0;

int checkWallCollision(float x, float y) {
    if (x < 10 || x > SCREEN_W - 20 || y < 10 || y > SCREEN_H - 20) return 1;
    return 0;
}

int main() {
    // Инициализация графики OSLIB
    oslInit(0);
    oslInitGfx(OSL_PF_8888, 1);
    oslInitConsole();
    
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    
    SceCtrlData pad;
    OSL_COLOR colWhite = {255, 255, 255, 255};
    OSL_COLOR colRed = {255, 0, 0, 255};
    OSL_COLOR colYellow = {255, 255, 0, 255};
    OSL_COLOR colBlue = {0, 0, 255, 255};

    while (1) {
        oslStartDrawing(); // Начало кадра
        oslClearScreen(RGB(0, 0, 0)); // Черный фон
        
        sceCtrlReadBufferPositive(&pad, 1);
        
        // 1. Управление
        float moveX = 0, moveY = 0;
        if (pad.Buttons & PSP_CTRL_LEFT) moveX = -3.0f;
        if (pad.Buttons & PSP_CTRL_RIGHT) moveX = 3.0f;
        if (pad.Buttons & PSP_CTRL_UP) moveY = -3.0f;
        if (pad.Buttons & PSP_CTRL_DOWN) moveY = 3.0f;

        if (!checkWallCollision(player.x + moveX, player.y)) player.x += moveX;
        if (!checkWallCollision(player.x, player.y + moveY)) player.y += moveY;

        if (pad.Buttons & PSP_CTRL_SQUARE) player.angle -= 0.1f;
        if (pad.Buttons & PSP_CTRL_CIRCLE) player.angle += 0.1f;

        // Стрельба
        if ((pad.Buttons & PSP_CTRL_CROSS) && player.lastShot <= 0 && bulletCount < 30) {
            bullets[bulletCount].x = player.x;
            bullets[bulletCount].y = player.y;
            bullets[bulletCount].dx = cosf(player.angle) * 6.0f;
            bullets[bulletCount].dy = sinf(player.angle) * 6.0f;
            bullets[bulletCount].life = 60;
            bullets[bulletCount].enemy = 0;
            bulletCount++;
            player.lastShot = 15;
        }
        if (player.lastShot > 0) player.lastShot--;

        // 2. Логика пуль
        for (int i = 0; i < bulletCount; i++) {
            bullets[i].x += bullets[i].dx;
            bullets[i].y += bullets[i].dy;
            bullets[i].life--;
            
            if (bullets[i].life <= 0 || checkWallCollision(bullets[i].x, bullets[i].y)) {
                for (int j = i; j < bulletCount - 1; j++) bullets[j] = bullets[j+1];
                bulletCount--; i--;
            } else {
                if (!bullets[i].enemy) {
                    for(int e = 0; e < 2; e++) {
                        if (enemies[e].hp > 0 && fabs(bullets[i].x - enemies[e].x) < 12 && fabs(bullets[i].y - enemies[e].y) < 12) {
                            enemies[e].hp = 0;
                            for (int j = i; j < bulletCount - 1; j++) bullets[j] = bullets[j+1];
                            bulletCount--; i--; break;
                        }
                    }
                } else {
                    if (fabs(bullets[i].x - player.x) < 12 && fabs(bullets[i].y - player.y) < 12) {
                        player.hp -= 20;
                        for (int j = i; j < bulletCount - 1; j++) bullets[j] = bullets[j+1];
                        bulletCount--; i--;
                    }
                }
            }
        }

        // 3. Враги
        for (int e = 0; e < 2; e++) {
            if (enemies[e].hp > 0) {
                enemies[e].lastShot++;
                if (enemies[e].lastShot > 120 && bulletCount < 30) {
                    float angleToPlayer = atan2f(player.y - enemies[e].y, player.x - enemies[e].x);
                    bullets[bulletCount].x = enemies[e].x;
                    bullets[bulletCount].y = enemies[e].y;
                    bullets[bulletCount].dx = cosf(angleToPlayer) * 3.5f;
                    bullets[bulletCount].dy = sinf(angleToPlayer) * 3.5f;
                    bullets[bulletCount].life = 100;
                    bullets[bulletCount].enemy = 1;
                    bulletCount++;
                    enemies[e].lastShot = 0;
                }
            }
        }

        // 4. Отрисовка графики (квадраты)
        // Стены (синяя рамка)
        oslDrawFillRect(0, 0, SCREEN_W, 10, colBlue); // Верх
        oslDrawFillRect(0, SCREEN_H - 10, SCREEN_W, 10, colBlue); // Низ
        oslDrawFillRect(0, 0, 10, SCREEN_H, colBlue); // Лево
        oslDrawFillRect(SCREEN_W - 10, 0, 10, SCREEN_H, colBlue); // Право

        // Игрок (Белый квадрат)
        oslDrawFillRect(player.x - 5, player.y - 5, 10, 10, colWhite);
        
        // Враги (Красные квадраты)
        for (int e = 0; e < 2; e++) {
            if (enemies[e].hp > 0) {
                oslDrawFillRect(enemies[e].x - 5, enemies[e].y - 5, 10, 10, colRed);
            }
        }

        // Пули (Желтые квадраты)
        for (int i = 0; i < bulletCount; i++) {
            oslDrawFillRect(bullets[i].x - 2, bullets[i].y - 2, 4, 4, colYellow);
        }

        // Интерфейс
        oslDrawString(15, 15, "HP: ");
        // Рисуем полоску здоровья
        oslDrawFillRect(50, 15, player.hp, 10, colRed);

        // Смерть
        if (player.hp <= 0) {
            oslClearScreen(RGB(0,0,0));
            oslDrawString(180, 130, "GAME OVER");
            oslEndDrawing();
            oslSyncFrame();
            while (!(pad.Buttons & PSP_CTRL_START)) { sceCtrlReadBufferPositive(&pad, 1); }
            player.hp = 100; player.x = 240; player.y = 136;
            enemies[0].hp = 1; enemies[1].hp = 1;
            bulletCount = 0;
        }

        oslEndDrawing(); // Конец кадра
        oslSyncFrame(); // Синхронизация с 60 FPS
    }
    return 0;
}
