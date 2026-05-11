#ifndef TIC_TAC_TOE_GAME_H
#define TIC_TAC_TOE_GAME_H

#include "raylib.h"
#include <vector>

class TicTacToeGame {
private:
    enum Player {
        NONE,
        X,
        O
    };

    enum GameState {
        MENU,
        PLAYING,
        PAUSED,
        ROUND_OVER
    };

    enum GameMode {
        PLAYER_VS_PLAYER,
        PLAYER_VS_COMPUTER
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

    static const int SCREEN_WIDTH = 1000;
    static const int SCREEN_HEIGHT = 750;

    static const int BOARD_SIZE = 3;
    static const int CELL_SIZE = 130;
    static const int BOARD_X = 305;
    static const int BOARD_Y = 185;

    Player board[BOARD_SIZE][BOARD_SIZE];

    Player currentPlayer;
    Player winner;

    GameState state;
    GameMode gameMode;
    Difficulty difficulty;

    bool drawGame;
    bool wantsExit;
    bool soundOn;

    int xScore;
    int oScore;
    int draws;
    int roundNumber;

    float animationTimer;
    float entryTimer;
    float winAnimationTimer;
    float resultDelayTimer;
    float resultPopupDelay;
    float autoReturnDelay;
    float aiTimer;
    float cameraShake;

    int winStartRow;
    int winStartCol;
    int winEndRow;
    int winEndCol;

    std::vector<Particle> particles;

    Sound clickSound;
    Sound placeSound;
    Sound winSound;
    Sound drawSound;
    Sound errorSound;

    bool audioReady;
    bool ownsAudio;
    bool clickLoaded;
    bool placeLoaded;
    bool winLoaded;
    bool drawLoaded;
    bool errorLoaded;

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

    Color cellBaseColor;
    Color boardLineColor;

    Color buttonBaseColor;
    Color buttonHoverColor;
    Color buttonBorderColor;
    Color buttonGlowColor;
    Color buttonTextColor;

public:
    TicTacToeGame();
    ~TicTacToeGame();

    void Reset();
    void NewRound();
    void Update();
    void Draw();

    bool WantsToExit() const;

private:
    void SetDifficulty(Difficulty diff);
    const char* DifficultyText() const;
    const char* ModeText() const;
    const char* CurrentTurnText() const;

    void HandleMenuInput();
    void HandleGameInput();
    void HandleGameButtons();
    void HandleAI();

    void MakeMove(int row, int col);
    void AIMove();

    int EvaluateBoard() const;
    int Minimax(bool isMaximizing, int depth);
    bool BoardFull() const;

    bool HasWin(Player player) const;
    bool CheckWin(Player player);
    bool CheckDraw() const;

    void SpawnParticles(Vector2 position, Color color, int count);
    void UpdateParticles();

    Sound CreateTone(float frequency, float duration, float volume);
    void LoadGeneratedSounds();
    void UnloadGeneratedSounds();
    void PlaySfx(Sound sound, bool loaded);

    bool ButtonClicked(Rectangle rect) const;
    bool ButtonHovered(Rectangle rect) const;

    void DrawBackground();
    void DrawTopPanel();
    void DrawMenu();
    void DrawBoard();
    void DrawMarks();
    void DrawWinLine();
    void DrawButtons();

    void DrawButton(Rectangle rect, const char* text, Color accentColor, int fontSize = 17);
    void DrawToggleButton(Rectangle rect, const char* text, bool enabled);
    void DrawPauseScreen();
    void DrawResultScreen();

    void DrawScoreCard(Rectangle rect, const char* label, int value, Color color);
    void DrawXMark(float centerX, float centerY, float size, Color color);
    void DrawOMark(float centerX, float centerY, float size, Color color);
};

#endif