#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <math.h>

PSP_MODULE_INFO("Shooter", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define printf pspDebugScreenPrintf

typedef struct { float x, y; int hp; int lastShot; } Player;
typedef struct { float x, y; int lastShot; } Enemy;
typedef struct { float x, y, dx, dy; int life, enemy; } Bullet;

Player player = { 240, 136, 100, 0 };
Enemy enemies[2] = { {100, 100, 0}, {380, 200, 0} };
Bullet bullets[20];
int bulletCount = 0;

int main() {
    pspDebugScreenInit();
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    
    SceCtrlData pad;
    int frame = 0;

    while (1) {
        sceCtrlReadBufferPositive(&pad, 1);
        pspDebugScreenClear();
        
        // Управление
        if (pad.Buttons & PSP_CTRL_LEFT) player.x -= 2.0f;
        if (pad.Buttons & PSP_CTRL_RIGHT) player.x += 2.0f;
        if (pad.Buttons & PSP_CTRL_UP) player.y -= 2.0f;
        if (pad.Buttons & PSP_CTRL_DOWN) player.y += 2.0f;

        // Ограничиваем движение экраном
        if(player.x < 0) player.x = 0;
        if(player.x > 470) player.x = 470;
        if(player.y < 0) player.y = 0;
        if(player.y > 262) player.y = 262;

        // Стрельба
        if ((pad.Buttons & PSP_CTRL_CROSS) && player.lastShot <= 0 && bulletCount < 20) {
            bullets[bulletCount].x = player.x;
            bullets[bulletCount].y = player.y;
            bullets[bulletCount].dx = 5.0f;
            bullets[bulletCount].dy = 0.0f;
            bullets[bulletCount].life = 60;
            bullets[bulletCount].enemy = 0;
            bulletCount++;
            player.lastShot = 15;
        }
        if (player.lastShot > 0) player.lastShot--;

        // Логика пуль
        for (int i = 0; i < bulletCount; i++) {
            bullets[i].x += bullets[i].dx;
            bullets[i].y += bullets[i].dy;
            bullets[i].life--;
            
            if (bullets[i].life <= 0 || bullets[i].x > 480 || bullets[i].y > 272) {
                for (int j = i; j < bulletCount - 1; j++) bullets[j] = bullets[j+1];
                bulletCount--;
                i--;
            }
        }

        // Вывод (Текстовый режим)
        printf("HP: %d\n", player.hp);
        printf("Bullets: %d\n\n", bulletCount);
        
        // Рисуем игрока символом '@'
        pspDebugScreenSetXY((int)(player.x / 8), (int)(player.y / 8));
        printf("@");
        
        // Враги символом 'E'
        for (int i = 0; i < 2; i++) {
            pspDebugScreenSetXY((int)(enemies[i].x / 8), (int)(enemies[i].y / 8));
            printf("E");
        }
        
        // Пули символом '*'
        for (int i = 0; i < bulletCount; i++) {
            pspDebugScreenSetXY((int)(bullets[i].x / 8), (int)(bullets[i].y / 8));
            printf("*");
        }

        sceDisplayWaitVblankStart();
        frame++;
    }
    return 0;
}
