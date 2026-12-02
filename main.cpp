// Snake estilo Nokia para Xbox 360 (libxenon)
// Menu de titulo + jogo + controle do Xbox 360.
// Renderizacao em modo texto (console da libxenon) para ser simples e estavel.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <xenos/xe.h>
#include <console/console.h>
#include <input/input.h>
#include <usb/usbmain.h>
#include <time/time.h>
#include <xenon_smc/xenon_smc.h>

// ---------- Configuracao ----------
#define W 36            // largura do campo
#define H 18            // altura do campo
#define MAX_LEN (W * H)
#define TICK_MS 10      // passo de polling de entrada

enum Dir { UP, DOWN, LEFT, RIGHT };
enum State { MENU, PLAYING, PAUSED, GAMEOVER, QUIT };

struct Pt { int x, y; };

static Pt snake[MAX_LEN];
static int len;
static Dir dir, nextDir;
static Pt food;
static int score = 0, highScore = 0;
static int speedMs = 140;
static unsigned int seedCounter = 1;

// ---------- Entrada ----------
struct Pad {
    bool up, down, left, right, a, start, back;
};

static Pad prev;      // estado anterior (para detectar "apertou agora")

static Pad readPad() {
    struct controller_data_s c;
    usb_do_poll();
    Pad p;
    memset(&p, 0, sizeof(p));
    if (get_controller_data(&c, 0)) {
        p.up    = c.up    || c.s1_y >  16000;
        p.down  = c.down  || c.s1_y < -16000;
        p.left  = c.left  || c.s1_x < -16000;
        p.right = c.right || c.s1_x >  16000;
        p.a     = c.a;
        p.start = c.start;
        p.back  = c.back;
    }
    return p;
}

// ---------- Logica do jogo ----------
static void placeFood() {
    for (;;) {
        food.x = rand() % W;
        food.y = rand() % H;
        bool onSnake = false;
        for (int i = 0; i < len; i++)
            if (snake[i].x == food.x && snake[i].y == food.y) { onSnake = true; break; }
        if (!onSnake) return;
    }
}

static void resetGame() {
    srand(seedCounter);
    len = 3;
    snake[0].x = W / 2;     snake[0].y = H / 2;
    snake[1].x = W / 2 - 1; snake[1].y = H / 2;
    snake[2].x = W / 2 - 2; snake[2].y = H / 2;
    dir = nextDir = RIGHT;
    score = 0;
    speedMs = 140;
    placeFood();
}

// Retorna false se morreu
static bool stepGame() {
    dir = nextDir;
    Pt head = snake[0];
    if (dir == UP)    head.y--;
    if (dir == DOWN)  head.y++;
    if (dir == LEFT)  head.x--;
    if (dir == RIGHT) head.x++;

    // bateu na parede
    if (head.x < 0 || head.x >= W || head.y < 0 || head.y >= H) return false;

    bool eat = (head.x == food.x && head.y == food.y);

    // bateu em si mesma (a cauda sai do lugar se nao comer)
    int check = eat ? len : len - 1;
    for (int i = 0; i < check; i++)
        if (snake[i].x == head.x && snake[i].y == head.y) return false;

    if (eat && len < MAX_LEN) len++;
    for (int i = len - 1; i > 0; i--) snake[i] = snake[i - 1];
    snake[0] = head;

    if (eat) {
        score += 10;
        if (score > highScore) highScore = score;
        if (speedMs > 60) speedMs -= 4;
        placeFood();
    }
    return true;
}

// ---------- Desenho ----------
static void drawCenteredLine(const char *s) {
    int pad = (W + 2 - (int)strlen(s)) / 2;
    if (pad < 0) pad = 0;
    printf("      %*s%s\n", pad, "", s);
}

static void drawGame(bool paused) {
    static char line[W + 8];
    console_clrscr();
    printf("\n");
    char hud[64];
    snprintf(hud, sizeof(hud), "PONTOS: %d    RECORDE: %d", score, highScore);
    drawCenteredLine(hud);

    // borda de cima
    printf("      ");
    for (int x = 0; x < W + 2; x++) putchar('#');
    printf("\n");

    for (int y = 0; y < H; y++) {
        int n = 0;
        line[n++] = '#';
        for (int x = 0; x < W; x++) {
            char ch = ' ';
            if (food.x == x && food.y == y) ch = '*';
            for (int i = len - 1; i >= 0; i--) {
                if (snake[i].x == x && snake[i].y == y) { ch = (i == 0) ? 'O' : 'o'; break; }
            }
            line[n++] = ch;
        }
        line[n++] = '#';
        line[n] = 0;
        printf("      %s\n", line);
    }

    printf("      ");
    for (int x = 0; x < W + 2; x++) putchar('#');
    printf("\n");

    if (paused) drawCenteredLine("** PAUSADO - aperte START **");
    else        drawCenteredLine("D-PAD/ANALOGICO: mover   START: pausar");
}

static void drawMenu(int blink) {
    console_clrscr();
    printf("\n\n\n\n");
    drawCenteredLine("##### #   # ##### #  # #####");
    drawCenteredLine("#     ##  # #   # # #  #    ");
    drawCenteredLine("##### # # # ##### ##   ###  ");
    drawCenteredLine("    # #  ## #   # # #  #    ");
    drawCenteredLine("##### #   # #   # #  # #####");
    printf("\n");
    drawCenteredLine("XBOX 360 EDITION");
    printf("\n\n");
    drawCenteredLine(blink ? ">> APERTE A OU START PARA JOGAR <<"
                           : "   APERTE A OU START PARA JOGAR   ");
    printf("\n");
    drawCenteredLine("BACK: sair");
    printf("\n\n");
    char hs[48];
    snprintf(hs, sizeof(hs), "RECORDE: %d", highScore);
    drawCenteredLine(hs);
}

static void drawGameOver(int blink) {
    drawGame(false);
    printf("\n");
    drawCenteredLine("===== GAME OVER =====");
    char s[48];
    snprintf(s, sizeof(s), "Pontos: %d", score);
    drawCenteredLine(s);
    drawCenteredLine(blink ? "A: jogar de novo   BACK: menu"
                           : "                               ");
}

// ---------- Main ----------
int main() {
    xenon_make_it_faster(XENON_SPEED_FULL);
    xenos_init(VIDEO_MODE_AUTO);
    console_init();
    usb_init();
    usb_do_poll();

    State state = MENU;
    int blinkTimer = 0, blink = 1;
    int accum = 0;
    bool needRedraw = true;
    prev = readPad();

    while (state != QUIT) {
        seedCounter++;
        Pad p = readPad();
        bool pressA     = p.a     && !prev.a;
        bool pressStart = p.start && !prev.start;
        bool pressBack  = p.back  && !prev.back;

        switch (state) {
        case MENU:
            if (++blinkTimer >= 50) { blinkTimer = 0; blink = !blink; needRedraw = true; }
            if (needRedraw) { drawMenu(blink); needRedraw = false; }
            if (pressA || pressStart) { resetGame(); state = PLAYING; accum = 0; needRedraw = true; }
            if (pressBack) state = QUIT;
            break;

        case PLAYING:
            // guarda a direcao desejada (sem inverter 180 graus)
            if (p.up    && dir != DOWN)  nextDir = UP;
            if (p.down  && dir != UP)    nextDir = DOWN;
            if (p.left  && dir != RIGHT) nextDir = LEFT;
            if (p.right && dir != LEFT)  nextDir = RIGHT;

            if (pressStart) { state = PAUSED; drawGame(true); break; }

            accum += TICK_MS;
            if (accum >= speedMs) {
                accum = 0;
                if (!stepGame()) {
                    state = GAMEOVER; blink = 1; blinkTimer = 0;
                    drawGameOver(blink);
                } else {
                    drawGame(false);
                }
            }
            break;

        case PAUSED:
            if (pressStart) { state = PLAYING; drawGame(false); }
            if (pressBack)  { state = MENU; needRedraw = true; }
            break;

        case GAMEOVER:
            if (++blinkTimer >= 50) { blinkTimer = 0; blink = !blink; drawGameOver(blink); }
            if (pressA)    { resetGame(); state = PLAYING; accum = 0; drawGame(false); }
            if (pressBack) { state = MENU; needRedraw = true; }
            break;

        default: break;
        }

        prev = p;
        mdelay(TICK_MS);
    }

    printf("\nAte mais!\n");
    mdelay(1000);
    return 0;
}
