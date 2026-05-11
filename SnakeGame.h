#ifndef SNAKE_GAME_H
#define SNAKE_GAME_H

#include "raylib.h"
#include <deque>
#include <vector>

class SnakeGame {
private:
    enum GameState {
        MENU,
        PLAYING,
        PAUSED,
        GAME_OVER
    };

    enum Difficulty {
        EASY,
        NORMAL,
        HARD,
        EXTREME
    };

    enum PowerType {
        POWER_NONE,
        POWER_SHIELD,
        POWER_SLOW,
        POWER_DOUBLE_SCORE,
        POWER_GHOST
    };

    struct Snake {
        std::deque<Vector2> body;
        Vector2 direction;
        bool addSegment;
    };

    struct Particle {
        Vector2 position;
        Vector2 velocity;
        float radius;
        float life;
        Color color;
    };

    struct PowerUp {
        Vector2 position;
        PowerType type;
        bool active;
        float spawnTimer;
    };

    static const int SCREEN_WIDTH = 1000;
    static const int SCREEN_HEIGHT = 750;

    static const int CELL_SIZE = 24;
    static const int CELL_COUNT = 20;
    static const int OFFSET_X = 190;
    static const int OFFSET_Y = 150;

    GameState state;
    Difficulty difficulty;

    Snake snake;
    Vector2 food;
    Vector2 goldenFood;

    PowerUp powerUp;
    PowerType activePower;

    std::vector<Vector2> obstacles;
    std::vector<Particle> particles;

    int score;
    int bestScore;
    int level;
    int foodsEaten;

    bool running;
    bool wantsExit;
    bool soundOn;

    bool goldenFoodActive;
    bool shieldActive;
    bool doubleScoreActive;
    bool ghostActive;

    double lastUpdateTime;
    float baseMoveInterval;
    float moveInterval;

    float gameTimer;
    float animationTimer;
    float cameraShake;
    float powerTimer;
    float powerSpawnCooldown;
    float goldenFoodTimer;

    Color bgTop;
    Color bgBottom;
    Color panelColor;
    Color primaryColor;
    Color secondaryColor;
    Color snakeColor;
    Color foodColor;
    Color textColor;
    Color mutedText;
    Color dangerColor;
    Color successColor;
    Color warningColor;

    Color boardColor;
    Color gridLineColor;

    Color buttonBaseColor;
    Color buttonHoverColor;
    Color buttonBorderColor;
    Color buttonGlowColor;
    Color buttonTextColor;

    Sound eatSound;
    Sound clickSound;
    Sound gameOverSound;
    Sound powerSound;
    Sound levelSound;

    bool audioReady;
    bool ownsAudio;

    bool eatLoaded;
    bool clickLoaded;
    bool gameOverLoaded;
    bool powerLoaded;
    bool levelLoaded;

public:
    SnakeGame();
    ~SnakeGame();

    void Reset();
    void Update();
    void Draw();

    bool WantsToExit() const;
    int GetScore() const;

private:
    Sound CreateTone(float frequency, float duration, float volume);
    void LoadGeneratedSounds();
    void UnloadGeneratedSounds();
    void PlaySfx(Sound sound, bool loaded);

    void StartGame(Difficulty selectedDifficulty);
    void ResetAdvancedSystems();

    bool EventTriggered(double interval);

    Vector2 GenerateRandomFood();
    bool ElementInSnake(Vector2 position) const;
    bool ElementInObstacles(Vector2 position) const;
    bool IsBlockedCell(Vector2 position) const;

    void GenerateObstacles();

    void UpdateMenu();
    void UpdatePlaying();
    void UpdatePaused();
    void UpdateGameOver();

    void HandleGameInput();
    void HandleGameButtons();

    void UpdateSnake();
    void CheckFoodCollision();
    void CheckGoldenFoodCollision();
    void CheckPowerUpCollision();
    void CheckObstacleCollision();
    void CheckWallCollision();
    void CheckTailCollision();

    void GameOver();

    void SpawnPowerUp();
    void UpdatePowerUp(float dt);
    void ApplyPowerUp(PowerType type);
    void EndPowerUp();

    void SpawnGoldenFood();
    void UpdateGoldenFood(float dt);

    void SpawnParticles(Vector2 pos, Color color, int count);
    void UpdateParticles();

    bool ButtonClicked(Rectangle rect) const;
    bool ButtonHovered(Rectangle rect) const;

    const char* DifficultyText() const;
    const char* PowerText(PowerType type) const;
    Color PowerColor(PowerType type) const;

    void DrawBackground();
    void DrawMenu();
    void DrawTopPanel();
    void DrawGrid();
    void DrawSnake();
    void DrawFood();
    void DrawGoldenFood();
    void DrawPowerUp();
    void DrawObstacles();
    void DrawSidePanel();
    void DrawAdvancedInfo();
    void DrawButtons();
    void DrawPauseScreen();
    void DrawGameOverScreen();

    void DrawButton(Rectangle rect, const char* text, Color color, int fontSize = 16);
    void DrawToggleButton(Rectangle rect, const char* text, bool enabled);
};

#endif