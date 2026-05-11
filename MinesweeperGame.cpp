#include "MinesweeperGame.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <cstdio>

MinesweeperGame::MinesweeperGame() {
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

    cellHidden = {218, 238, 255, 255};
    cellRevealed = {248, 252, 255, 255};
    cellHover = {190, 225, 255, 255};
    cellBorder = {80, 170, 255, 255};
    selectedCell = {80, 170, 255, 255};

    buttonBase = {0, 105, 220, 255};
    buttonHover = {25, 135, 245, 255};
    buttonBorder = {5, 45, 105, 255};
    buttonGlow = {80, 170, 255, 255};
    buttonText = {255, 255, 255, 255};

    srand((unsigned int)time(nullptr));

    audioReady = false;
    ownsAudio = false;

    clickLoaded = false;
    revealLoaded = false;
    flagLoaded = false;
    boomLoaded = false;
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

    resultPopupDelay = 1.0f;
    autoReturnDelay = 6.0f;

    Reset();
    screen = MENU;
}

MinesweeperGame::MinesweeperGame(const MinesweeperGame& other) {
    screen = other.screen;
    difficulty = other.difficulty;

    rows = other.rows;
    cols = other.cols;
    mines = other.mines;
    flagsLeft = other.flagsLeft;
    revealedCount = other.revealedCount;

    selectedRow = other.selectedRow;
    selectedCol = other.selectedCol;

    firstClick = other.firstClick;
    gameWon = other.gameWon;
    gameLost = other.gameLost;

    timer = other.timer;
    animationTimer = other.animationTimer;
    resultDelayTimer = other.resultDelayTimer;
    resultPopupDelay = other.resultPopupDelay;
    autoReturnDelay = other.autoReturnDelay;
    cameraShake = other.cameraShake;

    soundOn = other.soundOn;
    wantsExit = other.wantsExit;
    status = other.status;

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

    cellHidden = other.cellHidden;
    cellRevealed = other.cellRevealed;
    cellHover = other.cellHover;
    cellBorder = other.cellBorder;
    selectedCell = other.selectedCell;

    buttonBase = other.buttonBase;
    buttonHover = other.buttonHover;
    buttonBorder = other.buttonBorder;
    buttonGlow = other.buttonGlow;
    buttonText = other.buttonText;

    for (int r = 0; r < MAX_ROWS; r++) {
        for (int c = 0; c < MAX_COLS; c++) {
            board[r][c] = other.board[r][c];
        }
    }

    particles = other.particles;

    audioReady = false;
    ownsAudio = false;

    clickLoaded = false;
    revealLoaded = false;
    flagLoaded = false;
    boomLoaded = false;
    winLoaded = false;
    errorLoaded = false;
}

MinesweeperGame::~MinesweeperGame() {
    UnloadGeneratedSounds();

    if (ownsAudio && audioReady) {
        CloseAudioDevice();
    }
}

Sound MinesweeperGame::CreateTone(float frequency, float duration, float volume) {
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

        if (envelope < 0.0f) envelope = 0.0f;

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

void MinesweeperGame::LoadGeneratedSounds() {
    if (!audioReady) return;

    clickSound = CreateTone(520.0f, 0.07f, 0.35f);
    revealSound = CreateTone(760.0f, 0.08f, 0.35f);
    flagSound = CreateTone(980.0f, 0.09f, 0.34f);
    boomSound = CreateTone(130.0f, 0.25f, 0.45f);
    winSound = CreateTone(1200.0f, 0.45f, 0.42f);
    errorSound = CreateTone(180.0f, 0.14f, 0.35f);

    clickLoaded = true;
    revealLoaded = true;
    flagLoaded = true;
    boomLoaded = true;
    winLoaded = true;
    errorLoaded = true;
}

void MinesweeperGame::UnloadGeneratedSounds() {
    if (!audioReady) return;

    if (clickLoaded) UnloadSound(clickSound);
    if (revealLoaded) UnloadSound(revealSound);
    if (flagLoaded) UnloadSound(flagSound);
    if (boomLoaded) UnloadSound(boomSound);
    if (winLoaded) UnloadSound(winSound);
    if (errorLoaded) UnloadSound(errorSound);

    clickLoaded = false;
    revealLoaded = false;
    flagLoaded = false;
    boomLoaded = false;
    winLoaded = false;
    errorLoaded = false;
}

void MinesweeperGame::PlaySfx(Sound sound, bool loaded) {
    if (!soundOn || !audioReady || !loaded) return;
    PlaySound(sound);
}

void MinesweeperGame::Reset() {
    screen = MENU;

    rows = 12;
    cols = 12;
    mines = 24;
    flagsLeft = mines;
    revealedCount = 0;

    selectedRow = -1;
    selectedCol = -1;

    firstClick = true;
    gameWon = false;
    gameLost = false;

    timer = 0.0f;
    animationTimer = 0.0f;
    resultDelayTimer = 0.0f;
    cameraShake = 0.0f;

    status = "Select difficulty and start the mine field";
    wantsExit = false;

    particles.clear();

    ClearBoard();
}

void MinesweeperGame::SetDifficultyValues() {
    if (difficulty == EASY) {
        rows = 9;
        cols = 9;
        mines = 10;
    }
    else if (difficulty == NORMAL) {
        rows = 12;
        cols = 12;
        mines = 24;
    }
    else if (difficulty == HARD) {
        rows = 16;
        cols = 16;
        mines = 45;
    }
    else {
        rows = 16;
        cols = 20;
        mines = 70;
    }

    flagsLeft = mines;
}

void MinesweeperGame::ClearBoard() {
    for (int r = 0; r < MAX_ROWS; r++) {
        for (int c = 0; c < MAX_COLS; c++) {
            board[r][c].mine = false;
            board[r][c].revealed = false;
            board[r][c].flagged = false;
            board[r][c].around = 0;
        }
    }
}

void MinesweeperGame::StartGame() {
    SetDifficultyValues();
    ClearBoard();

    flagsLeft = mines;
    revealedCount = 0;

    selectedRow = -1;
    selectedCol = -1;

    firstClick = true;
    gameWon = false;
    gameLost = false;

    timer = 0.0f;
    resultDelayTimer = 0.0f;
    cameraShake = 0.0f;

    status = "Left click reveal, right click flag";
    screen = GAME;
}

bool MinesweeperGame::Inside(int r, int c) const {
    return r >= 0 && r < rows && c >= 0 && c < cols;
}

bool MinesweeperGame::IsSafeZone(int r, int c, int safeRow, int safeCol) const {
    return abs(r - safeRow) <= 1 && abs(c - safeCol) <= 1;
}

void MinesweeperGame::GenerateMines(int safeRow, int safeCol) {
    int placed = 0;

    while (placed < mines) {
        int r = GetRandomValue(0, rows - 1);
        int c = GetRandomValue(0, cols - 1);

        if (board[r][c].mine) continue;
        if (IsSafeZone(r, c, safeRow, safeCol)) continue;

        board[r][c].mine = true;
        placed++;
    }

    CalculateNumbers();
}

void MinesweeperGame::CalculateNumbers() {
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            if (board[r][c].mine) {
                board[r][c].around = -1;
                continue;
            }

            int count = 0;

            for (int dr = -1; dr <= 1; dr++) {
                for (int dc = -1; dc <= 1; dc++) {
                    if (dr == 0 && dc == 0) continue;

                    int nr = r + dr;
                    int nc = c + dc;

                    if (Inside(nr, nc) && board[nr][nc].mine) {
                        count++;
                    }
                }
            }

            board[r][c].around = count;
        }
    }
}

void MinesweeperGame::RevealCell(int r, int c) {
    if (!Inside(r, c)) return;
    if (board[r][c].revealed) return;
    if (board[r][c].flagged) return;
    if (screen != GAME) return;

    if (firstClick) {
        GenerateMines(r, c);
        firstClick = false;
    }

    if (board[r][c].mine) {
        board[r][c].revealed = true;
        gameLost = true;
        screen = OVER;
        resultDelayTimer = 0.0f;
        cameraShake = 0.75f;
        status = "Mine exploded! Game over";

        for (int rr = 0; rr < rows; rr++) {
            for (int cc = 0; cc < cols; cc++) {
                if (board[rr][cc].mine) {
                    board[rr][cc].revealed = true;
                }
            }
        }

        SpawnParticles(
            {
                (float)(BoardStartX() + c * CellSize() + CellSize() / 2),
                (float)(BoardStartY() + r * CellSize() + CellSize() / 2)
            },
            danger,
            90
        );

        PlaySfx(boomSound, boomLoaded);
        return;
    }

    FloodReveal(r, c);

    SpawnParticles(
        {
            (float)(BoardStartX() + c * CellSize() + CellSize() / 2),
            (float)(BoardStartY() + r * CellSize() + CellSize() / 2)
        },
        primary,
        12
    );

    PlaySfx(revealSound, revealLoaded);

    if (CheckWin()) {
        gameWon = true;
        screen = OVER;
        resultDelayTimer = 0.0f;
        status = "Mine field cleared! You win";
        SpawnParticles({500, 360}, success, 120);
        PlaySfx(winSound, winLoaded);
    }
}

void MinesweeperGame::FloodReveal(int r, int c) {
    if (!Inside(r, c)) return;
    if (board[r][c].revealed) return;
    if (board[r][c].flagged) return;
    if (board[r][c].mine) return;

    board[r][c].revealed = true;
    revealedCount++;

    if (board[r][c].around != 0) return;

    for (int dr = -1; dr <= 1; dr++) {
        for (int dc = -1; dc <= 1; dc++) {
            if (dr == 0 && dc == 0) continue;
            FloodReveal(r + dr, c + dc);
        }
    }
}

void MinesweeperGame::ToggleFlag(int r, int c) {
    if (!Inside(r, c)) return;
    if (board[r][c].revealed) return;
    if (screen != GAME) return;

    if (board[r][c].flagged) {
        board[r][c].flagged = false;
        flagsLeft++;
        status = "Flag removed";
    }
    else {
        if (flagsLeft <= 0) {
            status = "No flags left";
            cameraShake = 0.25f;
            PlaySfx(errorSound, errorLoaded);
            return;
        }

        board[r][c].flagged = true;
        flagsLeft--;
        status = "Flag placed";
    }

    selectedRow = r;
    selectedCol = c;

    SpawnParticles(
        {
            (float)(BoardStartX() + c * CellSize() + CellSize() / 2),
            (float)(BoardStartY() + r * CellSize() + CellSize() / 2)
        },
        warning,
        18
    );

    PlaySfx(flagSound, flagLoaded);
}

bool MinesweeperGame::CheckWin() {
    int safeCells = rows * cols - mines;
    return revealedCount >= safeCells;
}

void MinesweeperGame::Update() {
    float dt = GetFrameTime();

    animationTimer += dt;
    UpdateParticles();

    if (cameraShake > 0.0f) {
        cameraShake -= dt * 8.0f;
        if (cameraShake < 0.0f) cameraShake = 0.0f;
    }

    if (IsKeyPressed(KEY_ESCAPE)) {
        if (screen == MENU) {
            wantsExit = true;
        }
        else if (screen == GAME) {
            screen = PAUSED;
            PlaySfx(clickSound, clickLoaded);
        }
        else if (screen == PAUSED) {
            screen = GAME;
            PlaySfx(clickSound, clickLoaded);
        }
    }

    if (screen == MENU) {
        UpdateMenu();
    }
    else if (screen == GAME) {
        if (!gameWon && !gameLost) {
            timer += dt;
        }

        UpdateGame();
    }
    else if (screen == PAUSED) {
        UpdatePaused();
    }
    else if (screen == OVER) {
        UpdateOver();
    }
}

void MinesweeperGame::UpdateMenu() {
    Rectangle startBtn = {370, 265, 260, 44};

    Rectangle easyBtn = {340, 330, 320, 45};
    Rectangle normalBtn = {340, 390, 320, 45};
    Rectangle hardBtn = {340, 450, 320, 45};
    Rectangle extremeBtn = {340, 510, 320, 45};

    Rectangle soundBtn = {385, 582, 230, 40};
    Rectangle exitBtn = {410, 635, 180, 40};

    if (ButtonClicked(startBtn)) {
        PlaySfx(clickSound, clickLoaded);
        StartGame();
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

    if (ButtonClicked(extremeBtn)) {
        difficulty = EXTREME;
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

void MinesweeperGame::UpdateGame() {
    if (IsKeyPressed(KEY_P)) {
        screen = PAUSED;
        PlaySfx(clickSound, clickLoaded);
        return;
    }

    Rectangle menuBtn = {675, 630, 120, 40};
    Rectangle resetBtn = {810, 630, 120, 40};
    Rectangle pauseBtn = {675, 685, 120, 40};
    Rectangle soundBtn = {810, 685, 120, 40};

    if (ButtonClicked(menuBtn)) {
        screen = MENU;
        PlaySfx(clickSound, clickLoaded);
        return;
    }

    if (ButtonClicked(resetBtn)) {
        StartGame();
        PlaySfx(clickSound, clickLoaded);
        return;
    }

    if (ButtonClicked(pauseBtn)) {
        screen = PAUSED;
        PlaySfx(clickSound, clickLoaded);
        return;
    }

    if (ButtonClicked(soundBtn)) {
        soundOn = !soundOn;
        PlaySfx(clickSound, clickLoaded);
        return;
    }

    HandleMouseInput();
}

void MinesweeperGame::UpdatePaused() {
    if (IsKeyPressed(KEY_P)) {
        screen = GAME;
        PlaySfx(clickSound, clickLoaded);
        return;
    }

    Rectangle resumeBtn = {385, 340, 230, 45};
    Rectangle menuBtn = {385, 400, 230, 45};
    Rectangle resetBtn = {385, 460, 230, 45};

    if (ButtonClicked(resumeBtn)) {
        screen = GAME;
        PlaySfx(clickSound, clickLoaded);
    }

    if (ButtonClicked(menuBtn)) {
        screen = MENU;
        PlaySfx(clickSound, clickLoaded);
    }

    if (ButtonClicked(resetBtn)) {
        StartGame();
        PlaySfx(clickSound, clickLoaded);
    }
}

void MinesweeperGame::UpdateOver() {
    resultDelayTimer += GetFrameTime();

    Rectangle replayBtn = {350, 525, 140, 45};
    Rectangle menuBtn = {510, 525, 140, 45};

    if (resultDelayTimer >= resultPopupDelay) {
        if (ButtonClicked(replayBtn)) {
            StartGame();
            PlaySfx(clickSound, clickLoaded);
            return;
        }

        if (ButtonClicked(menuBtn)) {
            screen = MENU;
            PlaySfx(clickSound, clickLoaded);
            return;
        }
    }

    if (resultDelayTimer >= autoReturnDelay) {
        screen = MENU;
        resultDelayTimer = 0.0f;
        selectedRow = -1;
        selectedCol = -1;
    }
}

void MinesweeperGame::HandleMouseInput() {
    Vector2 mouse = GetMousePosition();

    int size = CellSize();
    int startX = BoardStartX();
    int startY = BoardStartY();

    int c = (int)((mouse.x - startX) / size);
    int r = (int)((mouse.y - startY) / size);

    if (!Inside(r, c)) return;

    selectedRow = r;
    selectedCol = c;

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        RevealCell(r, c);
    }

    if (IsMouseButtonPressed(MOUSE_RIGHT_BUTTON)) {
        ToggleFlag(r, c);
    }
}

void MinesweeperGame::Draw() {
    float shakeX = 0.0f;
    float shakeY = 0.0f;

    if (cameraShake > 0.0f) {
        shakeX = (float)GetRandomValue(-4, 4) * cameraShake;
        shakeY = (float)GetRandomValue(-3, 3) * cameraShake;
    }

    BeginMode2D({{shakeX, shakeY}, {0, 0}, 0.0f, 1.0f});

    DrawBackground();
    DrawTopPanel();

    if (screen == MENU) {
        DrawMenu();
    }
    else {
        DrawGrid();
        DrawSidePanel();
        DrawGameButtons();

        if (screen == PAUSED) {
            DrawPauseScreen();
        }

        if (screen == OVER && resultDelayTimer >= resultPopupDelay) {
            DrawGameOver();
        }
    }

    EndMode2D();
}

void MinesweeperGame::DrawBackground() {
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

void MinesweeperGame::DrawTopPanel() {
    Rectangle top = {70, 25, 860, 82};

    DrawRectangleRounded(top, 0.10f, 16, panel);
    DrawRectangleRoundedLinesEx(top, 0.10f, 16, 2, Fade(primary, 0.35f));

    DrawText("MINESWEEPER", 95, 43, 32, text);

    if (screen == MENU) {
        DrawText("Select difficulty and clear the mine field", 95, 76, 17, muted);

        DrawText(TextFormat("Level: %s", DifficultyText()), 705, 50, 19, primary);
        DrawText(soundOn ? "Sound: ON" : "Sound: OFF", 705, 78, 17, muted);
    }
    else if (screen == PAUSED) {
        DrawText("Game paused", 95, 76, 17, warning);
    }
    else if (screen == OVER && resultDelayTimer < resultPopupDelay) {
        DrawText("Final mine field shown. Result screen loading...", 95, 76, 17, success);
    }
    else {
        DrawText(status.c_str(), 95, 76, 17, gameLost ? danger : muted);

        Rectangle timeBox = {570, 42, 95, 52};
        Rectangle mineBox = {675, 42, 95, 52};
        Rectangle flagBox = {780, 42, 95, 52};

        DrawRectangleRounded(timeBox, 0.18f, 10, Fade(WHITE, 0.75f));
        DrawRectangleRounded(mineBox, 0.18f, 10, Fade(WHITE, 0.75f));
        DrawRectangleRounded(flagBox, 0.18f, 10, Fade(WHITE, 0.75f));

        DrawRectangleRoundedLinesEx(timeBox, 0.18f, 10, 2, Fade(warning, 0.45f));
        DrawRectangleRoundedLinesEx(mineBox, 0.18f, 10, 2, Fade(danger, 0.45f));
        DrawRectangleRoundedLinesEx(flagBox, 0.18f, 10, 2, Fade(success, 0.45f));

        DrawText("TIME", 602, 48, 12, muted);
        DrawText(
            TimeStr(timer).c_str(),
            (int)(timeBox.x + timeBox.width / 2 - MeasureText(TimeStr(timer).c_str(), 20) / 2),
            67,
            20,
            warning
        );

        DrawText("MINES", 707, 48, 12, muted);
        DrawText(
            TextFormat("%d", mines),
            (int)(mineBox.x + mineBox.width / 2 - MeasureText(TextFormat("%d", mines), 22) / 2),
            66,
            22,
            danger
        );

        DrawText("FLAGS", 812, 48, 12, muted);
        DrawText(
            TextFormat("%d", flagsLeft),
            (int)(flagBox.x + flagBox.width / 2 - MeasureText(TextFormat("%d", flagsLeft), 22) / 2),
            66,
            22,
            success
        );
    }
}

void MinesweeperGame::DrawMenu() {
    Rectangle box = {250, 145, 500, 555};

    DrawRectangleRounded(box, 0.08f, 16, panel);
    DrawRectangleRoundedLinesEx(box, 0.08f, 16, 3, Fade(primary, 0.45f));

    DrawText("MINESWEEPER MENU", 305, 180, 34, text);
    DrawText("Choose difficulty and avoid hidden mines", 326, 225, 18, muted);

    DrawButton({370, 265, 260, 44}, "START GAME", primary, 17);

    DrawButton({340, 330, 320, 45}, difficulty == EASY ? "EASY MODE ✓" : "EASY MODE", primary, 16);
    DrawButton({340, 390, 320, 45}, difficulty == NORMAL ? "NORMAL MODE ✓" : "NORMAL MODE", primary, 16);
    DrawButton({340, 450, 320, 45}, difficulty == HARD ? "HARD MODE ✓" : "HARD MODE", primary, 16);
    DrawButton({340, 510, 320, 45}, difficulty == EXTREME ? "EXTREME MODE ✓" : "EXTREME MODE", primary, 16);

    DrawToggleButton({385, 582, 230, 40}, "Sound", soundOn);
    DrawButton({410, 635, 180, 40}, "EXIT", danger, 16);
}

void MinesweeperGame::DrawGrid() {
    int size = CellSize();
    int startX = BoardStartX();
    int startY = BoardStartY();

    Rectangle boardBox = {
        (float)startX - 16,
        (float)startY - 16,
        (float)BoardPixelWidth() + 32,
        (float)BoardPixelHeight() + 32
    };

    DrawRectangleRounded(boardBox, 0.04f, 12, {255, 255, 255, 245});
    DrawRectangleRoundedLinesEx(boardBox, 0.04f, 12, 3, Fade(primary, 0.45f));

    Vector2 mouse = GetMousePosition();

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            Rectangle cell = {
                (float)(startX + c * size),
                (float)(startY + r * size),
                (float)size,
                (float)size
            };

            bool hover = CheckCollisionPointRec(mouse, cell);
            Color fill = board[r][c].revealed ? cellRevealed : cellHidden;

            if (hover && screen == GAME && !board[r][c].revealed) {
                fill = cellHover;
            }

            if (selectedRow == r && selectedCol == c && screen == GAME) {
                fill = Fade(selectedCell, board[r][c].revealed ? 0.22f : 0.45f);
            }

            DrawRectangleRounded(cell, 0.12f, 8, fill);
            DrawRectangleRoundedLinesEx(cell, 0.12f, 8, 1, Fade(cellBorder, 0.45f));

            if (!board[r][c].revealed) {
                DrawRectangleRounded(
                    {cell.x + 3, cell.y + 3, cell.width - 6, cell.height / 2},
                    0.12f,
                    8,
                    Fade(WHITE, 0.25f)
                );
            }

            if (board[r][c].revealed && board[r][c].mine) {
                DrawCircle(
                    (int)(cell.x + size / 2),
                    (int)(cell.y + size / 2),
                    size / 4,
                    danger
                );

                DrawCircleLines(
                    (int)(cell.x + size / 2),
                    (int)(cell.y + size / 2),
                    size / 4 + 2,
                    text
                );

                DrawText(
                    "X",
                    (int)(cell.x + size / 2 - MeasureText("X", size / 2) / 2),
                    (int)(cell.y + size / 2 - size / 4),
                    size / 2,
                    WHITE
                );
            }
            else if (board[r][c].revealed && board[r][c].around > 0) {
                const char* numText = TextFormat("%d", board[r][c].around);
                int fontSize = size > 30 ? 24 : 18;
                int tw = MeasureText(numText, fontSize);

                DrawText(
                    numText,
                    (int)(cell.x + size / 2 - tw / 2),
                    (int)(cell.y + size / 2 - fontSize / 2),
                    fontSize,
                    NumberColor(board[r][c].around)
                );
            }
            else if (!board[r][c].revealed && board[r][c].flagged) {
                int poleX = (int)(cell.x + size / 2 - 5);
                int poleY = (int)(cell.y + size / 2 - size / 4);

                DrawRectangle(poleX, poleY, 3, size / 2, text);

                Vector2 p1 = {(float)poleX + 3, (float)poleY};
                Vector2 p2 = {(float)poleX + size / 3, (float)poleY + size / 8};
                Vector2 p3 = {(float)poleX + 3, (float)poleY + size / 4};

                DrawTriangle(p1, p2, p3, warning);
                DrawRectangle(poleX - 5, poleY + size / 2, 14, 3, text);
            }
        }
    }

    for (int r = 0; r <= rows; r++) {
        DrawRectangle(
            startX,
            startY + r * size,
            cols * size,
            r == 0 || r == rows ? 3 : 1,
            r == 0 || r == rows ? text : Fade(primary, 0.30f)
        );
    }

    for (int c = 0; c <= cols; c++) {
        DrawRectangle(
            startX + c * size,
            startY,
            c == 0 || c == cols ? 3 : 1,
            rows * size,
            c == 0 || c == cols ? text : Fade(primary, 0.30f)
        );
    }
}

void MinesweeperGame::DrawSidePanel() {
    Rectangle side = {675, 120, 265, 430};

    DrawRectangleRounded(side, 0.08f, 16, panel);
    DrawRectangleRoundedLinesEx(side, 0.08f, 16, 2, Fade(primary, 0.35f));

    DrawText("GAME INFO", 740, 150, 24, text);

    Rectangle levelBox = {700, 195, 215, 44};
    Rectangle timeBox = {700, 250, 215, 44};
    Rectangle mineBox = {700, 305, 215, 44};
    Rectangle flagBox = {700, 360, 215, 44};
    Rectangle safeBox = {700, 415, 215, 44};

    DrawRectangleRounded(levelBox, 0.18f, 10, Fade(primary, 0.08f));
    DrawRectangleRounded(timeBox, 0.18f, 10, Fade(secondary, 0.10f));
    DrawRectangleRounded(mineBox, 0.18f, 10, Fade(danger, 0.08f));
    DrawRectangleRounded(flagBox, 0.18f, 10, Fade(warning, 0.08f));
    DrawRectangleRounded(safeBox, 0.18f, 10, Fade(success, 0.08f));

    DrawRectangleRoundedLinesEx(levelBox, 0.18f, 10, 2, Fade(primary, 0.35f));
    DrawRectangleRoundedLinesEx(timeBox, 0.18f, 10, 2, Fade(secondary, 0.35f));
    DrawRectangleRoundedLinesEx(mineBox, 0.18f, 10, 2, Fade(danger, 0.35f));
    DrawRectangleRoundedLinesEx(flagBox, 0.18f, 10, 2, Fade(warning, 0.35f));
    DrawRectangleRoundedLinesEx(safeBox, 0.18f, 10, 2, Fade(success, 0.35f));

    DrawText("LEVEL", 715, 208, 18, primary);
    DrawText(DifficultyText(), 805, 208, 18, text);

    DrawText("TIME", 715, 263, 18, secondary);
    DrawText(TimeStr(timer).c_str(), 805, 263, 18, text);

    DrawText("MINES", 715, 318, 18, danger);
    DrawText(TextFormat("%d", mines), 835, 318, 18, text);

    DrawText("FLAGS", 715, 373, 18, warning);
    DrawText(TextFormat("%d", flagsLeft), 835, 373, 18, text);

    DrawText("SAFE", 715, 428, 18, success);
    DrawText(TextFormat("%d/%d", revealedCount, rows * cols - mines), 795, 428, 18, text);

    DrawText("CONTROLS", 710, 490, 19, warning);
    DrawText("Left Click: Reveal", 710, 520, 15, muted);
    DrawText("Right Click: Flag", 710, 545, 15, muted);
    DrawText("P / ESC: Pause", 710, 570, 15, muted);
}

void MinesweeperGame::DrawGameButtons() {
    DrawButton({675, 630, 120, 40}, "MENU", danger, 16);
    DrawButton({810, 630, 120, 40}, "RESET", primary, 16);
    DrawButton({675, 685, 120, 40}, "PAUSE", primary, 16);
    DrawButton({810, 685, 120, 40}, soundOn ? "SOUND ON" : "SOUND OFF", primary, 13);
}

void MinesweeperGame::DrawPauseScreen() {
    DrawRectangle(0, 0, SW, SH, {255, 255, 255, 185});

    Rectangle box = {300, 230, 400, 320};

    DrawRectangleRounded(box, 0.08f, 16, panel);
    DrawRectangleRoundedLinesEx(box, 0.08f, 16, 3, warning);

    DrawText("PAUSED", 405, 270, 44, warning);

    DrawButton({385, 340, 230, 45}, "RESUME", primary, 18);
    DrawButton({385, 400, 230, 45}, "MAIN MENU", danger, 18);
    DrawButton({385, 460, 230, 45}, "RESTART", primary, 18);

    DrawText("Press P or ESC to continue", 365, 520, 18, muted);
}

void MinesweeperGame::DrawGameOver() {
    DrawRectangle(0, 0, SW, SH, {255, 255, 255, 195});

    Rectangle box = {250, 205, 500, 390};

    DrawRectangleRounded(box, 0.08f, 16, panel);

    Color border = gameWon ? success : danger;
    DrawRectangleRoundedLinesEx(box, 0.08f, 16, 3, border);

    DrawText(gameWon ? "FIELD CLEARED" : "MINE EXPLODED", gameWon ? 320 : 300, 245, 42, border);
    DrawText(status.c_str(), 315, 320, 24, text);

    DrawText(TextFormat("Time: %s", TimeStr(timer).c_str()), 385, 375, 22, primary);
    DrawText(TextFormat("Mines: %d", mines), 385, 410, 20, danger);
    DrawText(TextFormat("Safe Cells: %d/%d", revealedCount, rows * cols - mines), 385, 440, 20, success);

    DrawButton({350, 525, 140, 45}, "REPLAY", primary, 18);
    DrawButton({510, 525, 140, 45}, "MENU", danger, 18);
}

void MinesweeperGame::DrawButton(Rectangle rect, const char* label, Color color, int fontSize) {
    bool hovered = ButtonHovered(rect);

    bool isExit =
        TextIsEqual(label, "EXIT") ||
        TextIsEqual(label, "MENU") ||
        TextIsEqual(label, "MAIN MENU");

    Color base = isExit ? danger : buttonBase;
    Color hover = isExit ? Color{240, 80, 90, 255} : buttonHover;
    Color border = isExit ? Color{150, 20, 35, 255} : buttonBorder;
    Color glow = isExit ? Color{255, 120, 130, 255} : buttonGlow;

    if (TextIsEqual(label, "REPLAY") || TextIsEqual(label, "RESTART")) {
        base = primary;
        hover = buttonHover;
        border = buttonBorder;
        glow = buttonGlow;
    }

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

void MinesweeperGame::DrawToggleButton(Rectangle rect, const char* label, bool enabled) {
    DrawButton(
        rect,
        TextFormat("%s: %s", label, enabled ? "ON" : "OFF"),
        enabled ? primary : danger,
        16
    );
}

bool MinesweeperGame::ButtonClicked(Rectangle rect) const {
    return CheckCollisionPointRec(GetMousePosition(), rect) &&
           IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
}

bool MinesweeperGame::ButtonHovered(Rectangle rect) const {
    return CheckCollisionPointRec(GetMousePosition(), rect);
}

int MinesweeperGame::CellSize() const {
    int wSize = GRID_W / cols;
    int hSize = GRID_H / rows;
    int size = wSize < hSize ? wSize : hSize;

    if (size > 48) size = 48;
    if (size < 24) size = 24;

    return size;
}

int MinesweeperGame::BoardPixelWidth() const {
    return cols * CellSize();
}

int MinesweeperGame::BoardPixelHeight() const {
    return rows * CellSize();
}

int MinesweeperGame::BoardStartX() const {
    return GRID_X + (GRID_W - BoardPixelWidth()) / 2;
}

int MinesweeperGame::BoardStartY() const {
    return GRID_Y + (GRID_H - BoardPixelHeight()) / 2;
}

Color MinesweeperGame::NumberColor(int num) const {
    if (num == 1) return primary;
    if (num == 2) return success;
    if (num == 3) return danger;
    if (num == 4) return {70, 60, 180, 255};
    if (num == 5) return {150, 75, 40, 255};
    if (num == 6) return {0, 150, 170, 255};
    if (num == 7) return text;
    return {90, 90, 90, 255};
}

const char* MinesweeperGame::DifficultyText() const {
    if (difficulty == EASY) return "EASY";
    if (difficulty == NORMAL) return "NORMAL";
    if (difficulty == HARD) return "HARD";
    return "EXTREME";
}

std::string MinesweeperGame::TimeStr(float seconds) const {
    int s = (int)seconds;
    int m = s / 60;
    int r = s % 60;

    char buffer[16];
    sprintf(buffer, "%02d:%02d", m, r);

    return std::string(buffer);
}

void MinesweeperGame::SpawnParticles(Vector2 pos, Color color, int count) {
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

void MinesweeperGame::UpdateParticles() {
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

bool MinesweeperGame::WantsToExit() const {
    return wantsExit;
}