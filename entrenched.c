/* ENTRENCHED - terminal mining game
 * Compile: gcc entrenched.c -o entrenched.exe */
#include <stdio.h>
#include <stdlib.h>   /* rand, system */
#include <time.h>     /* random seed */
#include <conio.h>    /* getch */

#define W 40
#define H 1000        /* deepest possible row */
#define VIEW 21

char map[H][W];
char seen[H][W];
int x, y, dur, ladders, bombs, sight, coins, deepest;
int bank = 0, best = 0;
int level[5] = {0, 0, 0, 0, 0};  /* durability, ladders, dynamite, sight, blast */

int cost(char c)  { return c=='#' ? 1 : c=='S' || c=='C' ? 2 : c=='R' ? 3 : c=='G' ? 5 : 0; }
int value(char c) { return c=='C' ? 1 : c=='R' ? 5 : c=='G' ? 20 : 0; }
int empty(char c) { return c==' ' || c=='.'; }

void fill(int left, int top, int width, int height, char c) {
    int i, j;
    for (j = top; j < top + height; j++)
        for (i = left; i < left + width; i++)
            map[j][i] = c;
}

void makeWorld(void) {
    int i, j, d, r, bed, gold, red, coal;

    for (j = 0; j < H; j++) {
        d = j < 180 ? j : 180;               /* difficulty stops rising at 180 */
        bed  = j >= 5  ? 10 + d * 110 / 180 : 0;
        gold = j >= 30 ? bed + 8 + d * 57 / 180 : bed;
        red  = j >= 12 ? gold + 20 + d * 95 / 180 : gold;
        coal = red + 75 + d * 70 / 180;
        for (i = 0; i < W; i++) {
            r = rand() % 1000;
            if (j == 0)          map[j][i] = '=';
            else if (r < bed)    map[j][i] = 'X';
            else if (r < gold)   map[j][i] = 'G';
            else if (r < red)    map[j][i] = 'R';
            else if (r < coal)   map[j][i] = 'C';
            else if (j > 1 && r < coal + 120 + d) map[j][i] = ' ';
            else                 map[j][i] = '#';
            seen[j][i] = 0;
        }
    }

    /* stone patches */
    for (i = 0; i < H / 6; i++)
        fill(rand() % (W - 6), 2 + rand() % (H - 6), 3 + rand() % 4, 1 + rand() % 3, 'S');

    /* deep drop shafts with a solid floor */
    for (i = 0; i < H / 16; i++) {
        int left = 1 + rand() % (W - 5), top = 5 + rand() % (H - 30);
        int wide = 2 + rand() % 2, tall = 10 + rand() % 13;
        fill(left, top, wide, tall, ' ');
        fill(left, top + tall, wide, 1, '#');
    }

    /* bedrock craters: a bedrock box filled with dirt, open at the top */
    for (i = 0; i < H / 12; i++) {
        int wide = 2 + rand() % 3, tall = 2 + rand() % 2;
        int left = rand() % (W - wide - 2), top = 5 + rand() % (H - 30);
        fill(left, top, wide + 2, tall + 1, 'X');
        fill(left + 1, top, wide, tall, '#');
    }
}

void look(void) {
    int i, j;
    for (j = y - sight; j <= y + sight; j++)
        for (i = x - sight; i <= x + sight; i++)
            if (i >= 0 && i < W && j >= 0 && j < H) seen[j][i] = 1;
    if (y > deepest) deepest = y;
    if (y > best) best = y;
}

void fall(void) {
    look();
    while (map[y][x] != 'H' && y < H - 1 && empty(map[y + 1][x])) {
        y++;
        if (map[y][x] == ' ') map[y][x] = '.';
        look();
    }
}

void draw(const char *msg) {
    int i, j, top = y - VIEW / 2;
    if (top < 0) top = 0;
    if (top > H - VIEW) top = H - VIEW;

    printf("\033[H");   /* cursor to top left */
    printf("Depth %-4d Best %-4d Run coins %-6d Bank %-6d\n", y, best, coins, bank);
    printf("Durability %-4d Ladders %-4d Dynamite %-4d\n", dur, ladders, bombs);
    for (j = top; j < top + VIEW; j++) {
        putchar('|');
        for (i = 0; i < W; i++) {
            if (i == x && j == y)         putchar('@');
            else if (j == 0 || seen[j][i]) putchar(map[j][i]);
            else                          putchar('?');
        }
        printf("|\n");
    }
    printf("WASD move/dig  E ladder  F blast  X abandon\n");
    printf("# dirt  S stone  X bedrock  C coal  R redstone  G gold  H ladder\n");
    printf("%-60s\n", msg);
}

void move(int dx, int dy) {
    int nx = x + dx, ny = y + dy;
    char t;

    if (nx < 0 || nx >= W || ny < 0 || ny >= H) return;
    if (dy < 0 && map[y][x] != 'H') return;   /* climbing needs a ladder */
    t = map[ny][nx];
    if (t == 'X') return;

    if (cost(t) > 0) {
        dur -= cost(t);
        if (dur < 0) dur = 0;
        coins += value(t);
    }
    if (cost(t) > 0 || t == ' ') map[ny][nx] = '.';
    x = nx;
    y = ny;
    fall();
}

void blast(void) {
    int i, j, got = 0;
    int from = level[4] == 0 ? -1 : level[4] == 1 ? -2 : -4;
    int to   = level[4] == 0 ?  1 : level[4] == 1 ?  2 :  5;

    if (y == 0 || bombs == 0) return;
    bombs--;

    for (j = y + from; j <= y + to; j++) {
        for (i = x + from; i <= x + to; i++) {
            if (i < 0 || i >= W || j < 1 || j >= H) continue;
            seen[j][i] = 1;
            if (cost(map[j][i]) > 0 || (map[j][i] == 'H' && level[4] == 2)) {
                got += value(map[j][i]);
                map[j][i] = ' ';
            }
        }
    }
    if (level[4] == 2) {             /* big blast: less ore and recoil (for dynamite) */
        got = (got * 70 + 50) / 100;
        dur = dur > 5 ? dur - 5 : 0;
    }
    coins += got;
    fall();
}

void playRun(void) {
    int key, earned;
    const char *msg = "Press S to dig.";

    makeWorld();
    x = W / 2;
    y = coins = deepest = 0;
    dur     = 45 + 15 * level[0];
    ladders = 12 + 4 * level[1];
    bombs   = 2 + level[2];
    sight   = 1 + level[3];
    look();
    system("cls");

    while (1) {
        draw(msg);
        msg = "";
        key = getch();

        if (key == 'w') move(0, -1);
        else if (key == 's') move(0, 1);
        else if (key == 'a') move(-1, 0);
        else if (key == 'd') move(1, 0);
        else if (key == 'f') blast();
        else if (key == 'e') {
            if (y > 0 && ladders > 0 && map[y][x] != 'H') {
                map[y][x] = 'H';
                ladders--;
            } else msg = "Can't place a ladder here.";
        }

        if (dur == 0) {
            earned = coins;                      /* keep everything */
            break;
        }
        if ((key == 'x' || y == 0) && deepest > 0) {
            earned = coins - coins / 2;          /* lose half */
            break;
        }
    }

    bank += earned;
    draw("Run over! Press any key.");
    printf("Banked %d coins.\n", earned);
    getch();
}

int shop(void) {
    const char *name[5] = {"Durability +15", "Ladders +4", "Dynamite +1", "Sight +1", "Blast size"};
    int base[5] = {10, 10, 15, 25, 45};
    int step[5] = {12, 12, 18, 40, 90};
    int max[5]  = {999, 999, 999, 7, 2};
    int i, key, price;

    while (1) {
        system("cls");
        printf("SHOP   Bank: %d   Best depth: %d\n\n", bank, best);
        for (i = 0; i < 5; i++) {
            if (level[i] < max[i])
                printf("%d. %-16s level %d, costs %d\n", i + 1, name[i], level[i], base[i] + level[i] * step[i]);
            else
                printf("%d. %-16s MAX\n", i + 1, name[i]);
        }
        printf("\nD = next run, Q = quit\n");

        key = getch();
        if (key == 'd') return 1;
        if (key == 'q') return 0;
        i = key - '1';
        if (i >= 0 && i < 5 && level[i] < max[i]) {
            price = base[i] + level[i] * step[i];
            if (bank >= price) {
                bank -= price;
                level[i]++;
            }
        }
    }
}

int main(void) {
    srand(time(NULL));
    do {
        playRun();
    } while (shop());
    return 0;
}