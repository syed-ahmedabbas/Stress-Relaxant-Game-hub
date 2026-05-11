#ifndef GAME_HUB_H
#define GAME_HUB_H

#include "raylib.h"
#include <string>
#include <vector>
#include <memory>

#include "ChessGame.h"
#include "MemoryCardGame.h"
#include "PingPongGame.h"
#include "SlidePuzzleGame.h"
#include "SnakeGame.h"
#include "TicTacToeGame.h"
#include "WordSearchGame.h"
#include "SudokuGame.h"
#include "MinesweeperGame.h"

class GameHub {
private:
    enum HubState {
        HUB_MENU,
        HUB_TRANSITION,
        HUB_PLAYING
    };

    enum GameId {
        GAME_NONE = -1,
        GAME_CHESS,
        GAME_MEMORY,
        GAME_PINGPONG,
        GAME_SLIDE,
        GAME_SNAKE,
        GAME_TICTACTOE,
        GAME_WORDSEARCH,
        GAME_SUDOKU,
        GAME_MINESWEEPER
    };

    struct GameCard {
        GameId id;
        std::string title;
        std::string subtitle;
        Rectangle rect;
        Color mainColor;
        Color accentColor;
        const char* symbol;
        const char* imagePath;
        Texture2D image;
        bool imageLoaded;
        float hoverScale;
    };

    struct FallingLetter {
        char letter;
        Vector2 position;
        Vector2 velocity;
        float rotation;
        float rotationSpeed;
        bool landed;
    };

    struct PuzzlePiece {
        Rectangle rect;
        Vector2 position;
        Vector2 velocity;
        float rotation;
        float rotationSpeed;
    };

    static const int SCREEN_WIDTH = 1000;
    static const int SCREEN_HEIGHT = 750;

    HubState state;
    GameId selectedGame;
    GameId activeGame;

    std::vector<GameCard> cards;
    std::vector<FallingLetter> fallingLetters;
    std::vector<PuzzlePiece> puzzlePieces;

    std::unique_ptr<ChessGame> chessGame;
    std::unique_ptr<MemoryCardGame> memoryGame;
    std::unique_ptr<PingPongGame> pingPongGame;
    std::unique_ptr<SlidePuzzleGame> slidePuzzleGame;
    std::unique_ptr<SnakeGame> snakeGame;
    std::unique_ptr<TicTacToeGame> ticTacToeGame;
    std::unique_ptr<WordSearchGame> wordSearchGame;
    std::unique_ptr<SudokuGame> sudokuGame;
    std::unique_ptr<MinesweeperGame> minesweeperGame;

    float animationTimer;
    float transitionTimer;
    float shakeTimer;
    float impactTimer;

    float dropY;
    float dropVelocity;
    bool impactDone;

    float snakeHeadX;
    float snakeTailX;
    float snakeMouthOpen;
    float snakeMenuEatAlpha;
    bool snakeBiteDone;

    float ballX;
    float ballY;
    float ballVX;
    float ballVY;
    float leftPaddleY;
    float rightPaddleY;

Font symbolFont;
bool symbolFontLoaded;
    
    bool wantsExit;
    bool soundOn;

    Sound clickSound;
    Sound impactSound;
    Sound softFallSound;
    Sound biteSound;
    Sound whooshSound;
    Sound flipSound;
    Sound bounceSound;
    Sound breakSound;

    bool audioReady;
    bool ownsAudio;

    bool clickLoaded;
    bool impactLoaded;
    bool softFallLoaded;
    bool biteLoaded;
    bool whooshLoaded;
    bool flipLoaded;
    bool bounceLoaded;
    bool breakLoaded;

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

public:
    GameHub();
    ~GameHub();

    void Update();
    void Draw();

    bool WantsToExit() const;

private:
    void CreateCards();
    void LoadCardImages();
    void UnloadCardImages();

    void UpdateMenu();
    void UpdateTransition();
    void UpdatePlaying();

    void StartTransition(GameId id);
    void LaunchSelectedGame();
    void CloseActiveGame();

    void PrepareWordSearchTransition();
    void PreparePuzzleTransition();

    void UpdateChessTransition(float dt);
    void UpdateWordSearchTransition(float dt);
    void UpdateSnakeTransition(float dt);
    void UpdateTicTacToeTransition(float dt);
    void UpdatePuzzleTransition(float dt);
    void UpdateMemoryTransition(float dt);
    void UpdatePingPongTransition(float dt);
    void UpdateSudokuTransition(float dt);
    void UpdateMinesweeperTransition(float dt);
    void UpdateDefaultTransition(float dt);

    void DrawBackground();
    void DrawHeader();
    void DrawMenu();
    void DrawCard(GameCard& card);

    void DrawTransition();
    void DrawChessTransition();
    void DrawWordSearchTransition();
    void DrawSnakeTransition();
    void DrawTicTacToeTransition();
    void DrawPuzzleTransition();
    void DrawMemoryTransition();
    void DrawPingPongTransition();
    void DrawSudokuTransition();
    void DrawMinesweeperTransition();
    void DrawDefaultTransition();

    void DrawFakeMenuForTransition(float alpha);
    void DrawHubButton(Rectangle rect, const char* text, Color base, Color hover, int fontSize);

    bool ButtonClicked(Rectangle rect) const;
    bool ButtonHovered(Rectangle rect) const;

    const char* GetTransitionTitle(GameId id) const;
    Color GetTransitionColor(GameId id) const;

    Sound CreateTone(float frequency, float duration, float volume);
    void LoadGeneratedSounds();
    void UnloadGeneratedSounds();
    void PlaySfx(Sound sound, bool loaded);
};

#endif