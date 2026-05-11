#ifndef PING_PONG_GAME_H
#define PING_PONG_GAME_H

#include "raylib.h"
#include <vector>

class PingPongGame {
private:
    enum GameMode {
        MENU,
        PLAY_AI,
        PLAY_2P,
        PAUSED,
        GAME_OVER
    };

    enum Difficulty {
        EASY,
        NORMAL,
        HARD
    };

    struct Paddle {
        Rectangle rect;
        float speed;
    };

    struct Ball {
        Vector2 position;
        Vector2 velocity;
        float radius;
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

    GameMode mode;
    GameMode previousMode;
    Difficulty difficulty;

    Paddle player1;
    Paddle player2;
    Ball ball;

    std::vector<Vector2> ballTrail;
    std::vector<Particle> particles;

    int score1;
    int score2;
    int miss1;
    int miss2;

    float timer;
    float animationTimer;
    float cameraShake;
    float serveDelay;

    bool wantsExit;
    bool soundOn;

    Sound paddleSound;
    Sound wallSound;
    Sound scoreSound;
    Sound clickSound;
    Sound winSound;

    bool audioReady;
    bool ownsAudio;
    bool paddleLoaded;
    bool wallLoaded;
    bool scoreLoaded;
    bool clickLoaded;
    bool winLoaded;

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

    Color arenaColor;
    Color arenaLineColor;

    Color buttonBaseColor;
    Color buttonHoverColor;
    Color buttonBorderColor;
    Color buttonGlowColor;
    Color buttonTextColor;

public:
    PingPongGame();
    ~PingPongGame();

    void Reset();
    void Update();
    void Draw();

    bool WantsToExit() const;

private:
    void ResetMatch();
    void ResetBall();

    void UpdateMenu();
    void UpdateGame();
    void UpdateGameOver();
    void UpdatePaused();

    void ControlPlayerWithMouse();
    void MovePaddle(Paddle& paddle, float direction, float dt);
    void ClampPaddle(Paddle& paddle);
    void UpdateAI(float dt);
    void CheckCollisions();

    void SpawnParticles(Vector2 pos, Color color, int count);
    void UpdateParticles();
    void UpdateBallTrail();

    Sound CreateTone(float frequency, float duration, float volume);
    void LoadGeneratedSounds();
    void UnloadGeneratedSounds();
    void PlaySfx(Sound sound, bool loaded);

    void DrawBackground();
    void DrawTopPanel();
    void DrawMenu();
    void DrawGame();
    void DrawGameOver();
    void DrawPauseScreen();
    void DrawButtons();

    void DrawButton(Rectangle rect, const char* text, Color color, int fontSize = 17);
    void DrawToggleButton(Rectangle rect, const char* text, bool enabled);

    bool ButtonClicked(Rectangle rect) const;
    bool ButtonHovered(Rectangle rect) const;

    const char* DifficultyText() const;
    const char* ModeText() const;
};

#endif