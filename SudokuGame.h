#ifndef SUDOKU_GAME_H
#define SUDOKU_GAME_H

#include "raylib.h"
#include <vector>
#include <string>

class SudokuGame {
private:
    static const int N = 9;
    static const int SW = 1000;
    static const int SH = 750;

    static const int GRID_X = 80;
    static const int GRID_Y = 145;
    static const int CELL = 56;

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

    struct Particle {
        Vector2 position;
        Vector2 velocity;
        float radius;
        float life;
        Color color;
    };

    Screen screen;
    Difficulty difficulty;

    int puzzle[N][N];
    int solution[N][N];
    int player[N][N];
    bool fixedCell[N][N];
    bool noteMode;
    bool notes[N][N][10];

    int selectedRow;
    int selectedCol;

    int mistakes;
    int hintsUsed;
    int maxMistakes;
    int maxHints;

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

    Color fixedColor;
    Color playerColor;
    Color selectedColor;
    Color sameNumberColor;
    Color wrongColor;

    Color buttonBase;
    Color buttonHover;
    Color buttonBorder;
    Color buttonGlow;
    Color buttonText;

    bool audioReady;
    bool ownsAudio;

    Sound clickSound;
    Sound writeSound;
    Sound eraseSound;
    Sound winSound;
    Sound errorSound;
    Sound hintSound;

    bool clickLoaded;
    bool writeLoaded;
    bool eraseLoaded;
    bool winLoaded;
    bool errorLoaded;
    bool hintLoaded;

    std::vector<Particle> particles;

private:
    Sound CreateTone(float frequency, float duration, float volume);
    void LoadGeneratedSounds();
    void UnloadGeneratedSounds();
    void PlaySfx(Sound sound, bool loaded);

    void Reset();
    void StartGame();
    void ClearBoard();
    void ClearNotes();

    bool FillBoard(int row, int col);
    bool IsSafe(int board[N][N], int row, int col, int num);
    void GeneratePuzzle();
    void RemoveCells(int removeCount);

    bool IsSolved();
    bool IsBoardFull();
    bool HasConflict(int row, int col, int num);
    int CountEmptyCells();
    int GetRemoveCount() const;

    void UpdateMenu();
    void UpdateGame();
    void UpdatePaused();
    void UpdateOver();

    void HandleCellClick();
    void HandleNumberInput();
    void HandleNumberPad();
    void GiveHint();

    void DrawBackground();
    void DrawTopPanel();
    void DrawMenu();
    void DrawGrid();
    void DrawNumbers();
    void DrawSidePanel();
    void DrawNumberPad();
    void DrawGameButtons();
    void DrawPauseScreen();
    void DrawGameOver();

    void DrawButton(Rectangle rect, const char* label, Color color, int fontSize);
    void DrawToggleButton(Rectangle rect, const char* label, bool enabled);

    bool ButtonClicked(Rectangle rect) const;
    bool ButtonHovered(Rectangle rect) const;

    void SpawnParticles(Vector2 pos, Color color, int count);
    void UpdateParticles();

    const char* DifficultyText() const;
    std::string TimeStr(float seconds) const;

public:
    SudokuGame();
    SudokuGame(const SudokuGame& other);
    ~SudokuGame();

    void Update();
    void Draw();

    bool WantsToExit() const;
};

#endif