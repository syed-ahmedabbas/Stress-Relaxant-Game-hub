#include "ChessGame.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <cstdio>

ChessGame::ChessGame() {
    bgTop = {238, 248, 255, 255};
    bgBottom = {255, 255, 255, 255};
    panel = {255, 255, 255, 240};

    primary = {0, 105, 220, 255};
    secondary = {80, 170, 255, 255};

    text = {20, 35, 55, 255};
    muted = {95, 115, 135, 255};

    danger = {220, 60, 70, 255};
    success = {0, 155, 110, 255};
    warning = {240, 160, 40, 255};

    lightSq = {237, 246, 255, 255};
    darkSq = {93, 150, 210, 255};

    buttonBase = {0, 105, 220, 255};
    buttonHover = {25, 135, 245, 255};
    buttonBorder = {5, 45, 105, 255};
    buttonGlow = {80, 170, 255, 255};
    buttonText = {255, 255, 255, 255};

    srand((unsigned int)time(nullptr));

    fontLoaded = false;
    chessFont = GetFontDefault();

    int chessCodepoints[] = {
        0x2654, // ♔
        0x2655, // ♕
        0x2656, // ♖
        0x2657, // ♗
        0x2658, // ♘
        0x2659, // ♙
        0x265A, // ♚
        0x265B, // ♛
        0x265C, // ♜
        0x265D, // ♝
        0x265E, // ♞
        0x265F  // ♟
    };

    if (FileExists("assets/fonts/chess.ttf")) {
        chessFont = LoadFontEx("assets/fonts/chess.ttf", 64, chessCodepoints, 12);
        SetTextureFilter(chessFont.texture, TEXTURE_FILTER_BILINEAR);
        fontLoaded = true;
    }
    else if (FileExists("chess.ttf")) {
        chessFont = LoadFontEx("chess.ttf", 64, chessCodepoints, 12);
        SetTextureFilter(chessFont.texture, TEXTURE_FILTER_BILINEAR);
        fontLoaded = true;
    }

    audioReady = false;
    ownsAudio = false;

    clickLoaded = false;
    moveLoaded = false;
    captureLoaded = false;
    checkLoaded = false;
    winLoaded = false;
    errorLoaded = false;

    if (!IsAudioDeviceReady()) {
        InitAudioDevice();
        ownsAudio = true;
    }

    audioReady = IsAudioDeviceReady();
    LoadGeneratedSounds();

    soundOn = true;
    wantsExit = false;
    difficulty = NORMAL;

    resultPopupDelay = 2.0f;
    autoReturnDelay = 5.0f;

    Reset();
    screen = MENU;
}

ChessGame::ChessGame(const ChessGame& other) {
    for (int y = 0; y < N; y++) {
        for (int x = 0; x < N; x++) {
            board[y][x] = other.board[y][x];
        }
    }

    rights = other.rights;
    screen = other.screen;
    mode = other.mode;
    difficulty = other.difficulty;
    turn = other.turn;
    selected = other.selected;
    sx = other.sx;
    sy = other.sy;
    selectedMoves = other.selectedMoves;
    epX = other.epX;
    epY = other.epY;
    whiteTime = other.whiteTime;
    blackTime = other.blackTime;
    aiDelay = other.aiDelay;
    animationTimer = other.animationTimer;
    resultDelayTimer = other.resultDelayTimer;
    resultPopupDelay = other.resultPopupDelay;
    autoReturnDelay = other.autoReturnDelay;
    cameraShake = other.cameraShake;
    lastFx = other.lastFx;
    lastFy = other.lastFy;
    lastTx = other.lastTx;
    lastTy = other.lastTy;
    status = other.status;
    wantsExit = other.wantsExit;
    soundOn = other.soundOn;

    bgTop = other.bgTop;
    bgBottom = other.bgBottom;
    panel = other.panel;
    primary = other.primary;
    secondary = other.secondary;
    text = other.text;
    muted = other.muted;
    danger = other.danger;
    success = other.success;
    warning = other.warning;
    lightSq = other.lightSq;
    darkSq = other.darkSq;

    buttonBase = other.buttonBase;
    buttonHover = other.buttonHover;
    buttonBorder = other.buttonBorder;
    buttonGlow = other.buttonGlow;
    buttonText = other.buttonText;

    chessFont = GetFontDefault();
    fontLoaded = false;

    audioReady = false;
    ownsAudio = false;

    clickLoaded = false;
    moveLoaded = false;
    captureLoaded = false;
    checkLoaded = false;
    winLoaded = false;
    errorLoaded = false;
}

ChessGame::~ChessGame() {
    UnloadGeneratedSounds();

    if (fontLoaded) {
        UnloadFont(chessFont);
    }

    if (ownsAudio && audioReady) {
        CloseAudioDevice();
    }
}

Sound ChessGame::CreateTone(float frequency, float duration, float volume) {
    const int sampleRate = 44100;
    int sampleCount = (int)(sampleRate * duration);

    short* samples = new short[sampleCount];

    for (int i = 0; i < sampleCount; i++) {
        float t = (float)i / sampleRate;
        float envelope = 1.0f;

        if (i < sampleCount * 0.10f) {
            envelope = (float)i / (sampleCount * 0.10f);
        }
        else if (i > sampleCount * 0.70f) {
            envelope = 1.0f - ((float)i - sampleCount * 0.70f) / (sampleCount * 0.30f);
        }

        float wave = sinf(2.0f * 3.14159f * frequency * t);
        samples[i] = (short)(wave * 32767 * volume * envelope);
    }

    Wave waveData;
    waveData.frameCount = sampleCount;
    waveData.sampleRate = sampleRate;
    waveData.sampleSize = 16;
    waveData.channels = 1;
    waveData.data = samples;

    Sound sound = LoadSoundFromWave(waveData);

    delete[] samples;

    return sound;
}

void ChessGame::LoadGeneratedSounds() {
    if (!audioReady) return;

    clickSound = CreateTone(520.0f, 0.07f, 0.35f);
    clickLoaded = true;

    moveSound = CreateTone(760.0f, 0.08f, 0.35f);
    moveLoaded = true;

    captureSound = CreateTone(310.0f, 0.13f, 0.38f);
    captureLoaded = true;

    checkSound = CreateTone(980.0f, 0.18f, 0.40f);
    checkLoaded = true;

    winSound = CreateTone(1200.0f, 0.45f, 0.42f);
    winLoaded = true;

    errorSound = CreateTone(180.0f, 0.14f, 0.35f);
    errorLoaded = true;
}

void ChessGame::UnloadGeneratedSounds() {
    if (!audioReady) return;

    if (clickLoaded) UnloadSound(clickSound);
    if (moveLoaded) UnloadSound(moveSound);
    if (captureLoaded) UnloadSound(captureSound);
    if (checkLoaded) UnloadSound(checkSound);
    if (winLoaded) UnloadSound(winSound);
    if (errorLoaded) UnloadSound(errorSound);

    clickLoaded = false;
    moveLoaded = false;
    captureLoaded = false;
    checkLoaded = false;
    winLoaded = false;
    errorLoaded = false;
}

void ChessGame::PlaySfx(Sound sound, bool loaded) {
    if (!soundOn || !audioReady || !loaded) return;
    PlaySound(sound);
}

ChessGame::Piece ChessGame::EmptyPiece() {
    return {NONE, NO_SIDE};
}

ChessGame::Side ChessGame::Enemy(Side s) {
    if (s == WHITE_SIDE) return BLACK_SIDE;
    if (s == BLACK_SIDE) return WHITE_SIDE;
    return NO_SIDE;
}

bool ChessGame::Inside(int x, int y) {
    return x >= 0 && x < N && y >= 0 && y < N;
}

bool ChessGame::EmptyAt(int x, int y) {
    return Inside(x, y) && board[y][x].type == NONE;
}

bool ChessGame::EnemyAt(int x, int y, Side s) {
    return Inside(x, y) && board[y][x].side == Enemy(s);
}

void ChessGame::Reset() {
    screen = MENU;
    mode = PVP;
    turn = WHITE_SIDE;
    selected = false;
    sx = sy = -1;
    selectedMoves.clear();

    epX = -1;
    epY = -1;

    whiteTime = 300.0f;
    blackTime = 300.0f;
    aiDelay = 0.0f;

    animationTimer = 0.0f;
    resultDelayTimer = 0.0f;
    cameraShake = 0.0f;

    lastFx = lastFy = lastTx = lastTy = -1;

    status = "Select mode and start the game";
    wantsExit = false;

    rights = Rights();
    particles.clear();

    InitBoard();
}

void ChessGame::Start(Mode m) {
    mode = m;
    screen = GAME;
    turn = WHITE_SIDE;
    selected = false;
    selectedMoves.clear();

    epX = -1;
    epY = -1;

    whiteTime = 300.0f;
    blackTime = 300.0f;
    aiDelay = 0.0f;

    resultDelayTimer = 0.0f;
    cameraShake = 0.0f;

    lastFx = lastFy = lastTx = lastTy = -1;

    rights = Rights();
    particles.clear();

    InitBoard();
    UpdateStatus();
}

void ChessGame::InitBoard() {
    for (int y = 0; y < N; y++) {
        for (int x = 0; x < N; x++) {
            board[y][x] = EmptyPiece();
        }
    }

    PieceType backRank[8] = {
        ROOK, KNIGHT, BISHOP, QUEEN, KING, BISHOP, KNIGHT, ROOK
    };

    for (int x = 0; x < N; x++) {
        board[0][x] = {backRank[x], BLACK_SIDE};
        board[1][x] = {PAWN, BLACK_SIDE};

        board[6][x] = {PAWN, WHITE_SIDE};
        board[7][x] = {backRank[x], WHITE_SIDE};
    }
}

std::pair<int, int> ChessGame::KingPos(Side s) {
    for (int y = 0; y < N; y++) {
        for (int x = 0; x < N; x++) {
            if (board[y][x].type == KING && board[y][x].side == s) {
                return {x, y};
            }
        }
    }

    return {-1, -1};
}

bool ChessGame::Attacked(int tx, int ty, Side by) {
    int pawnDir = by == WHITE_SIDE ? -1 : 1;
    int py = ty - pawnDir;

    if (Inside(tx - 1, py) && board[py][tx - 1].type == PAWN && board[py][tx - 1].side == by) return true;
    if (Inside(tx + 1, py) && board[py][tx + 1].type == PAWN && board[py][tx + 1].side == by) return true;

    int knightMoves[8][2] = {
        {1, 2}, {2, 1}, {-1, 2}, {-2, 1},
        {1, -2}, {2, -1}, {-1, -2}, {-2, -1}
    };

    for (auto& k : knightMoves) {
        int x = tx + k[0];
        int y = ty + k[1];

        if (Inside(x, y) && board[y][x].type == KNIGHT && board[y][x].side == by) {
            return true;
        }
    }

    std::vector<std::pair<int, int>> rookDirs = {
        {1, 0}, {-1, 0}, {0, 1}, {0, -1}
    };

    for (auto d : rookDirs) {
        int x = tx + d.first;
        int y = ty + d.second;

        while (Inside(x, y)) {
            if (board[y][x].type != NONE) {
                if (board[y][x].side == by &&
                    (board[y][x].type == ROOK || board[y][x].type == QUEEN)) {
                    return true;
                }

                break;
            }

            x += d.first;
            y += d.second;
        }
    }

    std::vector<std::pair<int, int>> bishopDirs = {
        {1, 1}, {-1, 1}, {1, -1}, {-1, -1}
    };

    for (auto d : bishopDirs) {
        int x = tx + d.first;
        int y = ty + d.second;

        while (Inside(x, y)) {
            if (board[y][x].type != NONE) {
                if (board[y][x].side == by &&
                    (board[y][x].type == BISHOP || board[y][x].type == QUEEN)) {
                    return true;
                }

                break;
            }

            x += d.first;
            y += d.second;
        }
    }

    for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
            if (dx == 0 && dy == 0) continue;

            int x = tx + dx;
            int y = ty + dy;

            if (Inside(x, y) && board[y][x].type == KING && board[y][x].side == by) {
                return true;
            }
        }
    }

    return false;
}

bool ChessGame::InCheck(Side s) {
    std::pair<int, int> kp = KingPos(s);

    if (kp.first == -1) return false;

    return Attacked(kp.first, kp.second, Enemy(s));
}

void ChessGame::AddSlide(std::vector<Move>& ms, int x, int y, Side s, std::vector<std::pair<int, int>> dirs) {
    for (auto d : dirs) {
        int nx = x + d.first;
        int ny = y + d.second;

        while (Inside(nx, ny)) {
            if (EmptyAt(nx, ny)) {
                ms.push_back({x, y, nx, ny, NONE, false, false});
            }
            else {
                if (EnemyAt(nx, ny, s)) {
                    ms.push_back({x, y, nx, ny, NONE, false, false});
                }

                break;
            }

            nx += d.first;
            ny += d.second;
        }
    }
}

std::vector<ChessGame::Move> ChessGame::Pseudo(Side s) {
    std::vector<Move> ms;

    for (int y = 0; y < N; y++) {
        for (int x = 0; x < N; x++) {
            Piece p = board[y][x];

            if (p.side != s) continue;

            if (p.type == PAWN) {
                int dir = s == WHITE_SIDE ? -1 : 1;
                int startRow = s == WHITE_SIDE ? 6 : 1;
                int promoRow = s == WHITE_SIDE ? 0 : 7;

                int ny = y + dir;

                if (Inside(x, ny) && EmptyAt(x, ny)) {
                    if (ny == promoRow) ms.push_back({x, y, x, ny, QUEEN, false, false});
                    else ms.push_back({x, y, x, ny, NONE, false, false});

                    int ny2 = y + dir * 2;
                    if (y == startRow && EmptyAt(x, ny2)) {
                        ms.push_back({x, y, x, ny2, NONE, false, false});
                    }
                }

                for (int dx : {-1, 1}) {
                    int nx = x + dx;

                    if (Inside(nx, ny) && EnemyAt(nx, ny, s)) {
                        if (ny == promoRow) ms.push_back({x, y, nx, ny, QUEEN, false, false});
                        else ms.push_back({x, y, nx, ny, NONE, false, false});
                    }

                    if (nx == epX && ny == epY) {
                        ms.push_back({x, y, nx, ny, NONE, false, true});
                    }
                }
            }
            else if (p.type == KNIGHT) {
                int km[8][2] = {
                    {1, 2}, {2, 1}, {-1, 2}, {-2, 1},
                    {1, -2}, {2, -1}, {-1, -2}, {-2, -1}
                };

                for (auto& k : km) {
                    int nx = x + k[0];
                    int ny = y + k[1];

                    if (!Inside(nx, ny)) continue;

                    if (EmptyAt(nx, ny) || EnemyAt(nx, ny, s)) {
                        ms.push_back({x, y, nx, ny, NONE, false, false});
                    }
                }
            }
            else if (p.type == BISHOP) {
                AddSlide(ms, x, y, s, {{1, 1}, {-1, 1}, {1, -1}, {-1, -1}});
            }
            else if (p.type == ROOK) {
                AddSlide(ms, x, y, s, {{1, 0}, {-1, 0}, {0, 1}, {0, -1}});
            }
            else if (p.type == QUEEN) {
                AddSlide(ms, x, y, s, {
                    {1, 0}, {-1, 0}, {0, 1}, {0, -1},
                    {1, 1}, {-1, 1}, {1, -1}, {-1, -1}
                });
            }
            else if (p.type == KING) {
                for (int dy = -1; dy <= 1; dy++) {
                    for (int dx = -1; dx <= 1; dx++) {
                        if (dx == 0 && dy == 0) continue;

                        int nx = x + dx;
                        int ny = y + dy;

                        if (!Inside(nx, ny)) continue;

                        if (EmptyAt(nx, ny) || EnemyAt(nx, ny, s)) {
                            ms.push_back({x, y, nx, ny, NONE, false, false});
                        }
                    }
                }

                if (s == WHITE_SIDE && y == 7 && x == 4 && !InCheck(WHITE_SIDE)) {
                    if (rights.wk && EmptyAt(5, 7) && EmptyAt(6, 7) &&
                        !Attacked(5, 7, BLACK_SIDE) && !Attacked(6, 7, BLACK_SIDE)) {
                        ms.push_back({4, 7, 6, 7, NONE, true, false});
                    }

                    if (rights.wq && EmptyAt(3, 7) && EmptyAt(2, 7) && EmptyAt(1, 7) &&
                        !Attacked(3, 7, BLACK_SIDE) && !Attacked(2, 7, BLACK_SIDE)) {
                        ms.push_back({4, 7, 2, 7, NONE, true, false});
                    }
                }

                if (s == BLACK_SIDE && y == 0 && x == 4 && !InCheck(BLACK_SIDE)) {
                    if (rights.bk && EmptyAt(5, 0) && EmptyAt(6, 0) &&
                        !Attacked(5, 0, WHITE_SIDE) && !Attacked(6, 0, WHITE_SIDE)) {
                        ms.push_back({4, 0, 6, 0, NONE, true, false});
                    }

                    if (rights.bq && EmptyAt(3, 0) && EmptyAt(2, 0) && EmptyAt(1, 0) &&
                        !Attacked(3, 0, WHITE_SIDE) && !Attacked(2, 0, WHITE_SIDE)) {
                        ms.push_back({4, 0, 2, 0, NONE, true, false});
                    }
                }
            }
        }
    }

    return ms;
}

std::vector<ChessGame::Move> ChessGame::Legal(Side s) {
    std::vector<Move> result;
    std::vector<Move> all = Pseudo(s);

    for (Move m : all) {
        ChessGame temp(*this);
        temp.ApplyNoTurn(m);

        if (!temp.InCheck(s)) {
            result.push_back(m);
        }
    }

    return result;
}

std::vector<ChessGame::Move> ChessGame::LegalForPiece(int x, int y) {
    std::vector<Move> all = Legal(turn);
    std::vector<Move> result;

    for (Move m : all) {
        if (m.fx == x && m.fy == y) {
            result.push_back(m);
        }
    }

    return result;
}

void ChessGame::ApplyNoTurn(const Move& m) {
    Piece moving = board[m.fy][m.fx];

    board[m.fy][m.fx] = EmptyPiece();

    if (m.enPassant) {
        int capY = moving.side == WHITE_SIDE ? m.ty + 1 : m.ty - 1;
        board[capY][m.tx] = EmptyPiece();
    }

    if (m.castle) {
        if (m.tx == 6) {
            board[m.ty][5] = board[m.ty][7];
            board[m.ty][7] = EmptyPiece();
        }
        else if (m.tx == 2) {
            board[m.ty][3] = board[m.ty][0];
            board[m.ty][0] = EmptyPiece();
        }
    }

    if (m.promo != NONE) {
        moving.type = m.promo;
    }

    board[m.ty][m.tx] = moving;

    if (moving.type == KING) {
        if (moving.side == WHITE_SIDE) {
            rights.wk = false;
            rights.wq = false;
        }
        else {
            rights.bk = false;
            rights.bq = false;
        }
    }

    if (moving.type == ROOK) {
        if (m.fx == 0 && m.fy == 7) rights.wq = false;
        if (m.fx == 7 && m.fy == 7) rights.wk = false;
        if (m.fx == 0 && m.fy == 0) rights.bq = false;
        if (m.fx == 7 && m.fy == 0) rights.bk = false;
    }

    if (m.tx == 0 && m.ty == 7) rights.wq = false;
    if (m.tx == 7 && m.ty == 7) rights.wk = false;
    if (m.tx == 0 && m.ty == 0) rights.bq = false;
    if (m.tx == 7 && m.ty == 0) rights.bk = false;

    epX = -1;
    epY = -1;

    if (moving.type == PAWN && abs(m.ty - m.fy) == 2) {
        epX = m.fx;
        epY = (m.fy + m.ty) / 2;
    }
}

void ChessGame::ApplyMove(const Move& m) {
    bool wasCapture = board[m.ty][m.tx].type != NONE || m.enPassant;

    ApplyNoTurn(m);

    lastFx = m.fx;
    lastFy = m.fy;
    lastTx = m.tx;
    lastTy = m.ty;

    Vector2 p = {
        (float)(BX + m.tx * TILE + TILE / 2),
        (float)(BY + m.ty * TILE + TILE / 2)
    };

    if (wasCapture) {
        SpawnParticles(p, danger, 35);
        PlaySfx(captureSound, captureLoaded);
    }
    else {
        SpawnParticles(p, primary, 12);
        PlaySfx(moveSound, moveLoaded);
    }

    turn = Enemy(turn);
    selected = false;
    selectedMoves.clear();
    aiDelay = 0.0f;

    UpdateStatus();

    if (InCheck(turn)) {
        cameraShake = 0.4f;
        SpawnParticles({500, 360}, warning, 40);
        PlaySfx(checkSound, checkLoaded);
    }

    std::vector<Move> legalMoves = Legal(turn);

    if (legalMoves.empty()) {
        screen = OVER;
        resultDelayTimer = 0.0f;

        if (InCheck(turn)) {
            status = turn == WHITE_SIDE ? "Checkmate! Black wins" : "Checkmate! White wins";
        }
        else {
            status = "Stalemate! Match draw";
        }

        SpawnParticles({500, 360}, success, 100);
        PlaySfx(winSound, winLoaded);
    }
}

int ChessGame::Value(PieceType t) {
    if (t == PAWN) return 100;
    if (t == KNIGHT) return 320;
    if (t == BISHOP) return 330;
    if (t == ROOK) return 500;
    if (t == QUEEN) return 900;
    if (t == KING) return 20000;
    return 0;
}

int ChessGame::Evaluate() {
    int score = 0;

    for (int y = 0; y < N; y++) {
        for (int x = 0; x < N; x++) {
            Piece p = board[y][x];

            if (p.type == NONE) continue;

            int v = Value(p.type);

            if (p.side == WHITE_SIDE) score += v;
            else score -= v;
        }
    }

    return score;
}

int ChessGame::MiniMax(int depth, int alpha, int beta, Side sideToMove) {
    std::vector<Move> moves = Legal(sideToMove);

    if (depth == 0 || moves.empty()) {
        if (moves.empty() && InCheck(sideToMove)) {
            return sideToMove == WHITE_SIDE ? -30000 : 30000;
        }

        return Evaluate();
    }

    if (sideToMove == WHITE_SIDE) {
        int best = -100000;

        for (Move m : moves) {
            ChessGame temp(*this);
            temp.ApplyNoTurn(m);

            int score = temp.MiniMax(depth - 1, alpha, beta, BLACK_SIDE);

            best = std::max(best, score);
            alpha = std::max(alpha, score);

            if (beta <= alpha) break;
        }

        return best;
    }
    else {
        int best = 100000;

        for (Move m : moves) {
            ChessGame temp(*this);
            temp.ApplyNoTurn(m);

            int score = temp.MiniMax(depth - 1, alpha, beta, WHITE_SIDE);

            best = std::min(best, score);
            beta = std::min(beta, score);

            if (beta <= alpha) break;
        }

        return best;
    }
}

ChessGame::Move ChessGame::BestAI() {
    std::vector<Move> moves = Legal(BLACK_SIDE);

    if (moves.empty()) {
        return {0, 0, 0, 0, NONE, false, false};
    }

    if (difficulty == EASY) {
        return moves[GetRandomValue(0, (int)moves.size() - 1)];
    }

    if (difficulty == NORMAL && GetRandomValue(0, 100) < 35) {
        return moves[GetRandomValue(0, (int)moves.size() - 1)];
    }

    int depth = difficulty == HARD ? 3 : 2;

    int bestScore = 100000;
    Move bestMove = moves[0];

    for (Move m : moves) {
        ChessGame temp(*this);
        temp.ApplyNoTurn(m);

        int score = temp.MiniMax(depth - 1, -100000, 100000, WHITE_SIDE);

        if (score < bestScore) {
            bestScore = score;
            bestMove = m;
        }
    }

    return bestMove;
}

void ChessGame::UpdateStatus() {
    if (screen == OVER) return;

    std::vector<Move> legalMoves = Legal(turn);

    if (InCheck(turn)) {
        status = turn == WHITE_SIDE ? "White king is in check!" : "Black king is in check!";
    }
    else {
        status = turn == WHITE_SIDE ? "White to move" : "Black to move";
    }

    if (legalMoves.empty()) {
        screen = OVER;
        resultDelayTimer = 0.0f;

        if (InCheck(turn)) {
            status = turn == WHITE_SIDE ? "Checkmate! Black wins" : "Checkmate! White wins";
        }
        else {
            status = "Stalemate! Match draw";
        }
    }
}

void ChessGame::Update() {
    float dt = GetFrameTime();

    animationTimer += dt;
    UpdateParticles();

    if (cameraShake > 0.0f) {
        cameraShake -= dt * 8.0f;
        if (cameraShake < 0.0f) cameraShake = 0.0f;
    }

    if (screen == MENU) {
        UpdateMenu();
    }
    else if (screen == GAME) {
        UpdateGame();
    }
    else if (screen == OVER) {
        resultDelayTimer += dt;

        if (resultDelayTimer >= autoReturnDelay) {
            screen = MENU;
            selected = false;
            selectedMoves.clear();
            resultDelayTimer = 0.0f;
        }
    }
}

void ChessGame::UpdateMenu() {
    Rectangle pvpBtn = {305, 300, 180, 45};
    Rectangle pvcBtn = {515, 300, 180, 45};

    Rectangle easyBtn = {305, 395, 120, 40};
    Rectangle normalBtn = {440, 395, 120, 40};
    Rectangle hardBtn = {575, 395, 120, 40};

    Rectangle soundBtn = {380, 475, 240, 42};
    Rectangle exitBtn = {410, 535, 180, 42};

    if (ButtonClicked(pvpBtn)) {
        PlaySfx(clickSound, clickLoaded);
        Start(PVP);
    }

    if (ButtonClicked(pvcBtn)) {
        PlaySfx(clickSound, clickLoaded);
        Start(PVC);
    }

    if (ButtonClicked(easyBtn)) {
        difficulty = EASY;
        PlaySfx(clickSound, clickLoaded);
    }

    if (ButtonClicked(normalBtn)) {
        difficulty = NORMAL;
        PlaySfx(clickSound, clickLoaded);
    }

    if (ButtonClicked(hardBtn)) {
        difficulty = HARD;
        PlaySfx(clickSound, clickLoaded);
    }

    if (ButtonClicked(soundBtn)) {
        soundOn = !soundOn;
        PlaySfx(clickSound, clickLoaded);
    }

    if (ButtonClicked(exitBtn)) {
        wantsExit = true;
        PlaySfx(clickSound, clickLoaded);
    }
}

void ChessGame::UpdateGame() {
    float dt = GetFrameTime();

    if (turn == WHITE_SIDE) whiteTime -= dt;
    else blackTime -= dt;

    if (whiteTime <= 0.0f) {
        whiteTime = 0.0f;
        status = "Time over! Black wins";
        screen = OVER;
        resultDelayTimer = 0.0f;
        PlaySfx(winSound, winLoaded);
        return;
    }

    if (blackTime <= 0.0f) {
        blackTime = 0.0f;
        status = "Time over! White wins";
        screen = OVER;
        resultDelayTimer = 0.0f;
        PlaySfx(winSound, winLoaded);
        return;
    }

    Rectangle menuBtn = {675, 630, 120, 40};
    Rectangle resetBtn = {810, 630, 120, 40};
    Rectangle soundBtn = {675, 685, 255, 40};

    if (ButtonClicked(menuBtn)) {
        screen = MENU;
        PlaySfx(clickSound, clickLoaded);
        return;
    }

    if (ButtonClicked(resetBtn)) {
        Start(mode);
        PlaySfx(clickSound, clickLoaded);
        return;
    }

    if (ButtonClicked(soundBtn)) {
        soundOn = !soundOn;
        PlaySfx(clickSound, clickLoaded);
        return;
    }

    if (mode == PVC && turn == BLACK_SIDE) {
        aiDelay += dt;

        if (aiDelay >= 0.55f) {
            Move aiMove = BestAI();
            ApplyMove(aiMove);
        }
        return;
    }

    HandleClick();
}

void ChessGame::HandleClick() {
    if (!IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) return;

    Vector2 mouse = GetMousePosition();

    int x = (int)((mouse.x - BX) / TILE);
    int y = (int)((mouse.y - BY) / TILE);

    if (!Inside(x, y)) return;

    if (selected) {
        for (Move m : selectedMoves) {
            if (m.tx == x && m.ty == y) {
                ApplyMove(m);
                return;
            }
        }
    }

    if (board[y][x].side == turn) {
        selected = true;
        sx = x;
        sy = y;
        selectedMoves = LegalForPiece(x, y);
        PlaySfx(clickSound, clickLoaded);
    }
    else {
        selected = false;
        selectedMoves.clear();
        cameraShake = 0.2f;
        PlaySfx(errorSound, errorLoaded);
    }
}

const char* ChessGame::Symbol(Piece p) {
    if (p.side == WHITE_SIDE) {
        if (p.type == KING) return "♔";
        if (p.type == QUEEN) return "♕";
        if (p.type == ROOK) return "♖";
        if (p.type == BISHOP) return "♗";
        if (p.type == KNIGHT) return "♘";
        if (p.type == PAWN) return "♙";
    }

    if (p.side == BLACK_SIDE) {
        if (p.type == KING) return "♚";
        if (p.type == QUEEN) return "♛";
        if (p.type == ROOK) return "♜";
        if (p.type == BISHOP) return "♝";
        if (p.type == KNIGHT) return "♞";
        if (p.type == PAWN) return "♟";
    }

    return "";
}

const char* ChessGame::Letter(Piece p) {
    if (p.type == KING) return "K";
    if (p.type == QUEEN) return "Q";
    if (p.type == ROOK) return "R";
    if (p.type == BISHOP) return "B";
    if (p.type == KNIGHT) return "N";
    if (p.type == PAWN) return "P";
    return "";
}

std::string ChessGame::TimeStr(float seconds) {
    int s = (int)seconds;
    int m = s / 60;
    int r = s % 60;

    char buffer[16];
    sprintf(buffer, "%02d:%02d", m, r);

    return std::string(buffer);
}

const char* ChessGame::DifficultyText() const {
    if (difficulty == EASY) return "EASY";
    if (difficulty == NORMAL) return "NORMAL";
    return "HARD";
}

bool ChessGame::ButtonClicked(Rectangle rect) const {
    return CheckCollisionPointRec(GetMousePosition(), rect) &&
           IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
}

bool ChessGame::ButtonHovered(Rectangle rect) const {
    return CheckCollisionPointRec(GetMousePosition(), rect);
}

void ChessGame::SpawnParticles(Vector2 pos, Color color, int count) {
    for (int i = 0; i < count; i++) {
        Particle p;

        p.position = pos;
        p.velocity = {
            (float)GetRandomValue(-180, 180),
            (float)GetRandomValue(-180, 180)
        };

        p.radius = (float)GetRandomValue(3, 7);
        p.life = (float)GetRandomValue(35, 90) / 100.0f;
        p.color = color;

        particles.push_back(p);
    }
}

void ChessGame::UpdateParticles() {
    float dt = GetFrameTime();

    for (int i = 0; i < (int)particles.size(); i++) {
        particles[i].position.x += particles[i].velocity.x * dt;
        particles[i].position.y += particles[i].velocity.y * dt;
        particles[i].life -= dt;
    }

    particles.erase(
        std::remove_if(
            particles.begin(),
            particles.end(),
            [](const Particle& p) {
                return p.life <= 0.0f;
            }
        ),
        particles.end()
    );
}

void ChessGame::Draw() {
    float shakeX = 0.0f;
    float shakeY = 0.0f;

    if (cameraShake > 0.0f) {
        shakeX = (float)GetRandomValue(-4, 4) * cameraShake;
        shakeY = (float)GetRandomValue(-3, 3) * cameraShake;
    }

    BeginMode2D({{shakeX, shakeY}, {0, 0}, 0.0f, 1.0f});

    DrawBackground();
    DrawTop();

    if (screen == MENU) {
        DrawMenu();
    }
    else {
        DrawBoard();
        DrawPieces();
        DrawSidePanel();
        DrawButtons();

        if (screen == OVER && resultDelayTimer >= resultPopupDelay) {
            DrawGameOver();
        }
    }

    EndMode2D();
}

void ChessGame::DrawBackground() {
    DrawRectangleGradientV(0, 0, SW, SH, bgTop, bgBottom);

    DrawCircleGradient(150, 120, 190, Fade(primary, 0.14f), Fade(primary, 0.0f));
    DrawCircleGradient(850, 620, 230, Fade(secondary, 0.12f), Fade(secondary, 0.0f));

    for (int i = 0; i < 85; i++) {
        int x = (i * 97) % SW;
        int y = (i * 53) % SH;

        float pulse = 0.12f + 0.08f * sinf(animationTimer * 2.0f + i);
        DrawCircle(x, y, 2, Fade(primary, pulse));
    }

    for (Particle& p : particles) {
        DrawCircleV(p.position, p.radius, Fade(p.color, p.life));
    }
}

void ChessGame::DrawTop() {
    Rectangle top = {70, 25, 860, 82};

    DrawRectangleRounded(top, 0.10f, 16, panel);
    DrawRectangleRoundedLinesEx(top, 0.10f, 16, 2, Fade(primary, 0.35f));

    DrawText("ADVANCED CHESS", 95, 43, 32, text);

    if (screen == MENU) {
        DrawText("Select mode, difficulty and start the game", 95, 76, 17, muted);
    }
    else if (screen == OVER && resultDelayTimer < resultPopupDelay) {
        DrawText("Final board position shown. Result screen loading...", 95, 76, 17, success);
    }
    else {
        DrawText(status.c_str(), 95, 76, 17, InCheck(turn) ? warning : muted);
    }

    DrawText(TextFormat("Mode: %s", mode == PVP ? "PVP" : "PVC"), 680, 43, 19, primary);
    DrawText(TextFormat("AI: %s", DifficultyText()), 680, 73, 17, warning);
}

void ChessGame::DrawMenu() {
    Rectangle box = {250, 170, 500, 430};

    DrawRectangleRounded(box, 0.08f, 16, panel);
    DrawRectangleRoundedLinesEx(box, 0.08f, 16, 3, Fade(primary, 0.45f));

    DrawText("CHESS MENU", 380, 210, 36, text);
    DrawText("Choose your chess mode", 390, 255, 18, muted);

    DrawButton({305, 300, 180, 45}, "PLAYER VS PLAYER", primary, 14);
    DrawButton({515, 300, 180, 45}, "VS COMPUTER", primary, 15);

    DrawText("AI DIFFICULTY", 420, 370, 19, warning);

    DrawButton({305, 395, 120, 40}, difficulty == EASY ? "EASY ✓" : "EASY", primary, 15);
    DrawButton({440, 395, 120, 40}, difficulty == NORMAL ? "NORMAL ✓" : "NORMAL", primary, 15);
    DrawButton({575, 395, 120, 40}, difficulty == HARD ? "HARD ✓" : "HARD", primary, 15);

    DrawToggleButton({380, 475, 240, 42}, "Sound", soundOn);
    DrawButton({410, 535, 180, 42}, "EXIT", danger, 16);
}

void ChessGame::DrawBoard() {
    Rectangle boardBox = {
        (float)BX - 16,
        (float)BY - 16,
        (float)(TILE * N + 32),
        (float)(TILE * N + 32)
    };

    DrawRectangleRounded(boardBox, 0.04f, 12, {255, 255, 255, 245});
    DrawRectangleRoundedLinesEx(boardBox, 0.04f, 12, 3, Fade(primary, 0.45f));

    for (int y = 0; y < N; y++) {
        for (int x = 0; x < N; x++) {
            Rectangle sq = {
                (float)(BX + x * TILE),
                (float)(BY + y * TILE),
                (float)TILE,
                (float)TILE
            };

            Color c = ((x + y) % 2 == 0) ? lightSq : darkSq;

            DrawRectangleRec(sq, c);

            if (x == lastFx && y == lastFy) {
                DrawRectangleRec(sq, Fade(warning, 0.38f));
            }

            if (x == lastTx && y == lastTy) {
                DrawRectangleRec(sq, Fade(success, 0.38f));
            }

            if (selected && x == sx && y == sy) {
                DrawRectangleRec(sq, Fade(primary, 0.42f));
                DrawRectangleLinesEx(sq, 4, primary);
            }

            for (Move m : selectedMoves) {
                if (m.tx == x && m.ty == y) {
                    if (board[y][x].type != NONE || m.enPassant) {
                        DrawCircle(BX + x * TILE + TILE / 2, BY + y * TILE + TILE / 2, 24, Fade(danger, 0.65f));
                        DrawCircleLines(BX + x * TILE + TILE / 2, BY + y * TILE + TILE / 2, 25, danger);
                    }
                    else {
                        DrawCircle(BX + x * TILE + TILE / 2, BY + y * TILE + TILE / 2, 13, Fade(primary, 0.75f));
                        DrawCircleLines(BX + x * TILE + TILE / 2, BY + y * TILE + TILE / 2, 14, WHITE);
                    }
                }
            }
        }
    }

    std::pair<int, int> wk = KingPos(WHITE_SIDE);
    std::pair<int, int> bk = KingPos(BLACK_SIDE);

    if (InCheck(WHITE_SIDE) && wk.first != -1) {
        DrawRectangleLinesEx(
            {(float)(BX + wk.first * TILE), (float)(BY + wk.second * TILE), (float)TILE, (float)TILE},
            5,
            danger
        );
    }

    if (InCheck(BLACK_SIDE) && bk.first != -1) {
        DrawRectangleLinesEx(
            {(float)(BX + bk.first * TILE), (float)(BY + bk.second * TILE), (float)TILE, (float)TILE},
            5,
            danger
        );
    }
}

void ChessGame::DrawPieces() {
    for (int y = 0; y < N; y++) {
        for (int x = 0; x < N; x++) {
            Piece p = board[y][x];
            if (p.type == NONE) continue;

            float cellX = (float)(BX + x * TILE);
            float cellY = (float)(BY + y * TILE);
            float centerX = cellX + TILE / 2.0f;
            float centerY = cellY + TILE / 2.0f;

            if (fontLoaded) {
                const char* sym = Symbol(p);

                float fontSize = 50.0f;
                float spacing = 1.0f;

                Vector2 size = MeasureTextEx(chessFont, sym, fontSize, spacing);
                Vector2 pos = {
                    centerX - size.x / 2.0f,
                    centerY - size.y / 2.0f - 3.0f
                };

                Color fillColor = (p.side == WHITE_SIDE)
                    ? Color{250, 250, 250, 255}
                    : Color{25, 35, 55, 255};

                Color outlineColor = (p.side == WHITE_SIDE)
                    ? Color{35, 45, 70, 220}
                    : Color{245, 248, 255, 160};

                DrawTextEx(chessFont, sym, {pos.x - 1, pos.y}, fontSize, spacing, outlineColor);
                DrawTextEx(chessFont, sym, {pos.x + 1, pos.y}, fontSize, spacing, outlineColor);
                DrawTextEx(chessFont, sym, {pos.x, pos.y - 1}, fontSize, spacing, outlineColor);
                DrawTextEx(chessFont, sym, {pos.x, pos.y + 1}, fontSize, spacing, outlineColor);
                DrawTextEx(chessFont, sym, {pos.x + 2, pos.y + 2}, fontSize, spacing, Fade(BLACK, 0.18f));
                DrawTextEx(chessFont, sym, pos, fontSize, spacing, fillColor);
            }
            else {
                const char* txt = Letter(p);
                int fontSize = 34;
                int tw = MeasureText(txt, fontSize);

                Color fillColor = (p.side == WHITE_SIDE)
                    ? Color{250, 250, 250, 255}
                    : Color{25, 35, 55, 255};

                Color outlineColor = (p.side == WHITE_SIDE)
                    ? Color{35, 45, 70, 220}
                    : Color{245, 248, 255, 160};

                int tx = (int)(centerX - tw / 2);
                int ty = (int)(centerY - fontSize / 2 - 2);

                DrawText(txt, tx - 1, ty, fontSize, outlineColor);
                DrawText(txt, tx + 1, ty, fontSize, outlineColor);
                DrawText(txt, tx, ty - 1, fontSize, outlineColor);
                DrawText(txt, tx, ty + 1, fontSize, outlineColor);
                DrawText(txt, tx, ty, fontSize, fillColor);
            }
        }
    }
}

void ChessGame::DrawSidePanel() {
    Rectangle side = {675, 120, 265, 480};

    DrawRectangleRounded(side, 0.08f, 16, panel);
    DrawRectangleRoundedLinesEx(side, 0.08f, 16, 2, Fade(primary, 0.35f));

    DrawText("GAME INFO", 740, 150, 24, text);

    Rectangle whiteBox = {700, 195, 215, 44};
    Rectangle blackBox = {700, 250, 215, 44};
    Rectangle turnBox = {700, 315, 215, 44};
    Rectangle statusBox = {700, 380, 215, 70};

    DrawRectangleRounded(whiteBox, 0.18f, 10, Fade(primary, 0.08f));
    DrawRectangleRounded(blackBox, 0.18f, 10, Fade(secondary, 0.10f));
    DrawRectangleRounded(turnBox, 0.18f, 10, Fade(warning, 0.10f));
    DrawRectangleRounded(statusBox, 0.12f, 10, Fade(success, 0.08f));

    DrawRectangleRoundedLinesEx(whiteBox, 0.18f, 10, 2, Fade(primary, 0.35f));
    DrawRectangleRoundedLinesEx(blackBox, 0.18f, 10, 2, Fade(secondary, 0.35f));
    DrawRectangleRoundedLinesEx(turnBox, 0.18f, 10, 2, Fade(warning, 0.35f));
    DrawRectangleRoundedLinesEx(statusBox, 0.12f, 10, 2, Fade(success, 0.35f));

    DrawText("WHITE", 715, 208, 18, primary);
    DrawText(TimeStr(whiteTime).c_str(), 825, 208, 18, text);

    DrawText("BLACK", 715, 263, 18, secondary);
    DrawText(TimeStr(blackTime).c_str(), 825, 263, 18, text);

    DrawText("TURN", 715, 328, 18, warning);
    DrawText(turn == WHITE_SIDE ? "WHITE" : "BLACK", 820, 328, 18, turn == WHITE_SIDE ? primary : secondary);

    DrawText("STATUS", 715, 395, 16, success);
    DrawText(status.c_str(), 715, 422, 14, muted);

    DrawText("SPECIAL RULES", 710, 475, 20, warning);
    DrawText("Castling", 710, 510, 16, muted);
    DrawText("En Passant", 710, 535, 16, muted);
    DrawText("Promotion to Queen", 710, 560, 16, muted);
}

void ChessGame::DrawButton(Rectangle rect, const char* label, Color color, int fontSize) {
    bool hovered = ButtonHovered(rect);

    bool isExit =
        TextIsEqual(label, "EXIT") ||
        TextIsEqual(label, "MENU") ||
        TextIsEqual(label, "MAIN MENU");

    Color base = isExit ? danger : buttonBase;
    Color hover = isExit ? Color{240, 80, 90, 255} : buttonHover;
    Color border = isExit ? Color{150, 20, 35, 255} : buttonBorder;
    Color glow = isExit ? Color{255, 120, 130, 255} : buttonGlow;

    Color finalColor = hovered ? hover : base;

    if (hovered) {
        DrawRectangleRounded(
            {rect.x - 5, rect.y - 5, rect.width + 10, rect.height + 10},
            0.25f,
            12,
            Fade(glow, 0.22f)
        );
    }

    DrawRectangleRounded(
        {rect.x + 2, rect.y + 3, rect.width, rect.height},
        0.25f,
        12,
        Fade(BLACK, 0.16f)
    );

    DrawRectangleRounded(rect, 0.25f, 12, finalColor);

    DrawRectangleRounded(
        {rect.x, rect.y, rect.width, rect.height / 2},
        0.25f,
        12,
        Fade(WHITE, hovered ? 0.16f : 0.10f)
    );

    DrawRectangleRoundedLinesEx(rect, 0.25f, 12, 2, border);

    DrawRectangleRoundedLinesEx(
        {rect.x + 3, rect.y + 3, rect.width - 6, rect.height - 6},
        0.22f,
        12,
        1,
        Fade(WHITE, hovered ? 0.48f : 0.30f)
    );

    int tw = MeasureText(label, fontSize);

    DrawText(
        label,
        (int)(rect.x + rect.width / 2 - tw / 2),
        (int)(rect.y + rect.height / 2 - fontSize / 2),
        fontSize,
        buttonText
    );
}

void ChessGame::DrawToggleButton(Rectangle rect, const char* label, bool enabled) {
    DrawButton(
        rect,
        TextFormat("%s: %s", label, enabled ? "ON" : "OFF"),
        enabled ? primary : danger,
        16
    );
}

void ChessGame::DrawButtons() {
    DrawButton({675, 630, 120, 40}, "MENU", danger, 16);
    DrawButton({810, 630, 120, 40}, "RESET", primary, 16);
    DrawToggleButton({675, 685, 255, 40}, "Sound", soundOn);
}

void ChessGame::DrawGameOver() {
    DrawRectangle(0, 0, SW, SH, {255, 255, 255, 195});

    Rectangle box = {250, 225, 500, 330};

    DrawRectangleRounded(box, 0.08f, 16, panel);
    DrawRectangleRoundedLinesEx(box, 0.08f, 16, 3, success);

    DrawText("GAME OVER", 365, 260, 44, success);
    DrawText(status.c_str(), 300, 340, 26, text);

    int remaining = (int)(autoReturnDelay - resultDelayTimer) + 1;
    if (remaining < 0) remaining = 0;

    DrawText(TextFormat("Returning to menu in %d...", remaining), 335, 445, 22, text);
    DrawText("Final board was shown first", 350, 485, 20, muted);
}

bool ChessGame::WantsToExit() const {
    return wantsExit;
}