#include "TicTacToeGame.h"
#include <cmath>
#include <algorithm>

TicTacToeGame::TicTacToeGame() {
    bgTop          = {238, 248, 255, 255};
    bgBottom       = {255, 255, 255, 255};
    panelColor     = {255, 255, 255, 240};

    primaryColor   = {0, 105, 220, 255};
    secondaryColor = {80, 170, 255, 255};

    textColor      = {20, 35, 55, 255};
    mutedText      = {95, 115, 135, 255};

    dangerColor    = {220, 60, 70, 255};
    successColor   = {0, 155, 110, 255};
    warningColor   = {240, 160, 40, 255};

    cellBaseColor  = {247, 252, 255, 255};
    boardLineColor = {0, 105, 220, 255};

    buttonBaseColor   = {0, 105, 220, 255};
    buttonHoverColor  = {25, 135, 245, 255};
    buttonBorderColor = {5, 45, 105, 255};
    buttonGlowColor   = {80, 170, 255, 255};
    buttonTextColor   = {255, 255, 255, 255};

    xScore = 0;
    oScore = 0;
    draws = 0;
    roundNumber = 1;

    state = MENU;
    gameMode = PLAYER_VS_PLAYER;
    difficulty = NORMAL;

    currentPlayer = X;
    winner = NONE;

    drawGame = false;
    wantsExit = false;
    soundOn = true;

    animationTimer = 0.0f;
    entryTimer = 0.0f;
    winAnimationTimer = 0.0f;
    resultDelayTimer = 0.0f;
    resultPopupDelay = 0.70f;
    autoReturnDelay = 5.0f;
    aiTimer = 0.0f;
    cameraShake = 0.0f;

    winStartRow = -1;
    winStartCol = -1;
    winEndRow = -1;
    winEndCol = -1;

    audioReady = false;
    ownsAudio = false;

    clickLoaded = false;
    placeLoaded = false;
    winLoaded = false;
    drawLoaded = false;
    errorLoaded = false;

    if (!IsAudioDeviceReady()) {
        InitAudioDevice();
        ownsAudio = true;
    }

    audioReady = IsAudioDeviceReady();
    LoadGeneratedSounds();

    NewRound();
    state = MENU;
}

TicTacToeGame::~TicTacToeGame() {
    UnloadGeneratedSounds();

    if (ownsAudio && audioReady) {
        CloseAudioDevice();
    }
}

Sound TicTacToeGame::CreateTone(float frequency, float duration, float volume) {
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

void TicTacToeGame::LoadGeneratedSounds() {
    if (!audioReady) return;

    clickSound = CreateTone(520.0f, 0.07f, 0.35f);
    placeSound = CreateTone(760.0f, 0.08f, 0.35f);
    winSound = CreateTone(1200.0f, 0.45f, 0.42f);
    drawSound = CreateTone(350.0f, 0.25f, 0.35f);
    errorSound = CreateTone(180.0f, 0.14f, 0.35f);

    clickLoaded = true;
    placeLoaded = true;
    winLoaded = true;
    drawLoaded = true;
    errorLoaded = true;
}

void TicTacToeGame::UnloadGeneratedSounds() {
    if (!audioReady) return;

    if (clickLoaded) UnloadSound(clickSound);
    if (placeLoaded) UnloadSound(placeSound);
    if (winLoaded) UnloadSound(winSound);
    if (drawLoaded) UnloadSound(drawSound);
    if (errorLoaded) UnloadSound(errorSound);

    clickLoaded = false;
    placeLoaded = false;
    winLoaded = false;
    drawLoaded = false;
    errorLoaded = false;
}

void TicTacToeGame::PlaySfx(Sound sound, bool loaded) {
    if (!soundOn || !audioReady || !loaded) return;
    PlaySound(sound);
}

void TicTacToeGame::Reset() {
    xScore = 0;
    oScore = 0;
    draws = 0;
    roundNumber = 1;
    NewRound();
}

void TicTacToeGame::NewRound() {
    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            board[r][c] = NONE;
        }
    }

    currentPlayer = X;
    winner = NONE;
    drawGame = false;

    aiTimer = 0.0f;
    entryTimer = 0.0f;
    winAnimationTimer = 0.0f;
    resultDelayTimer = 0.0f;
    cameraShake = 0.0f;

    winStartRow = -1;
    winStartCol = -1;
    winEndRow = -1;
    winEndCol = -1;

    particles.clear();
}

void TicTacToeGame::SetDifficulty(Difficulty diff) {
    difficulty = diff;
}

const char* TicTacToeGame::DifficultyText() const {
    if (difficulty == EASY) return "EASY";
    if (difficulty == NORMAL) return "NORMAL";
    return "HARD";
}

const char* TicTacToeGame::ModeText() const {
    if (gameMode == PLAYER_VS_PLAYER) return "PVP MODE";
    return "AI MODE";
}

const char* TicTacToeGame::CurrentTurnText() const {
    if (gameMode == PLAYER_VS_COMPUTER && currentPlayer == O) {
        return "Computer is thinking...";
    }

    if (currentPlayer == X) return "Turn: X";
    return "Turn: O";
}

void TicTacToeGame::Update() {
    float dt = GetFrameTime();

    animationTimer += dt;
    entryTimer += dt;

    if (cameraShake > 0.0f) {
        cameraShake -= dt * 8.0f;

        if (cameraShake < 0.0f) {
            cameraShake = 0.0f;
        }
    }

    UpdateParticles();

    if (state == MENU) {
        HandleMenuInput();
        return;
    }

    if (state == ROUND_OVER) {
        winAnimationTimer += dt;
        resultDelayTimer += dt;

        if (resultDelayTimer >= autoReturnDelay) {
            roundNumber++;
            NewRound();
            state = MENU;
        }

        return;
    }

    HandleGameButtons();

    if (state == PAUSED) {
        return;
    }

    if (state == PLAYING) {
        if (gameMode == PLAYER_VS_COMPUTER && currentPlayer == O) {
            HandleAI();
        }
        else {
            HandleGameInput();
        }
    }
}

void TicTacToeGame::HandleMenuInput() {
    Rectangle startBtn = {365, 285, 270, 46};
    Rectangle pvpBtn = {290, 360, 200, 43};
    Rectangle pvcBtn = {510, 360, 200, 43};

    Rectangle easyBtn = {305, 445, 120, 40};
    Rectangle normalBtn = {440, 445, 120, 40};
    Rectangle hardBtn = {575, 445, 120, 40};

    Rectangle soundBtn = {380, 515, 240, 40};
    Rectangle exitBtn = {410, 570, 180, 40};

    if (ButtonClicked(startBtn)) {
        NewRound();
        state = PLAYING;
        PlaySfx(clickSound, clickLoaded);
    }

    if (ButtonClicked(pvpBtn)) {
        gameMode = PLAYER_VS_PLAYER;
        PlaySfx(clickSound, clickLoaded);
    }

    if (ButtonClicked(pvcBtn)) {
        gameMode = PLAYER_VS_COMPUTER;
        PlaySfx(clickSound, clickLoaded);
    }

    if (ButtonClicked(easyBtn)) {
        SetDifficulty(EASY);
        PlaySfx(clickSound, clickLoaded);
    }

    if (ButtonClicked(normalBtn)) {
        SetDifficulty(NORMAL);
        PlaySfx(clickSound, clickLoaded);
    }

    if (ButtonClicked(hardBtn)) {
        SetDifficulty(HARD);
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

void TicTacToeGame::HandleGameButtons() {
    Rectangle menuBtn = {220, 675, 145, 40};
    Rectangle resetBtn = {380, 675, 145, 40};
    Rectangle pauseBtn = {540, 675, 145, 40};
    Rectangle soundBtn = {700, 675, 180, 40};

    if (ButtonClicked(menuBtn)) {
        state = MENU;
        PlaySfx(clickSound, clickLoaded);
        return;
    }

    if (ButtonClicked(resetBtn)) {
        NewRound();
        state = PLAYING;
        PlaySfx(clickSound, clickLoaded);
        return;
    }

    if (ButtonClicked(pauseBtn)) {
        if (state == PLAYING) {
            state = PAUSED;
        }
        else if (state == PAUSED) {
            state = PLAYING;
        }

        PlaySfx(clickSound, clickLoaded);
        return;
    }

    if (ButtonClicked(soundBtn)) {
        soundOn = !soundOn;
        PlaySfx(clickSound, clickLoaded);
    }
}

void TicTacToeGame::HandleGameInput() {
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        Vector2 mouse = GetMousePosition();

        int col = (int)((mouse.x - BOARD_X) / CELL_SIZE);
        int row = (int)((mouse.y - BOARD_Y) / CELL_SIZE);

        if (row >= 0 && row < BOARD_SIZE && col >= 0 && col < BOARD_SIZE) {
            MakeMove(row, col);
        }
    }
}

void TicTacToeGame::HandleAI() {
    aiTimer += GetFrameTime();

    float delay = 0.55f;

    if (difficulty == EASY) {
        delay = 0.70f;
    }
    else if (difficulty == NORMAL) {
        delay = 0.55f;
    }
    else {
        delay = 0.35f;
    }

    if (aiTimer >= delay) {
        AIMove();
        aiTimer = 0.0f;
    }
}

void TicTacToeGame::MakeMove(int row, int col) {
    if (board[row][col] != NONE) {
        PlaySfx(errorSound, errorLoaded);
        cameraShake = 0.25f;
        return;
    }

    board[row][col] = currentPlayer;
    PlaySfx(placeSound, placeLoaded);

    Vector2 particlePos = {
        (float)(BOARD_X + col * CELL_SIZE + CELL_SIZE / 2),
        (float)(BOARD_Y + row * CELL_SIZE + CELL_SIZE / 2)
    };

    Color particleColor = currentPlayer == X ? primaryColor : secondaryColor;
    SpawnParticles(particlePos, particleColor, 18);

    if (CheckWin(currentPlayer)) {
        winner = currentPlayer;
        state = ROUND_OVER;
        winAnimationTimer = 0.0f;
        resultDelayTimer = 0.0f;
        cameraShake = 0.8f;

        if (winner == X) {
            xScore++;
        }
        else if (winner == O) {
            oScore++;
        }

        Color winColor = winner == X ? primaryColor : secondaryColor;

        SpawnParticles({500, 350}, winColor, 100);
        PlaySfx(winSound, winLoaded);
        return;
    }

    if (CheckDraw()) {
        drawGame = true;
        draws++;
        state = ROUND_OVER;
        winAnimationTimer = 0.0f;
        resultDelayTimer = 0.0f;
        PlaySfx(drawSound, drawLoaded);
        return;
    }

    currentPlayer = currentPlayer == X ? O : X;
}

bool TicTacToeGame::BoardFull() const {
    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            if (board[r][c] == NONE) {
                return false;
            }
        }
    }

    return true;
}

bool TicTacToeGame::HasWin(Player player) const {
    for (int i = 0; i < BOARD_SIZE; i++) {
        if (board[i][0] == player && board[i][1] == player && board[i][2] == player) {
            return true;
        }

        if (board[0][i] == player && board[1][i] == player && board[2][i] == player) {
            return true;
        }
    }

    if (board[0][0] == player && board[1][1] == player && board[2][2] == player) {
        return true;
    }

    if (board[0][2] == player && board[1][1] == player && board[2][0] == player) {
        return true;
    }

    return false;
}

int TicTacToeGame::EvaluateBoard() const {
    if (HasWin(O)) {
        return 10;
    }

    if (HasWin(X)) {
        return -10;
    }

    return 0;
}

int TicTacToeGame::Minimax(bool isMaximizing, int depth) {
    int scoreValue = EvaluateBoard();

    if (scoreValue == 10) {
        return scoreValue - depth;
    }

    if (scoreValue == -10) {
        return scoreValue + depth;
    }

    if (BoardFull()) {
        return 0;
    }

    if (isMaximizing) {
        int best = -1000;

        for (int r = 0; r < BOARD_SIZE; r++) {
            for (int c = 0; c < BOARD_SIZE; c++) {
                if (board[r][c] == NONE) {
                    board[r][c] = O;
                    best = std::max(best, Minimax(false, depth + 1));
                    board[r][c] = NONE;
                }
            }
        }

        return best;
    }

    int best = 1000;

    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            if (board[r][c] == NONE) {
                board[r][c] = X;
                best = std::min(best, Minimax(true, depth + 1));
                board[r][c] = NONE;
            }
        }
    }

    return best;
}

void TicTacToeGame::AIMove() {
    std::vector<Vector2> emptyCells;

    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            if (board[r][c] == NONE) {
                emptyCells.push_back({(float)r, (float)c});
            }
        }
    }

    if (emptyCells.empty()) {
        return;
    }

    int bestRow = -1;
    int bestCol = -1;

    if (difficulty == EASY) {
        int index = GetRandomValue(0, (int)emptyCells.size() - 1);
        bestRow = (int)emptyCells[index].x;
        bestCol = (int)emptyCells[index].y;
    }
    else if (difficulty == NORMAL && GetRandomValue(0, 100) < 40) {
        int index = GetRandomValue(0, (int)emptyCells.size() - 1);
        bestRow = (int)emptyCells[index].x;
        bestCol = (int)emptyCells[index].y;
    }
    else {
        int bestScoreAI = -1000;

        for (int r = 0; r < BOARD_SIZE; r++) {
            for (int c = 0; c < BOARD_SIZE; c++) {
                if (board[r][c] == NONE) {
                    board[r][c] = O;

                    int moveScore = Minimax(false, 0);

                    board[r][c] = NONE;

                    if (moveScore > bestScoreAI) {
                        bestScoreAI = moveScore;
                        bestRow = r;
                        bestCol = c;
                    }
                }
            }
        }
    }

    if (bestRow != -1 && bestCol != -1) {
        MakeMove(bestRow, bestCol);
    }
}

bool TicTacToeGame::CheckWin(Player player) {
    for (int i = 0; i < BOARD_SIZE; i++) {
        if (board[i][0] == player && board[i][1] == player && board[i][2] == player) {
            winStartRow = i;
            winStartCol = 0;
            winEndRow = i;
            winEndCol = 2;
            return true;
        }

        if (board[0][i] == player && board[1][i] == player && board[2][i] == player) {
            winStartRow = 0;
            winStartCol = i;
            winEndRow = 2;
            winEndCol = i;
            return true;
        }
    }

    if (board[0][0] == player && board[1][1] == player && board[2][2] == player) {
        winStartRow = 0;
        winStartCol = 0;
        winEndRow = 2;
        winEndCol = 2;
        return true;
    }

    if (board[0][2] == player && board[1][1] == player && board[2][0] == player) {
        winStartRow = 0;
        winStartCol = 2;
        winEndRow = 2;
        winEndCol = 0;
        return true;
    }

    return false;
}

bool TicTacToeGame::CheckDraw() const {
    if (HasWin(X) || HasWin(O)) {
        return false;
    }

    return BoardFull();
}

void TicTacToeGame::SpawnParticles(Vector2 position, Color color, int count) {
    for (int i = 0; i < count; i++) {
        Particle p;

        p.position = position;
        p.velocity = {
            (float)GetRandomValue(-160, 160),
            (float)GetRandomValue(-170, 160)
        };

        p.radius = (float)GetRandomValue(3, 7);
        p.life = (float)GetRandomValue(35, 95) / 100.0f;
        p.color = color;

        particles.push_back(p);
    }
}

void TicTacToeGame::UpdateParticles() {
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

bool TicTacToeGame::ButtonClicked(Rectangle rect) const {
    return CheckCollisionPointRec(GetMousePosition(), rect) &&
           IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
}

bool TicTacToeGame::ButtonHovered(Rectangle rect) const {
    return CheckCollisionPointRec(GetMousePosition(), rect);
}

void TicTacToeGame::Draw() {
    float shakeX = 0.0f;
    float shakeY = 0.0f;

    if (cameraShake > 0.0f) {
        shakeX = (float)GetRandomValue(-4, 4) * cameraShake;
        shakeY = (float)GetRandomValue(-3, 3) * cameraShake;
    }

    BeginMode2D({{shakeX, shakeY}, {0, 0}, 0.0f, 1.0f});

    DrawBackground();
    DrawTopPanel();

    if (state == MENU) {
        DrawMenu();
    }
    else {
        DrawBoard();
        DrawMarks();
        DrawWinLine();
        DrawButtons();

        if (state == PAUSED) {
            DrawPauseScreen();
        }

        if (state == ROUND_OVER && resultDelayTimer >= resultPopupDelay) {
            DrawResultScreen();
        }
    }

    EndMode2D();
}

void TicTacToeGame::DrawBackground() {
    DrawRectangleGradientV(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, bgTop, bgBottom);

    DrawCircleGradient(
        140,
        120,
        190,
        Fade(primaryColor, 0.14f),
        Fade(primaryColor, 0.0f)
    );

    DrawCircleGradient(
        860,
        620,
        230,
        Fade(secondaryColor, 0.12f),
        Fade(secondaryColor, 0.0f)
    );

    for (int i = 0; i < 65; i++) {
        int x = (i * 97) % SCREEN_WIDTH;
        int y = (i * 53) % SCREEN_HEIGHT;

        float pulse = 0.12f + 0.08f * sinf(animationTimer * 2.0f + i);

        DrawCircle(x, y, 2, Fade(primaryColor, pulse));
    }

    for (int i = 0; i < (int)particles.size(); i++) {
        DrawCircleV(
            particles[i].position,
            particles[i].radius,
            Fade(particles[i].color, particles[i].life)
        );
    }
}

void TicTacToeGame::DrawScoreCard(Rectangle rect, const char* label, int value, Color color) {
    DrawRectangleRounded(rect, 0.18f, 10, Fade(WHITE, 0.75f));
    DrawRectangleRoundedLinesEx(rect, 0.18f, 10, 2, Fade(color, 0.45f));

    int labelWidth = MeasureText(label, 12);
    int valueWidth = MeasureText(TextFormat("%d", value), 20);

    DrawText(label, (int)(rect.x + rect.width / 2 - labelWidth / 2), (int)rect.y + 6, 12, mutedText);
    DrawText(TextFormat("%d", value), (int)(rect.x + rect.width / 2 - valueWidth / 2), (int)rect.y + 22, 20, color);
}

void TicTacToeGame::DrawTopPanel() {
    Rectangle top = {70, 25, 860, 95};

    DrawRectangleRounded(top, 0.10f, 16, panelColor);
    DrawRectangleRoundedLinesEx(top, 0.10f, 16, 2, Fade(primaryColor, 0.35f));

    DrawText("TIC TAC TOE", 100, 45, 31, textColor);

    if (state == MENU) {
        DrawText("Select mode and start the game", 102, 82, 16, mutedText);
    }
    else if (state == PLAYING) {
        Color turnColor = currentPlayer == X ? primaryColor : secondaryColor;
        DrawText(CurrentTurnText(), 102, 82, 18, turnColor);
    }
    else if (state == PAUSED) {
        DrawText("Game paused", 102, 82, 17, warningColor);
    }
    else {
        if (drawGame) {
            DrawText("Round finished: Draw", 102, 82, 17, mutedText);
        }
        else {
            DrawText("Winning line matched!", 102, 82, 17, successColor);
        }
    }

    DrawScoreCard({485, 43, 82, 50}, "X SCORE", xScore, primaryColor);
    DrawScoreCard({580, 43, 82, 50}, "O SCORE", oScore, secondaryColor);
    DrawScoreCard({675, 43, 82, 50}, "DRAWS", draws, warningColor);

    Rectangle infoBox = {775, 43, 125, 50};
    DrawRectangleRounded(infoBox, 0.18f, 10, Fade(WHITE, 0.75f));
    DrawRectangleRoundedLinesEx(infoBox, 0.18f, 10, 2, Fade(primaryColor, 0.35f));

    int roundWidth = MeasureText(TextFormat("ROUND %d", roundNumber), 14);
    int modeWidth = MeasureText(ModeText(), 13);

    DrawText(TextFormat("ROUND %d", roundNumber), (int)(infoBox.x + infoBox.width / 2 - roundWidth / 2), 52, 14, primaryColor);
    DrawText(ModeText(), (int)(infoBox.x + infoBox.width / 2 - modeWidth / 2), 74, 13, mutedText);
}

void TicTacToeGame::DrawMenu() {
    Rectangle box = {250, 165, 500, 455};

    DrawRectangleRounded(box, 0.08f, 16, panelColor);
    DrawRectangleRoundedLinesEx(box, 0.08f, 16, 3, Fade(primaryColor, 0.45f));

    DrawText("TIC TAC TOE MENU", 320, 205, 34, textColor);
    DrawText("Choose game mode and difficulty", 344, 250, 18, mutedText);

    DrawButton({365, 285, 270, 46}, "START GAME", primaryColor, 17);

    DrawButton(
        {290, 360, 200, 43},
        gameMode == PLAYER_VS_PLAYER ? "PVP SELECTED" : "PVP",
        primaryColor,
        15
    );

    DrawButton(
        {510, 360, 200, 43},
        gameMode == PLAYER_VS_COMPUTER ? "AI SELECTED" : "VS COMPUTER",
        primaryColor,
        15
    );

    DrawText("AI DIFFICULTY", 420, 422, 19, warningColor);

    DrawButton({305, 445, 120, 40}, difficulty == EASY ? "EASY ✓" : "EASY", primaryColor, 15);
    DrawButton({440, 445, 120, 40}, difficulty == NORMAL ? "NORMAL ✓" : "NORMAL", primaryColor, 15);
    DrawButton({575, 445, 120, 40}, difficulty == HARD ? "HARD ✓" : "HARD", primaryColor, 15);

    DrawToggleButton({380, 515, 240, 40}, "Sound", soundOn);
    DrawButton({410, 570, 180, 40}, "EXIT", dangerColor, 16);
}

void TicTacToeGame::DrawBoard() {
    float intro = entryTimer;

    if (intro > 1.0f) {
        intro = 1.0f;
    }

    float offsetY = (1.0f - intro) * 35.0f;
    float alpha = intro;

    Rectangle boardBg = {
        (float)BOARD_X - 20,
        (float)BOARD_Y - 20 + offsetY,
        (float)(CELL_SIZE * 3 + 40),
        (float)(CELL_SIZE * 3 + 40)
    };

    DrawRectangleRounded(boardBg, 0.06f, 16, Fade(panelColor, alpha));
    DrawRectangleRoundedLinesEx(boardBg, 0.06f, 16, 3, Fade(primaryColor, 0.35f * alpha));

    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            Rectangle cell = {
                (float)(BOARD_X + c * CELL_SIZE + 6),
                (float)(BOARD_Y + r * CELL_SIZE + 6 + offsetY),
                (float)CELL_SIZE - 12,
                (float)CELL_SIZE - 12
            };

            DrawRectangleRounded(cell, 0.10f, 10, Fade(cellBaseColor, alpha));
            DrawRectangleRoundedLinesEx(cell, 0.10f, 10, 2, Fade(primaryColor, 0.18f * alpha));
        }
    }

    for (int i = 1; i < BOARD_SIZE; i++) {
        DrawLineEx(
            {(float)BOARD_X, (float)(BOARD_Y + i * CELL_SIZE + offsetY)},
            {(float)(BOARD_X + BOARD_SIZE * CELL_SIZE), (float)(BOARD_Y + i * CELL_SIZE + offsetY)},
            5,
            Fade(boardLineColor, 0.45f * alpha)
        );

        DrawLineEx(
            {(float)(BOARD_X + i * CELL_SIZE), (float)BOARD_Y + offsetY},
            {(float)(BOARD_X + i * CELL_SIZE), (float)(BOARD_Y + BOARD_SIZE * CELL_SIZE + offsetY)},
            5,
            Fade(boardLineColor, 0.45f * alpha)
        );
    }

    Vector2 mouse = GetMousePosition();

    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            Rectangle cell = {
                (float)(BOARD_X + c * CELL_SIZE),
                (float)(BOARD_Y + r * CELL_SIZE + offsetY),
                (float)CELL_SIZE,
                (float)CELL_SIZE
            };

            bool canHover =
                board[r][c] == NONE &&
                CheckCollisionPointRec(mouse, cell) &&
                state == PLAYING &&
                !(gameMode == PLAYER_VS_COMPUTER && currentPlayer == O);

            if (canHover) {
                Color hoverColor = currentPlayer == X ? primaryColor : secondaryColor;

                DrawRectangleRounded(
                    {cell.x + 10, cell.y + 10, cell.width - 20, cell.height - 20},
                    0.12f,
                    10,
                    Fade(hoverColor, 0.18f)
                );
            }
        }
    }
}

void TicTacToeGame::DrawXMark(float centerX, float centerY, float size, Color color) {
    DrawLineEx({centerX - size, centerY - size}, {centerX + size, centerY + size}, 15, Fade(color, 0.20f));
    DrawLineEx({centerX + size, centerY - size}, {centerX - size, centerY + size}, 15, Fade(color, 0.20f));

    DrawLineEx({centerX - size, centerY - size}, {centerX + size, centerY + size}, 9, color);
    DrawLineEx({centerX + size, centerY - size}, {centerX - size, centerY + size}, 9, color);

    DrawCircleV({centerX, centerY}, 5, WHITE);
}

void TicTacToeGame::DrawOMark(float centerX, float centerY, float size, Color color) {
    DrawCircleLines((int)centerX, (int)centerY, size + 5, Fade(color, 0.20f));
    DrawCircleLines((int)centerX, (int)centerY, size + 4, Fade(color, 0.20f));

    DrawCircleLines((int)centerX, (int)centerY, size, color);
    DrawCircleLines((int)centerX, (int)centerY, size + 1, color);
    DrawCircleLines((int)centerX, (int)centerY, size + 2, color);
    DrawCircleLines((int)centerX, (int)centerY, size + 3, color);

    DrawCircleV({centerX, centerY}, 5, WHITE);
}

void TicTacToeGame::DrawMarks() {
    float intro = entryTimer;

    if (intro > 1.0f) {
        intro = 1.0f;
    }

    float offsetY = (1.0f - intro) * 35.0f;
    float alpha = intro;

    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            float centerX = BOARD_X + c * CELL_SIZE + CELL_SIZE / 2.0f;
            float centerY = BOARD_Y + r * CELL_SIZE + CELL_SIZE / 2.0f + offsetY;

            if (board[r][c] == X) {
                DrawXMark(centerX, centerY, 36, Fade(primaryColor, alpha));
            }
            else if (board[r][c] == O) {
                DrawOMark(centerX, centerY, 38, Fade(secondaryColor, alpha));
            }
        }
    }
}

void TicTacToeGame::DrawWinLine() {
    if (winner == NONE || winStartRow == -1) {
        return;
    }

    float progress = winAnimationTimer * 2.0f;

    if (progress > 1.0f) {
        progress = 1.0f;
    }

    Vector2 start = {
        (float)(BOARD_X + winStartCol * CELL_SIZE + CELL_SIZE / 2),
        (float)(BOARD_Y + winStartRow * CELL_SIZE + CELL_SIZE / 2)
    };

    Vector2 end = {
        (float)(BOARD_X + winEndCol * CELL_SIZE + CELL_SIZE / 2),
        (float)(BOARD_Y + winEndRow * CELL_SIZE + CELL_SIZE / 2)
    };

    Vector2 currentEnd = {
        start.x + (end.x - start.x) * progress,
        start.y + (end.y - start.y) * progress
    };

    Color lineColor = winner == X ? primaryColor : secondaryColor;

    DrawLineEx(start, currentEnd, 20, Fade(lineColor, 0.22f));
    DrawLineEx(start, currentEnd, 10, lineColor);
    DrawCircleV(start, 10, WHITE);
    DrawCircleV(currentEnd, 10, WHITE);
}

void TicTacToeGame::DrawButton(Rectangle rect, const char* text, Color accentColor, int fontSize) {
    bool hovered = ButtonHovered(rect);
    bool isExit = TextIsEqual(text, "EXIT");

    Color base = buttonBaseColor;
    Color hover = buttonHoverColor;
    Color border = buttonBorderColor;
    Color glow = buttonGlowColor;

    if (isExit) {
        base = dangerColor;
        hover = {240, 80, 90, 255};
        border = {150, 20, 35, 255};
        glow = {255, 120, 130, 255};
    }

    Color finalBase = hovered ? hover : base;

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

    DrawRectangleRounded(rect, 0.25f, 12, finalBase);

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

    int textWidth = MeasureText(text, fontSize);

    DrawText(
        text,
        (int)(rect.x + rect.width / 2 - textWidth / 2),
        (int)(rect.y + rect.height / 2 - fontSize / 2),
        fontSize,
        buttonTextColor
    );
}

void TicTacToeGame::DrawToggleButton(Rectangle rect, const char* text, bool enabled) {
    DrawButton(
        rect,
        TextFormat("%s: %s", text, enabled ? "ON" : "OFF"),
        primaryColor,
        16
    );
}

void TicTacToeGame::DrawButtons() {
    DrawButton({220, 675, 145, 40}, "MENU", primaryColor, 16);
    DrawButton({380, 675, 145, 40}, "RESET", primaryColor, 16);
    DrawButton({540, 675, 145, 40}, state == PAUSED ? "RESUME" : "PAUSE", primaryColor, 16);
    DrawToggleButton({700, 675, 180, 40}, "Sound", soundOn);
}

void TicTacToeGame::DrawPauseScreen() {
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, {255, 255, 255, 185});

    Rectangle box = {315, 260, 370, 190};

    DrawRectangleRounded(box, 0.08f, 16, panelColor);
    DrawRectangleRoundedLinesEx(box, 0.08f, 16, 3, warningColor);

    DrawText("PAUSED", 410, 295, 42, warningColor);
    DrawText("Click RESUME to continue", 365, 365, 22, textColor);
}

void TicTacToeGame::DrawResultScreen() {
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, {255, 255, 255, 195});

    Rectangle box = {250, 225, 500, 330};

    DrawRectangleRounded(box, 0.08f, 16, panelColor);

    if (drawGame) {
        DrawRectangleRoundedLinesEx(box, 0.08f, 16, 3, mutedText);
        DrawText("MATCH DRAW!", 330, 260, 44, mutedText);
    }
    else if (winner == X) {
        DrawRectangleRoundedLinesEx(box, 0.08f, 16, 3, primaryColor);
        DrawText("PLAYER X WINS!", 300, 260, 44, primaryColor);
    }
    else if (winner == O) {
        DrawRectangleRoundedLinesEx(box, 0.08f, 16, 3, secondaryColor);

        if (gameMode == PLAYER_VS_COMPUTER) {
            DrawText("COMPUTER WINS!", 300, 260, 44, secondaryColor);
        }
        else {
            DrawText("PLAYER O WINS!", 300, 260, 44, secondaryColor);
        }
    }

    DrawText(TextFormat("X Score: %d", xScore), 365, 345, 24, primaryColor);
    DrawText(TextFormat("O Score: %d", oScore), 365, 375, 24, secondaryColor);
    DrawText(TextFormat("Draws: %d", draws), 365, 405, 24, mutedText);

    int remaining = (int)(autoReturnDelay - resultDelayTimer) + 1;

    if (remaining < 0) {
        remaining = 0;
    }

    DrawText(TextFormat("Returning to menu in %d...", remaining), 335, 475, 22, textColor);
    DrawText("Please wait...", 425, 505, 22, mutedText);
}

bool TicTacToeGame::WantsToExit() const {
    return wantsExit;
}