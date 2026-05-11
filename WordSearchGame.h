#ifndef WORD_SEARCH_GAME_H
#define WORD_SEARCH_GAME_H

#include "raylib.h"
#include <vector>
#include <string>
#include <utility>

class WordSearchGame {
private:
    enum GameState {
        MENU,
        PLAYING,
        GAME_WON
    };

    enum Difficulty {
        EASY,
        NORMAL,
        HARD
    };

    struct Cell {
        char letter;
        bool selected;
        bool found;
        bool hint;
        Color foundColor;
    };

    struct WordEntry {
        std::string word;
        bool found;
        Color color;
        std::vector<std::pair<int, int>> cells;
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

    static const int GRID_SIZE = 12;
    static const int CELL_SIZE = 38;
    static const int GRID_X = 95;
    static const int GRID_Y = 160;

    GameState state;
    Difficulty difficulty;

    Cell grid[GRID_SIZE][GRID_SIZE];

    std::vector<WordEntry> words;
    std::vector<Particle> particles;

    bool selecting;
    bool wantsExit;
    bool soundOn;
    bool paused;

    int startRow;
    int startCol;
    int endRow;
    int endCol;

    int wordsFound;
    int score;
    int bestScore;
    int hintsUsed;
    int maxHints;
    int combo;
    int maxCombo;
    int wrongAttempts;

    float gameTimer;
    float animationTimer;
    float cameraShake;
    float resultDelayTimer;
    float resultPopupDelay;
    float autoReturnDelay;
    float comboTimer;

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

    Color buttonBaseColor;
    Color buttonHoverColor;
    Color buttonBorderColor;
    Color buttonGlowColor;
    Color buttonTextColor;

    Sound clickSound;
    Sound foundSound;
    Sound errorSound;
    Sound winSound;
    Sound hintSound;

    bool audioReady;
    bool ownsAudio;

    bool clickLoaded;
    bool foundLoaded;
    bool errorLoaded;
    bool winLoaded;
    bool hintLoaded;

public:
    WordSearchGame();
    ~WordSearchGame();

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

    void InitGrid();
    bool PlaceWord(const std::string& word, Color color, std::vector<std::pair<int, int>>& outCells);
    void FillRandomLetters();

    int WordCountForDifficulty() const;
    int TimeForDifficulty() const;
    int MaxHintsForDifficulty() const;
    const char* DifficultyText() const;

    void TogglePause();

    void HandleMenuInput();
    void HandleGameButtons();

    void UpdateSelection();
    void ClearSelection();
    void GetSelectedCells(std::vector<std::pair<int, int>>& selectedCells) const;
    void CheckSelection();

    void UseHint();
    void ApplyWinBonus();

    std::pair<int, int> ScreenToGrid(Vector2 mouse) const;
    bool IsValidCell(int row, int col) const;

    void SpawnParticles(Vector2 pos, Color color, int count);
    void UpdateParticles();

    bool ButtonClicked(Rectangle rect) const;
    bool ButtonHovered(Rectangle rect) const;

    void DrawBackground();
    void DrawMenu();
    void DrawTopPanel();
    void DrawGrid();
    void DrawWordList();
    void DrawAdvancedStats();
    void DrawButtons();
    void DrawPauseScreen();
    void DrawWinScreen();

    void DrawButton(Rectangle rect, const char* text, Color accentColor, int fontSize = 16);
    void DrawToggleButton(Rectangle rect, const char* text, bool enabled);
};

#endif