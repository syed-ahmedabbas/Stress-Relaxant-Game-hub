#ifndef CHESS_GAME_H
#define CHESS_GAME_H

#include "raylib.h"
#include <vector>
#include <string>
#include <utility>

class ChessGame {
private:
    enum PieceType { NONE, PAWN, KNIGHT, BISHOP, ROOK, QUEEN, KING };
    enum Side { NO_SIDE, WHITE_SIDE, BLACK_SIDE };
    enum Screen { MENU, GAME, OVER };
    enum Mode { PVP, PVC };
    enum Difficulty { EASY, NORMAL, HARD };

    struct Piece {
        PieceType type;
        Side side;
    };

    struct Move {
        int fx, fy, tx, ty;
        PieceType promo;
        bool castle;
        bool enPassant;
    };

    struct Rights {
        bool wk = true;
        bool wq = true;
        bool bk = true;
        bool bq = true;
    };

    struct Particle {
        Vector2 position;
        Vector2 velocity;
        float radius;
        float life;
        Color color;
    };

    static const int N = 8;

    static const int TILE = 64;
    static const int BX = 90;
    static const int BY = 145;

    static const int SW = 1000;
    static const int SH = 750;

    Piece board[N][N];
    Rights rights;

    Screen screen;
    Mode mode;
    Difficulty difficulty;
    Side turn;

    bool selected;
    int sx, sy;
    std::vector<Move> selectedMoves;

    int epX, epY;

    float whiteTime;
    float blackTime;
    float aiDelay;
    float animationTimer;
    float resultDelayTimer;
    float resultPopupDelay;
    float autoReturnDelay;
    float cameraShake;

    int lastFx, lastFy, lastTx, lastTy;

    std::string status;
    bool wantsExit;
    bool soundOn;

    Font chessFont;
    bool fontLoaded;

    Sound clickSound;
    Sound moveSound;
    Sound captureSound;
    Sound checkSound;
    Sound winSound;
    Sound errorSound;

    bool audioReady;
    bool ownsAudio;
    bool clickLoaded;
    bool moveLoaded;
    bool captureLoaded;
    bool checkLoaded;
    bool winLoaded;
    bool errorLoaded;

    std::vector<Particle> particles;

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
    Color lightSq;
    Color darkSq;

    Color buttonBase;
    Color buttonHover;
    Color buttonBorder;
    Color buttonGlow;
    Color buttonText;

public:
    ChessGame();
    ChessGame(const ChessGame& other);
    ~ChessGame();

    void Reset();
    void Update();
    void Draw();

    bool WantsToExit() const;

private:
    Piece EmptyPiece();
    Side Enemy(Side s);

    bool Inside(int x, int y);
    bool EmptyAt(int x, int y);
    bool EnemyAt(int x, int y, Side s);

    void Start(Mode m);
    void InitBoard();

    std::pair<int, int> KingPos(Side s);
    bool Attacked(int tx, int ty, Side by);
    bool InCheck(Side s);

    void AddSlide(std::vector<Move>& ms, int x, int y, Side s, std::vector<std::pair<int, int>> dirs);

    std::vector<Move> Pseudo(Side s);
    std::vector<Move> Legal(Side s);
    std::vector<Move> LegalForPiece(int x, int y);

    void ApplyNoTurn(const Move& m);
    void ApplyMove(const Move& m);

    int Value(PieceType t);
    int Evaluate();
    int MiniMax(int depth, int alpha, int beta, Side sideToMove);
    Move BestAI();

    void UpdateStatus();
    void UpdateMenu();
    void UpdateGame();
    void HandleClick();

    Sound CreateTone(float frequency, float duration, float volume);
    void LoadGeneratedSounds();
    void UnloadGeneratedSounds();
    void PlaySfx(Sound sound, bool loaded);

    void SpawnParticles(Vector2 pos, Color color, int count);
    void UpdateParticles();

    bool ButtonClicked(Rectangle rect) const;
    bool ButtonHovered(Rectangle rect) const;

    const char* Symbol(Piece p);
    const char* Letter(Piece p);
    std::string TimeStr(float seconds);
    const char* DifficultyText() const;

    void DrawBackground();
    void DrawTop();
    void DrawMenu();
    void DrawBoard();
    void DrawPieces();
    void DrawSidePanel();
    void DrawButtons();
    void DrawButton(Rectangle rect, const char* label, Color color, int fontSize = 16);
    void DrawToggleButton(Rectangle rect, const char* label, bool enabled);
    void DrawGameOver();
};

#endif