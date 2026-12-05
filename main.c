#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <math.h>
#include <oslib/oslib.h>

PSP_MODULE_INFO("HotlineMiamiPSP", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define SCREEN_W 480
#define SCREEN_H 272

typedef struct { float x, y, angle; int hp; int lastShot; int isDead; } Player;
typedef struct { float x, y; int hp; int lastShot; int isDead; } Enemy;
typedef struct { float x, y, dx, dy; int life, enemy; } Bullet;

Player player = { 240, 136, 0, 100, 0, 0 };
Enemy enemies[3] = { 
    {100, 100, 1, 0, 0}, 
    {380, 200, 1, 0, 0},
    {240, 50, 1, 0, 0}
};
Bullet bullets[30];
int bulletCount = 0;

int checkWallCollision(float x, float y) {
    if (x < 10 || x > SCREEN_W - 20 || y < 10 || y > SCREEN_H - 20) return 1;
    return 0;
}

int main() {
    oslInit(0);
    oslInitGfx(OSL_PF_8888, 1);
    oslInitAudio();
    
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    
    SceCtrlData pad;
    OSL_COLOR colRed = {255, 0, 0};
    OSL_COLOR colWhite = {255, 255, 255};
    OSL_COLOR colBlue = {0, 0, 255};
    OSL_COLOR colYellow = {255, 255, 0};

    while (1) {
        oslStartDrawing();
        oslClearScreen(RGB(20, 20, 20)); // Темный фон
        
        sceCtrlReadBufferPositive(&pad, 1);
        
        // --- УПРАВЛЕНИЕ ---
        if (!player.isDead) {
            float moveX = 0, moveY = 0;
            if (pad.Buttons & PSP_CTRL_LEFT) moveX = -3.0f;
            if (pad.Buttons & PSP_CTRL_RIGHT) moveX = 3.0f;
            if (pad.Buttons & PSP_CTRL_UP) moveY = -3.0f;
            if (pad.Buttons & PSP_CTRL_DOWN) moveY = 3.0f;

            if (!checkWallCollision(player.x + moveX, player.y)) player.x += moveX;
            if (!checkWallCollision(player.x, player.y + moveY)) player.y += moveY;

            // Поворот (Стик или кнопки)
            player.angle = atan2f(pad.Ly - 128, pad.Lx - 128);

            // Стрельба
            if ((pad.Buttons & PSP_CTRL_CROSS) && player.lastShot <= 0 && bulletCount < 30) {
                bullets[bulletCount].x = player.x;
                bullets[bulletCount].y = player.y;
                bullets[bulletCount].dx = cosf(player.angle) * 8.0f;
                bullets[bulletCount].dy = sinf(player.angle) * 8.0f;
                bullets[bulletCount].life = 60;
                bullets[bulletCount].enemy = 0;
                bulletCount++;
                player.lastShot = 10;
            }
            if (player.lastShot > 0) player.lastShot--;
        }

        // --- ПУЛИ ---
        for (int i = 0; i < bulletCount; i++) {
            bullets[i].x += bullets[i].dx;
            bullets[i].y += bullets[i].dy;
            bullets[i].life--;
            
            if (bullets[i].life <= 0 || checkWallCollision(bullets[i].x, bullets[i].y)) {
                for (int j = i; j < bulletCount - 1; j++) bullets[j] = bullets[j+1];
                bulletCount--; i--;
            } else {
                if (!bullets[i].enemy) {
                    for(int e = 0; e < 3; e++) {
                        if (!enemies[e].isDead && fabs(bullets[i].x - enemies[e].x) < 12 && fabs(bullets[i].y - enemies[e].y) < 12) {
                            enemies[e].isDead = 1;
                            for (int j = i; j < bulletCount - 1; j++) bullets[j] = bullets[j+1];
                            bulletCount--; i--; break;
                        }
                    }
                } else {
                    if (!player.isDead && fabs(bullets[i].x - player.x) < 12 && fabs(bullets[i].y - player.y) < 12) {
                        player.hp -= 100;
                        player.isDead = 1;
                        for (int j = i; j < bulletCount - 1; j++) bullets[j] = bullets[j+1];
                        bulletCount--; i--;
                    }
                }
            }
        }

        // --- ВРАГИ ---
        for (int e = 0; e < 3; e++) {
            if (!enemies[e].isDead) {
                float dist = sqrtf(pow(player.x - enemies[e].x, 2) + pow(player.y - enemies[e].y, 2));
                if (dist < 250 && !player.isDead) {
                    enemies[e].lastShot++;
                    if (enemies[e].lastShot > 60 && bulletCount < 30) {
                        float angleToPlayer = atan2f(player.y - enemies[e].y, player.x - enemies[e].x);
                        bullets[bulletCount].x = enemies[e].x;
                        bullets[bulletCount].y = enemies[e].y;
                        bullets[bulletCount].dx = cosf(angleToPlayer) * 5.0f;
                        bullets[bulletCount].dy = sinf(angleToPlayer) * 5.0f;
                        bullets[bulletCount].life = 100;
                        bullets[bulletCount].enemy = 1;
                        bulletCount++;
                        enemies[e].lastShot = 0;
                    }
                }
            }
        }

        // --- ОТРИСОВКА ---
        // Стены (Рамка)
        oslDrawFillRect(0, 0, SCREEN_W, 10, colBlue);
        oslDrawFillRect(0, SCREEN_H - 10, SCREEN_W, 10, colBlue);
        oslDrawFillRect(0, 0, 10, SCREEN_H, colBlue);
        oslDrawFillRect(SCREEN_W - 10, 0, 10, SCREEN_H, colBlue);

        // Враги
        for (int e = 0; e < 3; e++) {
            if (!enemies[e].isDead) {
                oslDrawFillRect(enemies[e].x - 6, enemies[e].y - 6, 12, 12, colRed);
            } else {
                oslDrawFillRect(enemies[e].x - 6, enemies[e].y - 6, 12, 12, RGB(100, 0, 0));
            }
        }

        // Игрок
        if (!player.isDead) {
            oslDrawFillRect(player.x - 6, player.y - 6, 12, 12, colWhite);
        }

        // Пули
        for (int i = 0; i < bulletCount; i++) {
            if (bullets[i].enemy) {
                oslDrawFillRect(bullets[i].x - 2, bullets[i].y - 2, 4, 4, colRed);
            } else {
                oslDrawFillRect(bullets[i].x - 2, bullets[i].y - 2, 4, 4, colYellow);
            }
        }

        // HP
        oslDrawFillRect(15, 15, 100, 10, colRed);
        oslDrawFillRect(15, 15, player.hp, 10, RGB(0, 255, 0));

        // Смерть и рестарт
        if (player.isDead) {
            oslDrawString(180, 130, "YOU DIED");
            oslDrawString(150, 150, "Press START to restart");
            oslEndDrawing();
            oslSyncFrame();
            while (!(pad.Buttons & PSP_CTRL_START)) { sceCtrlReadBufferPositive(&pad, 1); }
            
            // Рестарт
            player.hp = 100; player.isDead = 0; player.x = 240; player.y = 136;
            for(int e = 0; e < 3; e++) { enemies[e].hp = 1; enemies[e].isDead = 0; }
            bulletCount = 0;
        }

        oslEndDrawing();
        oslSyncFrame();
    }
    return 0;
}
