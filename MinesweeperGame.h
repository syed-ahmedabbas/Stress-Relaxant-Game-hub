#ifndef MINESWEEPER_GAME_H
#define MINESWEEPER_GAME_H

#include "raylib.h"
#include <vector>
#include <string>

class MinesweeperGame {
private:
    static const int SW = 1000;
    static const int SH = 750;

    static const int MAX_ROWS = 20;
    static const int MAX_COLS = 24;

    static const int GRID_X = 70;
    static const int GRID_Y = 145;
    static const int GRID_W = 570;
    static const int GRID_H = 500;

    enum Screen {
        MENU,
        GAME,
        PAUSED,
        OVER
    };

    enum Difficulty {
        EASY,
        NORMAL,
        HARD,
        EXTREME
    };

    struct Cell {
        bool mine;
        bool revealed;
        bool flagged;
        int around;
    };

    struct Particle {
        Vector2 position;
        Vector2 velocity;
        float radius;
        float life;
        Color color;
    };

private:
    Screen screen;
    Difficulty difficulty;

    Cell board[MAX_ROWS][MAX_COLS];

    int rows;
    int cols;
    int mines;
    int flagsLeft;
    int revealedCount;

    int selectedRow;
    int selectedCol;

    bool firstClick;
    bool gameWon;
    bool gameLost;

    float timer;
    float animationTimer;
    float resultDelayTimer;
    float resultPopupDelay;
    float autoReturnDelay;
    float cameraShake;

    bool soundOn;
    bool wantsExit;

    std::string status;

    Color bgTop;
    Color bgBottom;
    Color panel;

    Color primary;
    Color secondary;
    Color text;
    Color muted;

    Color danger;
    Color success;
    Color warning;

    Color cellHidden;
    Color cellRevealed;
    Color cellHover;
    Color cellBorder;
    Color selectedCell;

    Color buttonBase;
    Color buttonHover;
    Color buttonBorder;
    Color buttonGlow;
    Color buttonText;

    bool audioReady;
    bool ownsAudio;

    Sound clickSound;
    Sound revealSound;
    Sound flagSound;
    Sound boomSound;
    Sound winSound;
    Sound errorSound;

    bool clickLoaded;
    bool revealLoaded;
    bool flagLoaded;
    bool boomLoaded;
    bool winLoaded;
    bool errorLoaded;

    std::vector<Particle> particles;

private:
    Sound CreateTone(float frequency, float duration, float volume);
    void LoadGeneratedSounds();
    void UnloadGeneratedSounds();
    void PlaySfx(Sound sound, bool loaded);

    void Reset();
    void StartGame();

    void SetDifficultyValues();
    void ClearBoard();

    void GenerateMines(int safeRow, int safeCol);
    void CalculateNumbers();

    bool Inside(int r, int c) const;
    bool IsSafeZone(int r, int c, int safeRow, int safeCol) const;

    void RevealCell(int r, int c);
    void FloodReveal(int r, int c);
    void ToggleFlag(int r, int c);

    bool CheckWin();

    void UpdateMenu();
    void UpdateGame();
    void UpdatePaused();
    void UpdateOver();

    void HandleMouseInput();

    void DrawBackground();
    void DrawTopPanel();
    void DrawMenu();
    void DrawGrid();
    void DrawSidePanel();
    void DrawGameButtons();
    void DrawPauseScreen();
    void DrawGameOver();

    void DrawButton(Rectangle rect, const char* label, Color color, int fontSize);
    void DrawToggleButton(Rectangle rect, const char* label, bool enabled);

    bool ButtonClicked(Rectangle rect) const;
    bool ButtonHovered(Rectangle rect) const;

    int CellSize() const;
    int BoardPixelWidth() const;
    int BoardPixelHeight() const;
    int BoardStartX() const;
    int BoardStartY() const;

    Color NumberColor(int num) const;

    const char* DifficultyText() const;
    std::string TimeStr(float seconds) const;

    void SpawnParticles(Vector2 pos, Color color, int count);
    void UpdateParticles();

public:
    MinesweeperGame();
    MinesweeperGame(const MinesweeperGame& other);
    ~MinesweeperGame();

    void Update();
    void Draw();

    bool WantsToExit() const;
};

#endif