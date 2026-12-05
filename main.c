#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <math.h>

PSP_MODULE_INFO("HotlinePSP", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define printf pspDebugScreenPrintf
#define SCREEN_W 480
#define SCREEN_H 272

typedef struct { float x, y; int hp; int hasGun; int attackCooldown; } Player;
typedef struct { float x, y; int hp; int state; int attackCooldown; } Enemy;
typedef struct { float x, y, dx, dy; int life, enemy; } Bullet;

Player player = { 100, 136, 100, 0, 0 }; // Игрок без оружия
Enemy enemies[3] = { 
    {380, 100, 1, 0, 0}, 
    {380, 200, 1, 0, 0}, 
    {240, 50, 1, 0, 0} 
};
Bullet bullets[30];
int bulletCount = 0;

// Функция для рисования круга (псевдографикой)
void drawCircle(float cx, float cy, int radius, unsigned int color, int isPlayer) {
    pspDebugScreenSetTextColor(color);
    int r = radius / 8;
    for (int y = -r; y <= r; y++) {
        for (int x = -r; x <= r; x++) {
            // Условие круга
            if (x*x + y*y <= r*r) {
                pspDebugScreenSetXY((int)(cx / 8) + x, (int)(cy / 8) + y);
                // Чтобы круг не был сплошным, рисуем контур
                if (x*x + y*y > (r-1)*(r-1)) {
                    printf("O");
                } else {
                    // Внутри круга пусто или точка (для игрока)
                    if (isPlayer && x == 0 && y == 0) printf("+");
                    else printf(" ");
                }
            }
        }
    }
}

int main() {
    pspDebugScreenInit();
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    
    SceCtrlData pad;

    while (1) {
        sceCtrlReadBufferPositive(&pad, 1);
        pspDebugScreenClear();
        
        // 1. Движение (Стик или крестовина)
        float moveX = 0, moveY = 0;
        if (pad.Buttons & PSP_CTRL_LEFT) moveX = -2.5f;
        if (pad.Buttons & PSP_CTRL_RIGHT) moveX = 2.5f;
        if (pad.Buttons & PSP_CTRL_UP) moveY = -2.5f;
        if (pad.Buttons & PSP_CTRL_DOWN) moveY = 2.5f;

        player.x += moveX;
        player.y += moveY;

        // Ограничение по экрану
        if (player.x < 30) player.x = 30;
        if (player.x > SCREEN_W - 30) player.x = SCREEN_W - 30;
        if (player.y < 30) player.y = 30;
        if (player.y > SCREEN_H - 30) player.y = SCREEN_H - 30;

        // 2. Атака и поворот (Треугольник, Квадрат, Круг, Крест)
        int attackDir = -1; // 0 - вправо, 1 - влево, 2 - вверх, 3 - вниз
        if (pad.Buttons & PSP_CTRL_TRIANGLE) attackDir = 2; // Вверх
        if (pad.Buttons & PSP_CTRL_CROSS) attackDir = 3;    // Вниз
        if (pad.Buttons & PSP_CTRL_CIRCLE) attackDir = 1;   // Влево
        if (pad.Buttons & PSP_CTRL_SQUARE) attackDir = 0;   // Вправо

        if (attackDir != -1 && player.attackCooldown <= 0) {
            if (player.hasGun) {
                // Стрельба
                float dx = 0, dy = 0;
                if (attackDir == 0) dx = 8; // Вправо
                if (attackDir == 1) dx = -8; // Влево
                if (attackDir == 2) dy = -8; // Вверх
                if (attackDir == 3) dy = 8;  // Вниз

                bullets[bulletCount].x = player.x;
                bullets[bulletCount].y = player.y;
                bullets[bulletCount].dx = dx;
                bullets[bulletCount].dy = dy;
                bullets[bulletCount].life = 30;
                bullets[bulletCount].enemy = 0;
                bulletCount++;
                player.attackCooldown = 15;
            } else {
                // Удар кулаком (ближний бой)
                for (int e = 0; e < 3; e++) {
                    if (enemies[e].hp > 0) {
                        float dist = sqrtf(pow(player.x - enemies[e].x, 2) + pow(player.y - enemies[e].y, 2));
                        if (dist < 40) {
                            enemies[e].hp = 0; // Убит
                            player.hasGun = 1; // Подобрал оружие
                        }
                    }
                }
                player.attackCooldown = 20;
            }
        }
        if (player.attackCooldown > 0) player.attackCooldown--;

        // 3. Логика пуль
        for (int i = 0; i < bulletCount; i++) {
            bullets[i].x += bullets[i].dx;
            bullets[i].y += bullets[i].dy;
            bullets[i].life--;
            
            if (bullets[i].life <= 0 || bullets[i].x < 0 || bullets[i].x > SCREEN_W || bullets[i].y < 0 || bullets[i].y > SCREEN_H) {
                for (int j = i; j < bulletCount - 1; j++) bullets[j] = bullets[j+1];
                bulletCount--; i--;
            } else {
                if (!bullets[i].enemy) {
                    for(int e = 0; e < 3; e++) {
                        if (enemies[e].hp > 0 && fabs(bullets[i].x - enemies[e].x) < 15 && fabs(bullets[i].y - enemies[e].y) < 15) {
                            enemies[e].hp = 0;
                            for (int j = i; j < bulletCount - 1; j++) bullets[j] = bullets[j+1];
                            bulletCount--; i--; break;
                        }
                    }
                } else {
                    if (fabs(bullets[i].x - player.x) < 15 && fabs(bullets[i].y - player.y) < 15) {
                        player.hp -= 100; // Смерть
                        for (int j = i; j < bulletCount - 1; j++) bullets[j] = bullets[j+1];
                        bulletCount--; i--;
                    }
                }
            }
        }

        // 4. ИИ Врагов (простой)
        for (int e = 0; e < 3; e++) {
            if (enemies[e].hp > 0) {
                float dist = sqrtf(pow(player.x - enemies[e].x, 2) + pow(player.y - enemies[e].y, 2));
                // Если игрок близко (видит), враг стреляет
                if (dist < 200) {
                    enemies[e].attackCooldown++;
                    if (enemies[e].attackCooldown > 60 && bulletCount < 30) {
                        float angle = atan2f(player.y - enemies[e].y, player.x - enemies[e].x);
                        bullets[bulletCount].x = enemies[e].x;
                        bullets[bulletCount].y = enemies[e].y;
                        bullets[bulletCount].dx = cosf(angle) * 6.0f;
                        bullets[bulletCount].dy = sinf(angle) * 6.0f;
                        bullets[bulletCount].life = 60;
                        bullets[bulletCount].enemy = 1;
                        bulletCount++;
                        enemies[e].attackCooldown = 0;
                    }
                }
            }
        }

        // 5. Отрисовка
        pspDebugScreenSetXY(0, 0);
        pspDebugScreenSetTextColor(0xFFFFFF);
        printf("HP: %d | Gun: %s", player.hp, player.hasGun ? "YES" : "NO");

        // Стены (Рамка)
        pspDebugScreenSetTextColor(0xFF0000);
        for (int i = 0; i < SCREEN_W; i += 8) {
            pspDebugScreenSetXY(i/8, 1); printf("#");
            pspDebugScreenSetXY(i/8, 33); printf("#");
        }
        for (int i = 0; i < SCREEN_H; i += 8) {
            pspDebugScreenSetXY(0, i/8); printf("#");
            pspDebugScreenSetXY(59, i/8); printf("#");
        }

        // Игрок (Круг)
        drawCircle(player.x, player.y, 16, 0xFFFFFF, 1);

        // Враги (Круги)
        for (int e = 0; e < 3; e++) {
            if (enemies[e].hp > 0) {
                drawCircle(enemies[e].x, enemies[e].y, 16, 0xFF0000, 0);
            }
        }

        // Пули (Точки)
        pspDebugScreenSetTextColor(0xFFFF00);
        for (int i = 0; i < bulletCount; i++) {
            pspDebugScreenSetXY((int)(bullets[i].x / 8), (int)(bullets[i].y / 8));
            printf("*");
        }

        // Смерть
        if (player.hp <= 0) {
            pspDebugScreenClear();
            pspDebugScreenSetXY(20, 15);
            pspDebugScreenSetTextColor(0xFF0000);
            printf("YOU DIED! Press START");
            sceDisplayWaitVblankStart();
            while (!(pad.Buttons & PSP_CTRL_START)) { sceCtrlReadBufferPositive(&pad, 1); }
            
            // Рестарт
            player.hp = 100; player.x = 100; player.y = 136; player.hasGun = 0;
            for(int e = 0; e < 3; e++) { enemies[e].hp = 1; }
            bulletCount = 0;
        }

        sceDisplayWaitVblankStart();
    }
    return 0;
}
