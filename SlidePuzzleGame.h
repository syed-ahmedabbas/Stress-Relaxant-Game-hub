#ifndef SLIDE_PUZZLE_GAME_H
#define SLIDE_PUZZLE_GAME_H

#include "raylib.h"
#include <vector>

class SlidePuzzleGame {
private:
    enum Screen {
        MENU,
        PLAYING,
        PAUSED,
        WIN
    };

    enum Difficulty {
        EASY,
        NORMAL,
        HARD
    };

    struct Particle {
        Vector2 position;
        Vector2 velocity;
        float radius;
        float life;
        Color color;
    };

    struct MoveRecord {
        int movedRow;
        int movedCol;
        int emptyRowBefore;
        int emptyColBefore;
    };

    static const int SCREEN_WIDTH = 1000;
    static const int SCREEN_HEIGHT = 750;

    static const int GRID_SIZE = 4;
    static const int TILE_SIZE = 112;
    static const int GRID_X = 120;
    static const int GRID_Y = 165;

    static const int TOTAL_PUZZLES = 4;

    int board[GRID_SIZE][GRID_SIZE];
    int emptyRow;
    int emptyCol;

    Texture2D puzzleTextures[TOTAL_PUZZLES];
    bool puzzleLoaded[TOTAL_PUZZLES];
    bool anyTextureLoaded;
    int currentPuzzleIndex;

    Screen screen;
    Difficulty difficulty;

    int moves;
    int score;
    int bestScore;

    float gameTimer;
    float animationTimer;
    float hintTimer;
    float cameraShake;
    float previewTimer;

    bool gameWon;
    bool wantsExit;
    bool soundOn;

    std::vector<Particle> particles;
    std::vector<MoveRecord> moveHistory;

    Color bgTop;
    Color bgBottom;
    Color panelColor;
    Color primaryColor;
    Color secondaryColor;
    Color textColor;
    Color mutedText;
    Color dangerColor;
    Color successColor;
    Color warningColor;
    Color boardColor;
    Color tileColor;
    Color tileBorderColor;

    Color buttonBaseColor;
    Color buttonHoverColor;
    Color buttonBorderColor;
    Color buttonGlowColor;
    Color buttonTextColor;

    Sound moveSound;
    Sound wrongSound;
    Sound winSound;
    Sound clickSound;
    Sound hintSound;

    bool audioReady;
    bool ownsAudio;
    bool moveLoaded;
    bool wrongLoaded;
    bool winLoaded;
    bool clickLoaded;
    bool hintLoaded;

public:
    SlidePuzzleGame();
    ~SlidePuzzleGame();

    void Reset();
    void Update();
    void Draw();

    bool WantsToExit() const;
    int GetScore() const;

private:
    void LoadAssets();
    void UnloadAssets();

    Sound CreateTone(float frequency, float duration, float volume);
    void LoadGeneratedSounds();
    void UnloadGeneratedSounds();
    void PlaySfx(Sound sound, bool loaded);

    void StartGame(Difficulty selectedDifficulty);

    void SelectRandomPuzzle();
    void CreateSolvedBoard();
    void ShuffleBoard();
    bool IsSolved();

    void UpdateMenu();
    void UpdatePlaying();
    void UpdatePaused();
    void UpdateWin();

    void HandleMouseInput();
    bool IsTileMovable(int row, int col) const;
    void TryMoveTile(int row, int col);
    void UndoMove();
    void ShowHint();

    void SpawnParticles(Vector2 pos, Color color, int count);
    void UpdateParticles();

    bool ButtonClicked(Rectangle rect) const;
    bool ButtonHovered(Rectangle rect) const;

    const char* DifficultyText() const;

    void DrawBackground();
    void DrawMenu();
    void DrawTopPanel();
    void DrawBoard();
    void DrawTiles();
    void DrawPreviewPanel();
    void DrawButtons();
    void DrawPauseScreen();
    void DrawWinScreen();

    void DrawButton(Rectangle rect, const char* text, Color color, int fontSize = 17);
    void DrawToggleButton(Rectangle rect, const char* text, bool enabled);
};

#endif