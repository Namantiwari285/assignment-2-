/*
  snake_full.c
  Complete Snake game for Windows console with:
  - Menu (Start / High Score / How to Play / Exit)
  - Difficulty levels (Easy / Medium / Hard)
  - Pause (P), Quit (Q)
  - Colors
  - Smooth rendering (no full-screen clear)
  - Full-screen maximize + buffer adjustment
  - Sound effects (Beep)
  - High score persistence (highscore.txt)
  - Safe snake growth (caps at MAX_SNAKE_LENGTH)

  Compile with: cl /O2 snake_full.c    (MSVC)
               or
               gcc -o snake_full.exe snake_full.c -lwinmm  (MinGW - winmm optional)
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <conio.h>
#include <windows.h>
#include <time.h>

#define WIDTH 40
#define HEIGHT 20
#define MAX_SNAKE_LENGTH 200

// Difficulty base sleep (ms). We'll subtract an offset based on length to speed up.
#define DIFF_EASY 120
#define DIFF_MEDIUM 80
#define DIFF_HARD 40
#define MIN_SLEEP 20

// Colors (console attributes)
#define COLOR_BORDER 7    // light grey
#define COLOR_BG 0        // black
#define COLOR_SNAKE_HEAD 10  // light green
#define COLOR_SNAKE_BODY 2   // green
#define COLOR_FOOD 12        // light red
#define COLOR_TEXT 15        // white

// Directions
enum { UP = 0, DOWN, LEFT, RIGHT };

typedef struct { int x, y; } Point;

typedef struct {
    Point body[MAX_SNAKE_LENGTH];
    int length;
    int direction;
    int grow; // how many segments to grow (used if eat multiple)
} Snake;

typedef struct { Point position; } Food;

// Global
Snake snake;
Food food;
int score = 0;
int highScore = 0;
char highScoreName[50] = "None";
char playerName[50] = "Player";
int baseSpeed = DIFF_MEDIUM; // changed by difficulty

// Forward declarations
void initConsole();
void setCursorVisible(int visible);
void gotoxy(int x, int y);
void drawBorders();
void drawCell(int x, int y, char c, WORD attr);
void setupGame();
void generateFood();
void drawInitial();
void inputHandler(int *running);
void logic();
void gameOver();
void saveHighScore();
void loadHighScore();
void clearArea();
void showMenu();
int menu();
void howToPlay();
void showHighScoreScreen();
void beepEat();
void beepGameOver();
void maximizeConsole();

int main(void) {
    srand((unsigned int)time(NULL));

    initConsole();
    loadHighScore();
    maximizeConsole();
    setCursorVisible(0);

    while (1) {
        int choice = menu();
        if (choice == 1) { // Start game
            setupGame();
            drawInitial();

            int running = 1;
            while (running) {
                inputHandler(&running);
                logic();
                // speed control
                int speed = baseSpeed - (snake.length / 2);
                if (speed < MIN_SLEEP) speed = MIN_SLEEP;
                Sleep(speed);
            }
            // after game loop returns (player pressed Q or died), continue to menu
        } else if (choice == 2) { // High score
            showHighScoreScreen();
        } else if (choice == 3) { // How to play
            howToPlay();
        } else { // Exit
            system("cls");
            setCursorVisible(1);
            return 0;
        }
    }
    return 0;
}

/* ---------- Console utilities ---------- */

void initConsole() {
    // Ensure ANSI is enabled (not strictly necessary here but useful)
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    GetConsoleMode(hOut, &mode);
    SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
}

void maximizeConsole() {
    HWND console = GetConsoleWindow();
    if (console) {
        ShowWindow(console, SW_MAXIMIZE);
        // adjust buffer to avoid scrollbars
        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        SMALL_RECT r;
        r.Left = 0;
        r.Top = 0;
        r.Right = WIDTH + 1;   // width plus borders
        r.Bottom = HEIGHT + 6; // some lines for text below
        COORD buf = { (SHORT)(r.Right + 1), (SHORT)(r.Bottom + 1) };
        SetConsoleScreenBufferSize(hOut, buf);
        SetConsoleWindowInfo(hOut, TRUE, &r);
    }
}

void setCursorVisible(int visible) {
    CONSOLE_CURSOR_INFO cursorInfo;
    cursorInfo.dwSize = 1;
    cursorInfo.bVisible = visible ? TRUE : FALSE;
    SetConsoleCursorInfo(GetStdHandle(STD_OUTPUT_HANDLE), &cursorInfo);
}

void gotoxy(int x, int y) {
    COORD coord = { (SHORT)x, (SHORT)y };
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), coord);
}

void drawCell(int x, int y, char c, WORD attr) {
    // x,y are in game coords [0..WIDTH-1],[0..HEIGHT-1]
    // console coords: offset by +1 to account for left border
    COORD pos = { (SHORT)(x + 1), (SHORT)(y + 1) };
    DWORD written;
    CHAR_INFO chi;
    chi.Char.AsciiChar = c;
    chi.Attributes = attr;
    SMALL_RECT sr = { pos.X, pos.Y, pos.X, pos.Y };
    COORD bufSize = { 1, 1 };
    COORD bufCoord = { 0, 0 };
    WriteConsoleOutput(GetStdHandle(STD_OUTPUT_HANDLE), &chi, bufSize, bufCoord, &sr);
}

/* ---------- High score persistence ---------- */

void saveHighScore() {
    FILE *f = fopen("highscore.txt", "w");
    if (!f) return;
    fprintf(f, "%s\n%d\n", highScoreName, highScore);
    fclose(f);
}

void loadHighScore() {
    FILE *f = fopen("highscore.txt", "r");
    if (!f) {
        highScore = 0;
        strcpy(highScoreName, "None");
        return;
    }
    char namebuf[100];
    int sc = 0;
    if (fgets(namebuf, sizeof(namebuf), f) != NULL) {
        // remove newline
        namebuf[strcspn(namebuf, "\r\n")] = 0;
        strncpy(highScoreName, namebuf, sizeof(highScoreName)-1);
        highScoreName[sizeof(highScoreName)-1] = 0;
    }
    if (fscanf(f, "%d", &sc) == 1) highScore = sc;
    fclose(f);
}

/* ---------- Menu / screens ---------- */

int menu() {
    while (1) {
        system("cls");
        setCursorVisible(1);
        // center-ish menu
        printf("========== SNAKE GAME ==========\n\n");
        printf("1. Start Game\n");
        printf("2. High Score\n");
        printf("3. How to Play\n");
        printf("4. Exit\n\n");
        printf("Choose (1-4): ");
        int c = 0;
        c = getch();
        putchar(c);
        printf("\n");
        if (c == '1') {
            // ask name
            printf("\nEnter your name (max 20 chars): ");
            fflush(stdout);
            // read using scanf to avoid extra newline issues
            scanf("%19s", playerName);
            // difficulty selection
            int d = 0;
            while (1) {
                printf("\nSelect difficulty:\n");
                printf("1. Easy\n2. Medium\n3. Hard\n");
                printf("Choice (1-3): ");
                d = getch();
                putchar(d);
                printf("\n");
                if (d == '1') { baseSpeed = DIFF_EASY; break; }
                if (d == '2') { baseSpeed = DIFF_MEDIUM; break; }
                if (d == '3') { baseSpeed = DIFF_HARD; break; }
            }
            setCursorVisible(0);
            return 1;
        } else if (c == '2') {
            return 2;
        } else if (c == '3') {
            return 3;
        } else if (c == '4') {
            return 4;
        }
        // else loop
    }
}

void showHighScoreScreen() {
    system("cls");
    setCursorVisible(1);
    printf("------ High Score ------\n\n");
    printf("Name : %s\n", highScoreName);
    printf("Score: %d\n\n", highScore);
    printf("Press any key to return to menu...");
    getch();
    setCursorVisible(0);
}

void howToPlay() {
    system("cls");
    setCursorVisible(1);
    printf("------ How to Play ------\n\n");
    printf("- Use arrow keys to move the snake.\n");
    printf("- Eat food (*) to grow and gain +10 points.\n");
    printf("- Press 'P' to pause/resume.\n");
    printf("- Press 'Q' in-game to quit to menu.\n");
    printf("- Avoid hitting walls or your own body.\n\n");
    printf("Press any key to return to menu...");
    getch();
    setCursorVisible(0);
}

/* ---------- Game setup & drawing ---------- */

void drawBorders() {
    // Draw top border
    WORD attr = COLOR_BORDER;
    for (int i = 0; i < WIDTH + 2; i++) {
        gotoxy(i, 0);
        SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), attr);
        putchar('#');
    }
    // draw middle rows with side borders
    for (int y = 1; y <= HEIGHT; y++) {
        gotoxy(0, y);
        SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), attr);
        putchar('#');
        gotoxy(WIDTH + 1, y);
        putchar('#');
    }
    // bottom border
    for (int i = 0; i < WIDTH + 2; i++) {
        gotoxy(i, HEIGHT + 1);
        putchar('#');
    }
    // reset text color
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), COLOR_TEXT);
    // Scores and help text area (below)
    gotoxy(0, HEIGHT + 3);
    printf("Player: %s    Current Score: %d    Highest: %s - %d\n", playerName, score, highScoreName, highScore);
    gotoxy(0, HEIGHT + 4);
    printf("Controls: Arrow keys  |  P = Pause  |  Q = Quit to menu\n");
}

void drawInitial() {
    system("cls"); // safe once before setting up border & area
    drawBorders();

    // Draw empty inside area
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            drawCell(x, y, ' ', COLOR_BG);
        }
    }

    // Draw snake body
    for (int i = 0; i < snake.length; i++) {
        if (i == 0)
            drawCell(snake.body[0].x, snake.body[0].y, 'O', COLOR_SNAKE_HEAD);
        else
            drawCell(snake.body[i].x, snake.body[i].y, 'o', COLOR_SNAKE_BODY);
    }

    // Draw food
    drawCell(food.position.x, food.position.y, '*', COLOR_FOOD);

    // Draw score info
    gotoxy(0, HEIGHT + 3);
    printf("Player: %s    Current Score: %d    Highest: %s - %d      ", playerName, score, highScoreName, highScore);
}

/* ---------- Game setup & generation ---------- */

void setupGame() {
    // initialize snake in center
    snake.length = 3;
    snake.body[0].x = WIDTH / 2;
    snake.body[0].y = HEIGHT / 2;
    snake.body[1].x = snake.body[0].x - 1;
    snake.body[1].y = snake.body[0].y;
    snake.body[2].x = snake.body[0].x - 2;
    snake.body[2].y = snake.body[0].y;
    snake.direction = RIGHT;
    snake.grow = 0;

    score = 0;

    // generate food safely
    generateFood();
}

void generateFood() {
    int valid = 0;
    while (!valid) {
        valid = 1;
        food.position.x = rand() % WIDTH;
        food.position.y = rand() % HEIGHT;
        for (int i = 0; i < snake.length; i++) {
            if (food.position.x == snake.body[i].x && food.position.y == snake.body[i].y) {
                valid = 0;
                break;
            }
        }
    }
}

/* ---------- Input & logic ---------- */

void inputHandler(int *running) {
    // non-blocking input handling
    if (_kbhit()) {
        int ch = _getch();
        if (ch == 0 || ch == 224) { // arrow keys prefix
            int arrow = _getch();
            switch (arrow) {
                case 72: // up
                    if (snake.direction != DOWN) snake.direction = UP;
                    break;
                case 80: // down
                    if (snake.direction != UP) snake.direction = DOWN;
                    break;
                case 75: // left
                    if (snake.direction != RIGHT) snake.direction = LEFT;
                    break;
                case 77: // right
                    if (snake.direction != LEFT) snake.direction = RIGHT;
                    break;
            }
        } else {
            // char keys
            if (ch == 'p' || ch == 'P') {
                // pause loop
                gotoxy(0, HEIGHT + 5);
                SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), COLOR_TEXT);
                printf("Paused. Press 'P' again to resume...");
                while (1) {
                    if (_kbhit()) {
                        int cc = _getch();
                        if (cc == 'p' || cc == 'P') {
                            // clear paused message
                            gotoxy(0, HEIGHT + 5);
                            printf("                                      ");
                            break;
                        } else if (cc == 'q' || cc == 'Q') {
                            // quit to menu
                            *running = 0;
                            return;
                        }
                    }
                    Sleep(50);
                }
            } else if (ch == 'q' || ch == 'Q') {
                // quit to menu
                *running = 0;
            }
        }
    }
}

void logic() {
    // store tail to erase later (unless we grow)
    Point prevTail = snake.body[snake.length - 1];

    // move body (from tail forward)
    if (snake.length > 1) {
        for (int i = snake.length - 1; i > 0; i--) {
            snake.body[i] = snake.body[i - 1];
        }
    }

    // move head
    switch (snake.direction) {
        case UP: snake.body[0].y--; break;
        case DOWN: snake.body[0].y++; break;
        case LEFT: snake.body[0].x--; break;
        case RIGHT: snake.body[0].x++; break;
    }

    // wall collision ? game over
    if (snake.body[0].x < 0 || snake.body[0].x >= WIDTH ||
        snake.body[0].y < 0 || snake.body[0].y >= HEIGHT) {
        beepGameOver();
        gameOver();
        return;
    }

    // self collision
    for (int i = 1; i < snake.length; i++) {
        if (snake.body[0].x == snake.body[i].x && snake.body[0].y == snake.body[i].y) {
            beepGameOver();
            gameOver();
            return;
        }
    }

    // food collision
    if (snake.body[0].x == food.position.x && snake.body[0].y == food.position.y) {
        // increase score & grow
        score += 10;
        snake.grow += 1; // grow by 1 segment
        beepEat();

        // update high score if needed
        if (score > highScore) {
            highScore = score;
            strncpy(highScoreName, playerName, sizeof(highScoreName)-1);
            highScoreName[sizeof(highScoreName)-1] = '\0';
            saveHighScore();
        }

        // generate new food
        generateFood();

        // if we can add length, do so
        if (snake.length < MAX_SNAKE_LENGTH) {
            // append a new segment at the previous tail position
            if (snake.length + 1 <= MAX_SNAKE_LENGTH) {
                snake.body[snake.length] = prevTail;
                snake.length++;
            }
        }
        // redraw score area
        gotoxy(0, HEIGHT + 3);
        printf("Player: %s    Current Score: %d    Highest: %s - %d      ", playerName, score, highScoreName, highScore);
        // draw new food
        drawCell(food.position.x, food.position.y, '*', COLOR_FOOD);
    } else {
        // not eating: move normally: erase old tail cell visually
        // erase previous tail only if snake didn't grow
        // Determine console characters to draw:
        // 1) Erase tail (prevTail)
        drawCell(prevTail.x, prevTail.y, ' ', COLOR_BG);
    }

    // redraw head & body updates:
    // previous head became body char 'o'
    if (snake.length > 1) {
        drawCell(snake.body[1].x, snake.body[1].y, 'o', COLOR_SNAKE_BODY);
    }
    // draw new head
    drawCell(snake.body[0].x, snake.body[0].y, 'O', COLOR_SNAKE_HEAD);

    // ensure food remains visible (in case overwritten)
    drawCell(food.position.x, food.position.y, '*', COLOR_FOOD);
}

/* ---------- End game ---------- */

void gameOver() {
    // show game over, scores, press key to return to menu
    gotoxy(0, HEIGHT + 5);
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), COLOR_TEXT);
    printf("Game Over! Final Score: %d    (Press any key to return to menu)   ", score);

    // update high score if needed already handled; ensure saved
    if (score > highScore) {
        highScore = score;
        strncpy(highScoreName, playerName, sizeof(highScoreName)-1);
        highScoreName[sizeof(highScoreName)-1] = '\0';
        saveHighScore();
    }

    _getch(); // wait
    // clear area; return to menu (main loop will continue)
}

/* ---------- Sounds ---------- */

void beepEat() {
    // short beep for eating
    Beep(1000, 60);
}

void beepGameOver() {
    // two-tone for game over
    Beep(400, 200);
    Beep(250, 200);
}