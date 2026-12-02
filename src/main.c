/*
 * SUDOKU GAME  -  C language + raylib + WinAPI thread (timer)
 *
 * Compile (MinGW / w64devkit):
 *   gcc sudoku.c -o sudoku.exe -O2 -lraylib -lopengl32 -lgdi32 -lwinmm
 */

#include "raylib.h"

/* raylib va windows.h nomlari to'qnashmasligi uchun */
#define Rectangle   WinRectangle
#define CloseWindow WinCloseWindow
#define ShowCursor  WinShowCursor
#define DrawText    WinDrawText
#define LoadImage   WinLoadImage
#define DrawTextEx  WinDrawTextEx
#define PlaySound   WinPlaySound

#include <windows.h>

#undef Rectangle
#undef CloseWindow
#undef ShowCursor
#undef DrawText
#undef LoadImage
#undef DrawTextEx
#undef PlaySound

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <time.h>

#define SIZE 9
#define CELL 62

/* ================= RANGLAR (THEME) ================= */

#define COL_BG        (Color){ 15,  20,  36, 255 }
#define COL_CARD      (Color){ 26,  34,  56, 255 }
#define COL_CELL      (Color){ 34,  44,  70, 255 }
#define COL_CELL_ALT  (Color){ 30,  39,  63, 255 }
#define COL_LINE      (Color){ 60,  74, 108, 255 }
#define COL_ACCENT    (Color){ 96, 140, 255, 255 }
#define COL_ACCENT2   (Color){ 70, 200, 170, 255 }
#define COL_TEXT      (Color){ 235, 240, 255, 255 }
#define COL_MUTED     (Color){ 140, 154, 190, 255 }
#define COL_USER      (Color){ 120, 190, 255, 255 }
#define COL_BAD       (Color){ 255, 95, 110, 255 }
#define COL_GOOD      (Color){ 80, 220, 150, 255 }

/* ================= GLOBAL O'ZGARUVCHILAR ================= */

int board[SIZE][SIZE];
int solution[SIZE][SIZE];
int original[SIZE][SIZE];

int selectedRow = -1;
int selectedCol = -1;

int difficulty = 1;
int mistakes   = 0;
int hintsUsed  = 0;
int secondsElapsed = 0;

bool gameWon    = false;
bool gameSolved = false;

char  statusMessage[120] = "Welcome to Sudoku!";
Color statusColor = COL_GOOD;

/* noto'g'ri raqam kiritilganda katak yonib o'chishi uchun */
int    errRow = -1, errCol = -1;
double errTime = -10.0;

const int startX = 40;
const int startY = 130;

CRITICAL_SECTION timerMutex;
HANDLE timerHandle;
volatile LONG stopTimer   = 0;
volatile LONG timerPaused = 0;

/* ================= TIMER THREAD ================= */

DWORD WINAPI timerThread(LPVOID parameter)
{
    (void)parameter;

    while (InterlockedCompareExchange(&stopTimer, 0, 0) == 0)
    {
        Sleep(1000);

        if (InterlockedCompareExchange(&stopTimer, 0, 0) == 0 &&
            InterlockedCompareExchange(&timerPaused, 0, 0) == 0)
        {
            EnterCriticalSection(&timerMutex);
            secondsElapsed++;
            LeaveCriticalSection(&timerMutex);
        }
    }
    return 0;
}

int getTime(void)
{
    int result;
    EnterCriticalSection(&timerMutex);
    result = secondsElapsed;
    LeaveCriticalSection(&timerMutex);
    return result;
}

void resetTimer(void)
{
    EnterCriticalSection(&timerMutex);
    secondsElapsed = 0;
    LeaveCriticalSection(&timerMutex);
}

/* ================= YORDAMCHI FUNKSIYALAR ================= */

void setStatus(Color color, const char *fmt, ...)
{
    /* oddiy variant: faqat matn */
    snprintf(statusMessage, sizeof(statusMessage), "%s", fmt);
    statusColor = color;
}

int countFilled(void)
{
    int n = 0;
    for (int r = 0; r < SIZE; r++)
        for (int c = 0; c < SIZE; c++)
            if (board[r][c] != 0) n++;
    return n;
}

int countDigit(int d)
{
    int n = 0;
    for (int r = 0; r < SIZE; r++)
        for (int c = 0; c < SIZE; c++)
            if (board[r][c] == d) n++;
    return n;
}

/* ================= SUDOKU GENERATOR ================= */

static bool canPlace(int g[SIZE][SIZE], int row, int col, int num)
{
    for (int i = 0; i < SIZE; i++)
    {
        if (g[row][i] == num) return false;
        if (g[i][col] == num) return false;
    }
    int br = (row / 3) * 3, bc = (col / 3) * 3;
    for (int r = br; r < br + 3; r++)
        for (int c = bc; c < bc + 3; c++)
            if (g[r][c] == num) return false;
    return true;
}

/* yechimlar sonini sanaydi (limit ga yetganda to'xtaydi) */
static int countSolutions(int g[SIZE][SIZE], int limit)
{
    int bestR = -1, bestC = -1, bestCount = 10;

    for (int r = 0; r < SIZE; r++)
    {
        for (int c = 0; c < SIZE; c++)
        {
            if (g[r][c] != 0) continue;

            int cnt = 0;
            for (int n = 1; n <= 9; n++)
                if (canPlace(g, r, c, n)) cnt++;

            if (cnt < bestCount)
            {
                bestCount = cnt;
                bestR = r;
                bestC = c;
            }
        }
    }

    if (bestR == -1) return 1;     /* bo'sh katak yo'q - yechim topildi */
    if (bestCount == 0) return 0;  /* boshi berk ko'cha */

    int total = 0;
    for (int n = 1; n <= 9; n++)
    {
        if (!canPlace(g, bestR, bestC, n)) continue;

        g[bestR][bestC] = n;
        total += countSolutions(g, limit - total);
        g[bestR][bestC] = 0;

        if (total >= limit) break;
    }
    return total;
}

static void shuffleArray(int *a, int n)
{
    for (int i = n - 1; i > 0; i--)
    {
        int j = rand() % (i + 1);
        int t = a[i]; a[i] = a[j]; a[j] = t;
    }
}

/* qator yoki ustunlar tartibini tasodifiy yaratish (band ichida va bandlar o'rtasida) */
static void makeOrder(int order[SIZE])
{
    int bands[3] = { 0, 1, 2 };
    shuffleArray(bands, 3);

    for (int b = 0; b < 3; b++)
    {
        int inner[3] = { 0, 1, 2 };
        shuffleArray(inner, 3);
        for (int k = 0; k < 3; k++)
            order[b * 3 + k] = bands[b] * 3 + inner[k];
    }
}

void generatePuzzle(void)
{
    int blanks = (difficulty == 1) ? 36 : (difficulty == 2) ? 46 : 54;

    int digits[9] = { 1, 2, 3, 4, 5, 6, 7, 8, 9 };
    int rowOrder[SIZE], colOrder[SIZE];

    shuffleArray(digits, 9);
    makeOrder(rowOrder);
    makeOrder(colOrder);

    for (int r = 0; r < SIZE; r++)
    {
        for (int c = 0; c < SIZE; c++)
        {
            int rr = rowOrder[r];
            int cc = colOrder[c];
            int p  = (rr * 3 + rr / 3 + cc) % 9;
            solution[r][c] = digits[p];
            board[r][c]    = solution[r][c];
        }
    }

    /* kataklarni birin-ketin o'chiramiz, lekin yechim yagona bo'lib qolishi shart */
    int positions[81];
    for (int i = 0; i < 81; i++) positions[i] = i;
    shuffleArray(positions, 81);

    int removed = 0;
    for (int i = 0; i < 81 && removed < blanks; i++)
    {
        int r = positions[i] / 9;
        int c = positions[i] % 9;

        int backup = board[r][c];
        board[r][c] = 0;

        int copy[SIZE][SIZE];
        for (int a = 0; a < SIZE; a++)
            for (int b = 0; b < SIZE; b++)
                copy[a][b] = board[a][b];

        if (countSolutions(copy, 2) != 1)
            board[r][c] = backup;   /* yechim yagona emas - qaytaramiz */
        else
            removed++;
    }

    for (int r = 0; r < SIZE; r++)
        for (int c = 0; c < SIZE; c++)
            original[r][c] = board[r][c];
}

/* ================= O'YIN HOLATI ================= */

void newGame(void)
{
    generatePuzzle();

    mistakes  = 0;
    hintsUsed = 0;
    gameWon    = false;
    gameSolved = false;
    selectedRow = -1;
    selectedCol = -1;
    errRow = errCol = -1;

    resetTimer();
    InterlockedExchange(&timerPaused, 0);

    setStatus(COL_GOOD, "New game started. Good luck!", 0);
}

void finishGame(void)
{
    gameWon = true;
    InterlockedExchange(&timerPaused, 1);
}

/* raqam qo'yish (klaviatura ham, ekrandagi tugmalar ham shu funksiyani chaqiradi) */
void placeNumber(int number)
{
    if (gameWon || selectedRow < 0 || selectedCol < 0) return;

    int r = selectedRow, c = selectedCol;

    if (original[r][c] != 0)
    {
        setStatus(COL_BAD, "This cell is locked!", 0);
        return;
    }

    if (board[r][c] == number)
        return;

    if (solution[r][c] == number)
    {
        board[r][c] = number;
        setStatus(COL_GOOD, "Correct move!", 0);

        if (countFilled() == 81)
        {
            finishGame();
            setStatus(COL_GOOD, "Congratulations! You solved the puzzle!", 0);
        }
    }
    else
    {
        mistakes++;
        errRow = r; errCol = c; errTime = GetTime();
        setStatus(COL_BAD, "Wrong number! Try again.", 0);
    }
}

void clearCell(void)
{
    if (gameWon || selectedRow < 0 || selectedCol < 0) return;

    if (original[selectedRow][selectedCol] == 0)
    {
        board[selectedRow][selectedCol] = 0;
        setStatus(COL_MUTED, "Cell cleared.", 0);
    }
}

void giveHint(void)
{
    if (gameWon) return;

    int r = selectedRow, c = selectedCol;

    if (r < 0 || c < 0 || board[r][c] != 0)
    {
        r = c = -1;
        for (int i = 0; i < SIZE && r == -1; i++)
            for (int j = 0; j < SIZE; j++)
                if (board[i][j] == 0) { r = i; c = j; break; }
    }
    if (r == -1) return;

    board[r][c] = solution[r][c];
    selectedRow = r; selectedCol = c;
    hintsUsed++;
    setStatus(COL_ACCENT, "Hint revealed.", 0);

    if (countFilled() == 81)
    {
        finishGame();
        setStatus(COL_GOOD, "Puzzle completed!", 0);
    }
}

void solveGame(void)
{
    for (int r = 0; r < SIZE; r++)
        for (int c = 0; c < SIZE; c++)
            board[r][c] = solution[r][c];

    finishGame();
    gameSolved = true;
    setStatus(COL_ACCENT, "Solution displayed.", 0);
}

void saveResult(void)
{
    FILE *file = fopen("results.txt", "a");
    if (file == NULL)
    {
        setStatus(COL_BAD, "Cannot save result!", 0);
        return;
    }

    int t = getTime();
    const char *level = difficulty == 1 ? "Easy" : difficulty == 2 ? "Medium" : "Hard";

    fprintf(file,
        "Difficulty: %s | Time: %02d:%02d | Mistakes: %d | Hints: %d | Status: %s\n",
        level, t / 60, t % 60, mistakes, hintsUsed,
        gameWon ? (gameSolved ? "Solved by program" : "Won") : "In progress");

    fclose(file);
    setStatus(COL_GOOD, "Result saved to results.txt", 0);
}

/* ================= CHIZISH YORDAMCHILARI ================= */

void drawCentered(const char *text, int cx, int y, int size, Color color)
{
    int w = MeasureText(text, size);
    DrawText(text, cx - w / 2, y, size, color);
}

void drawCard(float x, float y, float w, float h, Color color)
{
    /* soya */
    DrawRectangleRounded((Rectangle){ x + 2, y + 6, w, h }, 0.08f, 12, Fade(BLACK, 0.35f));
    /* karta */
    DrawRectangleRounded((Rectangle){ x, y, w, h }, 0.08f, 12, color);
}

bool button(float x, float y, float w, float h,
            const char *text, Color color, bool enabled)
{
    Vector2 mouse = GetMousePosition();
    Rectangle rec = { x, y, w, h };
    bool hover = enabled && CheckCollisionPointRec(mouse, rec);
    bool down  = hover && IsMouseButtonDown(MOUSE_BUTTON_LEFT);

    Color fill = color;
    if (!enabled) fill = Fade(color, 0.35f);
    else if (hover) fill = ColorBrightness(color, 0.18f);

    float off = down ? 1.0f : 0.0f;

    DrawRectangleRounded((Rectangle){ x, y + 4, w, h }, 0.3f, 10, Fade(BLACK, 0.35f));
    DrawRectangleRounded((Rectangle){ x, y + off * 2, w, h }, 0.3f, 10, fill);

    int size = 18;
    int tw = MeasureText(text, size);
    DrawText(text, (int)(x + (w - tw) / 2), (int)(y + (h - size) / 2 + off * 2), size,
             enabled ? COL_TEXT : COL_MUTED);

    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

/* ================= SUDOKU JADVALINI CHIZISH ================= */

void drawSudoku(void)
{
    int gridSize = SIZE * CELL;

    drawCard(startX - 14, startY - 14, gridSize + 28, gridSize + 28, COL_CARD);

    int selVal = 0;
    if (selectedRow >= 0 && selectedCol >= 0)
        selVal = board[selectedRow][selectedCol];

    for (int r = 0; r < SIZE; r++)
    {
        for (int c = 0; c < SIZE; c++)
        {
            int x = startX + c * CELL;
            int y = startY + r * CELL;

            /* 3x3 bloklar shaxmat tartibida biroz farqli rangda */
            bool alt = (((r / 3) + (c / 3)) % 2) == 1;
            Color cellColor = alt ? COL_CELL_ALT : COL_CELL;

            if (selectedRow >= 0)
            {
                bool sameBox = (r / 3 == selectedRow / 3) && (c / 3 == selectedCol / 3);
                if (r == selectedRow || c == selectedCol || sameBox)
                    cellColor = (Color){ 46, 60, 96, 255 };

                if (selVal != 0 && board[r][c] == selVal)
                    cellColor = (Color){ 64, 92, 150, 255 };

                if (r == selectedRow && c == selectedCol)
                    cellColor = (Color){ 80, 120, 205, 255 };
            }

            /* xato kiritilganda qizil yonish */
            double since = GetTime() - errTime;
            if (r == errRow && c == errCol && since < 0.5)
            {
                float a = (float)(1.0 - since / 0.5);
                cellColor = ColorLerp(cellColor, COL_BAD, 0.75f * a);
            }

            DrawRectangle(x, y, CELL, CELL, cellColor);

            if (board[r][c] != 0)
            {
                char num[2];
                snprintf(num, sizeof(num), "%d", board[r][c]);

                Color numColor = original[r][c] != 0 ? COL_TEXT : COL_USER;
                if (gameSolved && original[r][c] == 0) numColor = COL_ACCENT2;

                int fs = 34;
                int w = MeasureText(num, fs);
                DrawText(num, x + (CELL - w) / 2, y + (CELL - fs) / 2 + 1, fs, numColor);
            }
        }
    }

    /* ingichka chiziqlar */
    for (int i = 0; i <= SIZE; i++)
    {
        int x = startX + i * CELL;
        int y = startY + i * CELL;
        DrawLine(x, startY, x, startY + gridSize, COL_LINE);
        DrawLine(startX, y, startX + gridSize, y, COL_LINE);
    }

    /* qalin 3x3 chiziqlar */
    for (int i = 0; i <= SIZE; i += 3)
    {
        int x = startX + i * CELL;
        int y = startY + i * CELL;
        DrawRectangle(x - 2, startY - 2, 4, gridSize + 4, COL_ACCENT);
        DrawRectangle(startX - 2, y - 2, gridSize + 4, 4, COL_ACCENT);
    }

    /* g'alaba oynasi */
    if (gameWon)
    {
        DrawRectangle(startX, startY, gridSize, gridSize, Fade(COL_BG, 0.78f));

        int cx = startX + gridSize / 2;
        int cy = startY + gridSize / 2;

        drawCentered(gameSolved ? "SOLUTION" : "YOU WON!", cx, cy - 60, 54,
                     gameSolved ? COL_ACCENT : COL_GOOD);

        char info[80];
        int t = getTime();
        snprintf(info, sizeof(info), "Time %02d:%02d   Mistakes %d   Hints %d",
                 t / 60, t % 60, mistakes, hintsUsed);
        drawCentered(info, cx, cy + 10, 20, COL_TEXT);
        drawCentered("Press N for a new game", cx, cy + 45, 18, COL_MUTED);
    }
}

/* ================= O'NG PANEL ================= */

void drawPanel(void)
{
    const int px = 660;
    const int pw = 250;

    /* --- Qiyinchilik --- */
    DrawText("DIFFICULTY", px, 128, 16, COL_MUTED);

    const char *dn[3] = { "EASY", "MEDIUM", "HARD" };
    for (int i = 0; i < 3; i++)
    {
        Color col = (difficulty == i + 1) ? COL_ACCENT : (Color){ 48, 60, 92, 255 };
        if (button(px + i * 86, 152, 78, 36, dn[i], col, true))
        {
            difficulty = i + 1;
            newGame();
        }
    }

    /* --- Raqamlar paneli --- */
    DrawText("NUMBER PAD", px, 208, 16, COL_MUTED);

    for (int n = 1; n <= 9; n++)
    {
        int col = (n - 1) % 3;
        int row = (n - 1) / 3;
        char t[2];
        snprintf(t, sizeof(t), "%d", n);

        bool done = countDigit(n) >= 9;
        float bx = (float)(px + col * 86);
        float by = (float)(232 + row * 52);

        if (button(bx, by, 78, 44, t, (Color){ 48, 60, 92, 255 }, !done && !gameWon))
            placeNumber(n);
    }

    if (button(px, 392, pw, 36, "ERASE (Backspace)", (Color){ 120, 60, 80, 255 }, !gameWon))
        clearCell();

    /* --- Amallar --- */
    DrawText("ACTIONS", px, 446, 16, COL_MUTED);

    if (button(px,       470, 120, 38, "NEW (N)",   (Color){ 60, 90, 190, 255 }, true)) newGame();
    if (button(px + 130, 470, 120, 38, "HINT (H)",  (Color){ 60, 90, 190, 255 }, !gameWon)) giveHint();
    if (button(px,       516, 120, 38, "SOLVE (S)", (Color){ 60, 90, 190, 255 }, !gameWon)) solveGame();
    if (button(px + 130, 516, 120, 38, "SAVE",      (Color){ 40, 140, 110, 255 }, true)) saveResult();

    /* --- Statistika kartasi --- */
    drawCard(px, 575, pw, 112, COL_CARD);

    int t = getTime();
    char buf[60];

    snprintf(buf, sizeof(buf), "%02d:%02d", t / 60, t % 60);
    DrawText("TIME", px + 16, 587, 14, COL_MUTED);
    DrawText(buf, px + 16, 604, 28, COL_ACCENT);

    snprintf(buf, sizeof(buf), "%d", mistakes);
    DrawText("MISTAKES", px + 100, 587, 14, COL_MUTED);
    DrawText(buf, px + 100, 604, 28, mistakes ? COL_BAD : COL_TEXT);

    snprintf(buf, sizeof(buf), "%d", hintsUsed);
    DrawText("HINTS", px + 190, 587, 14, COL_MUTED);
    DrawText(buf, px + 190, 604, 28, COL_GOOD);

    /* progress bar */
    int filled = countFilled();
    float prog = filled / 81.0f;

    DrawRectangleRounded((Rectangle){ (float)px + 16, 650, (float)pw - 32, 14 }, 1.0f, 8, (Color){ 12, 16, 30, 255 });
    if (prog > 0.0f)
        DrawRectangleRounded((Rectangle){ (float)px + 16, 650, ((float)pw - 32) * prog, 14 }, 1.0f, 8, COL_ACCENT2);

    snprintf(buf, sizeof(buf), "%d%%", (int)(prog * 100));
    DrawText(buf, px + pw - 16 - MeasureText(buf, 12), 667, 12, COL_MUTED);
    DrawText("PROGRESS", px + 16, 667, 12, COL_MUTED);
}

/* ================= MAIN ================= */

int main(void)
{
    srand((unsigned int)time(NULL));

    InitializeCriticalSection(&timerMutex);

    timerHandle = CreateThread(NULL, 0, timerThread, NULL, 0, NULL);
    if (timerHandle == NULL)
    {
        DeleteCriticalSection(&timerMutex);
        printf("Timer thread could not be created!\n");
        return 1;
    }

    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(940, 780, "Sudoku Game");
    SetTargetFPS(60);

    newGame();

    while (!WindowShouldClose())
    {
        /* ---------- Sichqoncha ---------- */
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        {
            Vector2 m = GetMousePosition();
            if (m.x >= startX && m.x < startX + SIZE * CELL &&
                m.y >= startY && m.y < startY + SIZE * CELL)
            {
                selectedCol = (int)((m.x - startX) / CELL);
                selectedRow = (int)((m.y - startY) / CELL);
            }
        }

        /* ---------- Strelka tugmalari ---------- */
        if (IsKeyPressed(KEY_UP)    || IsKeyPressed(KEY_W)) { if (selectedRow < 0) selectedRow = selectedCol = 0; else if (selectedRow > 0) selectedRow--; }
        if (IsKeyPressed(KEY_DOWN))                          { if (selectedRow < 0) selectedRow = selectedCol = 0; else if (selectedRow < 8) selectedRow++; }
        if (IsKeyPressed(KEY_LEFT)  || IsKeyPressed(KEY_A)) { if (selectedRow < 0) selectedRow = selectedCol = 0; else if (selectedCol > 0) selectedCol--; }
        if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) { if (selectedRow < 0) selectedRow = selectedCol = 0; else if (selectedCol < 8) selectedCol++; }

        /* ---------- Raqamlar ---------- */
        for (int n = 1; n <= 9; n++)
        {
            if (IsKeyPressed(KEY_ONE + n - 1) || IsKeyPressed(KEY_KP_1 + n - 1))
            {
                placeNumber(n);
                break;
            }
        }

        if (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressed(KEY_DELETE) || IsKeyPressed(KEY_ZERO))
            clearCell();

        /* ---------- Shortcutlar ---------- */
        if (IsKeyPressed(KEY_N)) newGame();
        if (IsKeyPressed(KEY_H)) giveHint();
        if (IsKeyPressed(KEY_S)) solveGame();

        /* ---------- Chizish ---------- */
        BeginDrawing();

        ClearBackground(COL_BG);

        /* sarlavha */
        DrawText("SUDOKU", 40, 28, 48, COL_TEXT);
        DrawRectangle(40, 82, 70, 4, COL_ACCENT);
        DrawText("C Language  |  Operating Systems Project", 40, 96, 16, COL_MUTED);

        drawSudoku();
        drawPanel();

        /* holat paneli */
        drawCard(26, 708, 600, 50, COL_CARD);
        DrawCircle(52, 733, 7, statusColor);
        DrawText(statusMessage, 70, 724, 19, statusColor);

        DrawText("Arrows: move   1-9: enter   Backspace: erase",
                 660, 735, 14, COL_MUTED);

        EndDrawing();
    }

    /* ---------- Tozalash ---------- */
    InterlockedExchange(&stopTimer, 1);
    WaitForSingleObject(timerHandle, INFINITE);
    CloseHandle(timerHandle);

    CloseWindow();
    DeleteCriticalSection(&timerMutex);

    return 0;
}