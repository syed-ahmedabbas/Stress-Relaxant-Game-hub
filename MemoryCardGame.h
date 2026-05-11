#ifndef MEMORY_CARD_GAME_H
#define MEMORY_CARD_GAME_H

#include "raylib.h"
#include <vector>

class MemoryCardGame {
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
        HARD,
        EXTREME
    };

    struct Card {
        int imageId;
        bool flipped;
        bool matched;
        Rectangle rect;
        float scale;
        float rotation;
        float shakeTimer;
        float glowTimer;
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

    static const int PAIR_COUNT = 8;
    static const int TOTAL_CARDS = 16;
    static const int COLS = 4;
    static const int ROWS = 4;

    Screen screen;
    Difficulty difficulty;

    std::vector<Card> cards;
    std::vector<Particle> particles;

    Texture2D backTexture;
    Texture2D faceTextures[PAIR_COUNT];

    bool backLoaded;
    bool faceLoaded[PAIR_COUNT];

    int firstCard;
    int secondCard;
    bool checkingPair;
    float checkTimer;

    int moves;
    int matches;
    int score;
    int bestScore;
    int combo;
    int starsEarned;

    float gameTimer;
    float animationTimer;
    float previewTimer;

    bool wantsExit;
    bool soundOn;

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

    Color cardBackColor;
    Color cardFrontColor;
    Color cardBorderColor;

    Color buttonBaseColor;
    Color buttonHoverColor;
    Color buttonBorderColor;
    Color buttonGlowColor;
    Color buttonTextColor;

    Sound flipSound;
    Sound matchSound;
    Sound wrongSound;
    Sound winSound;
    Sound clickSound;

    bool audioReady;
    bool ownsAudio;
    bool flipLoaded;
    bool matchLoaded;
    bool wrongLoaded;
    bool winLoaded;
    bool clickLoaded;

public:
    MemoryCardGame();
    ~MemoryCardGame();

    void Reset();
    void Update();
    void Draw();

    bool IsGameWon() const;
    bool WantsToExit() const;
    int GetScore() const;
    int GetStarsEarned() const;
    const char* GetGameName() const;

private:
    void LoadTextures();
    void UnloadTextures();

    Sound CreateTone(float frequency, float duration, float volume);
    void LoadGeneratedSounds();
    void UnloadGeneratedSounds();
    void PlaySfx(Sound sound, bool loaded);

    void StartGame(Difficulty selectedDifficulty);
    void InitializeCards();
    void ShuffleCards();

    void UpdateMenu();
    void UpdatePlaying();
    void UpdateCards();
    void UpdateParticles();

    void HandleMouseClick();
    void HandlePairChecking();
    void CheckSelectedCards();

    void CalculateStars();
    const char* GetRankText() const;

    void SpawnParticles(Vector2 pos, Color color, int count);

    bool ButtonClicked(Rectangle rect) const;
    bool ButtonHovered(Rectangle rect) const;

    void DrawBackground();
    void DrawTopPanel();
    void DrawMenu();
    void DrawCards();
    void DrawButtons();
    void DrawWinScreen();
    void DrawPauseScreen();
    void DrawButton(Rectangle rect, const char* label, Color color, int fontSize = 18);
    void DrawToggleButton(Rectangle rect, const char* label, bool enabled);
    void DrawFallbackCardIcon(Rectangle rect, int imageId);

    const char* DifficultyText() const;
};

#endif