#include "SudokuGame.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <cstdio>

SudokuGame::SudokuGame() {
    bgTop = {238, 248, 255, 255};
    bgBottom = {255, 255, 255, 255};
    panel = {255, 255, 255, 245};

    primary = {0, 105, 220, 255};
    secondary = {80, 170, 255, 255};

    text = {20, 35, 55, 255};
    muted = {90, 110, 135, 255};

    danger = {220, 60, 75, 255};
    success = {0, 155, 110, 255};
    warning = {240, 155, 35, 255};

    fixedColor = {20, 35, 55, 255};
    playerColor = {0, 105, 220, 255};
    selectedColor = {80, 170, 255, 255};
    sameNumberColor = {0, 105, 220, 255};
    wrongColor = {220, 60, 75, 255};

    buttonBase = {0, 105, 220, 255};
    buttonHover = {25, 135, 245, 255};
    buttonBorder = {5, 45, 105, 255};
    buttonGlow = {80, 170, 255, 255};
    buttonText = WHITE;

    srand((unsigned int)time(nullptr));

    audioReady = false;
    ownsAudio = false;

    clickLoaded = false;
    writeLoaded = false;
    eraseLoaded = false;
    winLoaded = false;
    errorLoaded = false;
    hintLoaded = false;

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

SudokuGame::SudokuGame(const SudokuGame& other) {
    screen = other.screen;
    difficulty = other.difficulty;

    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            puzzle[r][c] = other.puzzle[r][c];
            solution[r][c] = other.solution[r][c];
            player[r][c] = other.player[r][c];
            fixedCell[r][c] = other.fixedCell[r][c];

            for (int n = 0; n < 10; n++) {
                notes[r][c][n] = other.notes[r][c][n];
            }
        }
    }

    noteMode = other.noteMode;
    selectedRow = other.selectedRow;
    selectedCol = other.selectedCol;

    mistakes = other.mistakes;
    hintsUsed = other.hintsUsed;
    maxMistakes = other.maxMistakes;
    maxHints = other.maxHints;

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

    fixedColor = other.fixedColor;
    playerColor = other.playerColor;
    selectedColor = other.selectedColor;
    sameNumberColor = other.sameNumberColor;
    wrongColor = other.wrongColor;

    buttonBase = other.buttonBase;
    buttonHover = other.buttonHover;
    buttonBorder = other.buttonBorder;
    buttonGlow = other.buttonGlow;
    buttonText = other.buttonText;

    particles = other.particles;

    audioReady = false;
    ownsAudio = false;

    clickLoaded = false;
    writeLoaded = false;
    eraseLoaded = false;
    winLoaded = false;
    errorLoaded = false;
    hintLoaded = false;
}

SudokuGame::~SudokuGame() {
    UnloadGeneratedSounds();

    if (ownsAudio && audioReady) {
        CloseAudioDevice();
    }
}

Sound SudokuGame::CreateTone(float frequency, float duration, float volume) {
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

void SudokuGame::LoadGeneratedSounds() {
    if (!audioReady) return;

    clickSound = CreateTone(520.0f, 0.07f, 0.35f);
    writeSound = CreateTone(760.0f, 0.08f, 0.35f);
    eraseSound = CreateTone(330.0f, 0.08f, 0.35f);
    winSound = CreateTone(1200.0f, 0.45f, 0.42f);
    errorSound = CreateTone(180.0f, 0.14f, 0.35f);
    hintSound = CreateTone(980.0f, 0.16f, 0.38f);

    clickLoaded = true;
    writeLoaded = true;
    eraseLoaded = true;
    winLoaded = true;
    errorLoaded = true;
    hintLoaded = true;
}

void SudokuGame::UnloadGeneratedSounds() {
    if (!audioReady) return;

    if (clickLoaded) UnloadSound(clickSound);
    if (writeLoaded) UnloadSound(writeSound);
    if (eraseLoaded) UnloadSound(eraseSound);
    if (winLoaded) UnloadSound(winSound);
    if (errorLoaded) UnloadSound(errorSound);
    if (hintLoaded) UnloadSound(hintSound);

    clickLoaded = false;
    writeLoaded = false;
    eraseLoaded = false;
    winLoaded = false;
    errorLoaded = false;
    hintLoaded = false;
}

void SudokuGame::PlaySfx(Sound sound, bool loaded) {
    if (!soundOn || !audioReady || !loaded) return;
    PlaySound(sound);
}

void SudokuGame::Reset() {
    screen = MENU;

    selectedRow = -1;
    selectedCol = -1;

    mistakes = 0;
    hintsUsed = 0;
    maxMistakes = 5;
    maxHints = 5;

    timer = 0.0f;
    animationTimer = 0.0f;
    resultDelayTimer = 0.0f;
    cameraShake = 0.0f;

    noteMode = false;

    status = "Select difficulty and solve the puzzle";
    wantsExit = false;

    particles.clear();

    ClearBoard();
    ClearNotes();
}

void SudokuGame::ClearBoard() {
    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            puzzle[r][c] = 0;
            solution[r][c] = 0;
            player[r][c] = 0;
            fixedCell[r][c] = false;
        }
    }
}

void SudokuGame::ClearNotes() {
    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            for (int n = 0; n < 10; n++) {
                notes[r][c][n] = false;
            }
        }
    }
}

void SudokuGame::StartGame() {
    ClearBoard();
    ClearNotes();

    selectedRow = -1;
    selectedCol = -1;

    mistakes = 0;
    hintsUsed = 0;

    timer = 0.0f;
    resultDelayTimer = 0.0f;
    cameraShake = 0.0f;

    noteMode = false;

    if (difficulty == EASY) {
        maxMistakes = 6;
        maxHints = 6;
    }
    else if (difficulty == NORMAL) {
        maxMistakes = 5;
        maxHints = 5;
    }
    else if (difficulty == HARD) {
        maxMistakes = 4;
        maxHints = 4;
    }
    else {
        maxMistakes = 3;
        maxHints = 3;
    }

    GeneratePuzzle();

    screen = GAME;
    status = "Fill the grid correctly";
}

bool SudokuGame::IsSafe(int board[N][N], int row, int col, int num) {
    for (int x = 0; x < N; x++) {
        if (board[row][x] == num) return false;
        if (board[x][col] == num) return false;
    }

    int startRow = row - row % 3;
    int startCol = col - col % 3;

    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) {
            if (board[startRow + r][startCol + c] == num) return false;
        }
    }

    return true;
}

bool SudokuGame::FillBoard(int row, int col) {
    if (row == N - 1 && col == N) return true;

    if (col == N) {
        row++;
        col = 0;
    }

    if (solution[row][col] != 0) {
        return FillBoard(row, col + 1);
    }

    std::vector<int> nums;

    for (int i = 1; i <= 9; i++) {
        nums.push_back(i);
    }

    std::random_shuffle(nums.begin(), nums.end());

    for (int num : nums) {
        if (IsSafe(solution, row, col, num)) {
            solution[row][col] = num;

            if (FillBoard(row, col + 1)) {
                return true;
            }

            solution[row][col] = 0;
        }
    }

    return false;
}

int SudokuGame::GetRemoveCount() const {
    if (difficulty == EASY) return 36;
    if (difficulty == NORMAL) return 44;
    if (difficulty == HARD) return 52;
    return 58;
}

void SudokuGame::GeneratePuzzle() {
    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            solution[r][c] = 0;
        }
    }

    FillBoard(0, 0);

    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            puzzle[r][c] = solution[r][c];
            player[r][c] = solution[r][c];
            fixedCell[r][c] = true;
        }
    }

    RemoveCells(GetRemoveCount());
}

void SudokuGame::RemoveCells(int removeCount) {
    int removed = 0;

    while (removed < removeCount) {
        int row = GetRandomValue(0, 8);
        int col = GetRandomValue(0, 8);

        if (player[row][col] != 0) {
            player[row][col] = 0;
            puzzle[row][col] = 0;
            fixedCell[row][col] = false;
            removed++;
        }
    }
}

bool SudokuGame::HasConflict(int row, int col, int num) {
    if (num == 0) return false;

    for (int c = 0; c < N; c++) {
        if (c != col && player[row][c] == num) return true;
    }

    for (int r = 0; r < N; r++) {
        if (r != row && player[r][col] == num) return true;
    }

    int sr = row - row % 3;
    int sc = col - col % 3;

    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) {
            int rr = sr + r;
            int cc = sc + c;

            if ((rr != row || cc != col) && player[rr][cc] == num) {
                return true;
            }
        }
    }

    return false;
}

bool SudokuGame::IsBoardFull() {
    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            if (player[r][c] == 0) return false;
        }
    }

    return true;
}

bool SudokuGame::IsSolved() {
    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            if (player[r][c] != solution[r][c]) return false;
        }
    }

    return true;
}

int SudokuGame::CountEmptyCells() {
    int count = 0;

    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            if (player[r][c] == 0) count++;
        }
    }

    return count;
}

void SudokuGame::Update() {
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
        timer += dt;
        UpdateGame();
    }
    else if (screen == PAUSED) {
        UpdatePaused();
    }
    else if (screen == OVER) {
        UpdateOver();
    }
}

void SudokuGame::UpdateMenu() {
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

void SudokuGame::UpdateGame() {
    if (IsKeyPressed(KEY_P)) {
        screen = PAUSED;
        PlaySfx(clickSound, clickLoaded);
        return;
    }

    Rectangle menuBtn  = {655, 610, 95, 38};
    Rectangle resetBtn = {760, 610, 95, 38};
    Rectangle pauseBtn = {865, 610, 95, 38};

    Rectangle hintBtn  = {655, 670, 95, 38};
    Rectangle noteBtn  = {760, 670, 95, 38};
    Rectangle soundBtn = {865, 670, 95, 38};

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

    if (ButtonClicked(hintBtn)) {
        GiveHint();
        return;
    }

    if (ButtonClicked(noteBtn)) {
        noteMode = !noteMode;
        PlaySfx(clickSound, clickLoaded);
        return;
    }

    if (ButtonClicked(soundBtn)) {
        soundOn = !soundOn;
        PlaySfx(clickSound, clickLoaded);
        return;
    }

    HandleNumberPad();
    HandleCellClick();
    HandleNumberInput();

    if (IsSolved()) {
        status = "Puzzle solved! Excellent work";
        screen = OVER;
        resultDelayTimer = 0.0f;

        SpawnParticles({500, 360}, success, 140);
        PlaySfx(winSound, winLoaded);
    }
}

void SudokuGame::UpdatePaused() {
    Rectangle resumeBtn = {385, 330, 230, 45};
    Rectangle resetBtn = {385, 390, 230, 45};
    Rectangle menuBtn = {385, 450, 230, 45};

    if (IsKeyPressed(KEY_P)) {
        screen = GAME;
        PlaySfx(clickSound, clickLoaded);
        return;
    }

    if (ButtonClicked(resumeBtn)) {
        screen = GAME;
        PlaySfx(clickSound, clickLoaded);
    }

    if (ButtonClicked(resetBtn)) {
        StartGame();
        PlaySfx(clickSound, clickLoaded);
    }

    if (ButtonClicked(menuBtn)) {
        screen = MENU;
        PlaySfx(clickSound, clickLoaded);
    }
}

void SudokuGame::UpdateOver() {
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

void SudokuGame::HandleCellClick() {
    if (!IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) return;

    Vector2 mouse = GetMousePosition();

    int col = (int)((mouse.x - GRID_X) / CELL);
    int row = (int)((mouse.y - GRID_Y) / CELL);

    if (row >= 0 && row < N && col >= 0 && col < N) {
        selectedRow = row;
        selectedCol = col;
        PlaySfx(clickSound, clickLoaded);
    }
}

void SudokuGame::HandleNumberPad() {
    if (selectedRow < 0 || selectedCol < 0) return;
    if (fixedCell[selectedRow][selectedCol]) return;

    for (int i = 1; i <= 9; i++) {
        int index = i - 1;
        int row = index / 3;
        int col = index % 3;

        Rectangle btn = {
            692.0f + col * 72.0f,
            405.0f + row * 47.0f,
            62.0f,
            36.0f
        };

        if (ButtonClicked(btn)) {
            if (noteMode) {
                notes[selectedRow][selectedCol][i] = !notes[selectedRow][selectedCol][i];
                status = "Note updated";
                PlaySfx(writeSound, writeLoaded);
            }
            else {
                player[selectedRow][selectedCol] = i;

                for (int n = 1; n <= 9; n++) {
                    notes[selectedRow][selectedCol][n] = false;
                }

                if (i != solution[selectedRow][selectedCol]) {
                    mistakes++;
                    cameraShake = 0.35f;
                    status = "Wrong number";

                    SpawnParticles(
                        {
                            (float)(GRID_X + selectedCol * CELL + CELL / 2),
                            (float)(GRID_Y + selectedRow * CELL + CELL / 2)
                        },
                        danger,
                        30
                    );

                    PlaySfx(errorSound, errorLoaded);

                    if (mistakes >= maxMistakes) {
                        status = "Too many mistakes! Game over";
                        screen = OVER;
                        resultDelayTimer = 0.0f;
                    }
                }
                else {
                    status = "Correct move";

                    SpawnParticles(
                        {
                            (float)(GRID_X + selectedCol * CELL + CELL / 2),
                            (float)(GRID_Y + selectedRow * CELL + CELL / 2)
                        },
                        primary,
                        18
                    );

                    PlaySfx(writeSound, writeLoaded);
                }
            }
        }
    }

    Rectangle clearBtn = {692, 548, 206, 34};

    if (ButtonClicked(clearBtn)) {
        player[selectedRow][selectedCol] = 0;

        for (int n = 1; n <= 9; n++) {
            notes[selectedRow][selectedCol][n] = false;
        }

        status = "Cell cleared";
        PlaySfx(eraseSound, eraseLoaded);
    }
}

void SudokuGame::HandleNumberInput() {
    if (selectedRow < 0 || selectedCol < 0) return;
    if (fixedCell[selectedRow][selectedCol]) return;

    int num = 0;

    if (IsKeyPressed(KEY_ONE) || IsKeyPressed(KEY_KP_1)) num = 1;
    if (IsKeyPressed(KEY_TWO) || IsKeyPressed(KEY_KP_2)) num = 2;
    if (IsKeyPressed(KEY_THREE) || IsKeyPressed(KEY_KP_3)) num = 3;
    if (IsKeyPressed(KEY_FOUR) || IsKeyPressed(KEY_KP_4)) num = 4;
    if (IsKeyPressed(KEY_FIVE) || IsKeyPressed(KEY_KP_5)) num = 5;
    if (IsKeyPressed(KEY_SIX) || IsKeyPressed(KEY_KP_6)) num = 6;
    if (IsKeyPressed(KEY_SEVEN) || IsKeyPressed(KEY_KP_7)) num = 7;
    if (IsKeyPressed(KEY_EIGHT) || IsKeyPressed(KEY_KP_8)) num = 8;
    if (IsKeyPressed(KEY_NINE) || IsKeyPressed(KEY_KP_9)) num = 9;

    if (IsKeyPressed(KEY_N)) {
        noteMode = !noteMode;
        PlaySfx(clickSound, clickLoaded);
        return;
    }

    if (IsKeyPressed(KEY_H)) {
        GiveHint();
        return;
    }

    if (IsKeyPressed(KEY_BACKSPACE) ||
        IsKeyPressed(KEY_DELETE) ||
        IsKeyPressed(KEY_ZERO) ||
        IsKeyPressed(KEY_KP_0)) {
        player[selectedRow][selectedCol] = 0;

        for (int n = 1; n <= 9; n++) {
            notes[selectedRow][selectedCol][n] = false;
        }

        status = "Cell cleared";
        PlaySfx(eraseSound, eraseLoaded);
        return;
    }

    if (num == 0) return;

    if (noteMode) {
        notes[selectedRow][selectedCol][num] = !notes[selectedRow][selectedCol][num];
        status = "Note updated";
        PlaySfx(writeSound, writeLoaded);
        return;
    }

    player[selectedRow][selectedCol] = num;

    for (int n = 1; n <= 9; n++) {
        notes[selectedRow][selectedCol][n] = false;
    }

    if (num != solution[selectedRow][selectedCol]) {
        mistakes++;
        cameraShake = 0.35f;
        status = "Wrong number";

        SpawnParticles(
            {
                (float)(GRID_X + selectedCol * CELL + CELL / 2),
                (float)(GRID_Y + selectedRow * CELL + CELL / 2)
            },
            danger,
            30
        );

        PlaySfx(errorSound, errorLoaded);

        if (mistakes >= maxMistakes) {
            status = "Too many mistakes! Game over";
            screen = OVER;
            resultDelayTimer = 0.0f;
        }
    }
    else {
        status = "Correct move";

        SpawnParticles(
            {
                (float)(GRID_X + selectedCol * CELL + CELL / 2),
                (float)(GRID_Y + selectedRow * CELL + CELL / 2)
            },
            primary,
            18
        );

        PlaySfx(writeSound, writeLoaded);
    }
}

void SudokuGame::GiveHint() {
    if (screen != GAME) return;

    if (hintsUsed >= maxHints) {
        status = "No hints left";
        cameraShake = 0.25f;
        PlaySfx(errorSound, errorLoaded);
        return;
    }

    std::vector<std::pair<int, int>> cells;

    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            if (!fixedCell[r][c] && player[r][c] != solution[r][c]) {
                cells.push_back({r, c});
            }
        }
    }

    if (cells.empty()) {
        status = "No hint needed";
        PlaySfx(errorSound, errorLoaded);
        return;
    }

    int index = GetRandomValue(0, (int)cells.size() - 1);
    int r = cells[index].first;
    int c = cells[index].second;

    player[r][c] = solution[r][c];

    for (int n = 1; n <= 9; n++) {
        notes[r][c][n] = false;
    }

    selectedRow = r;
    selectedCol = c;
    hintsUsed++;

    status = "Hint used";

    SpawnParticles(
        {
            (float)(GRID_X + c * CELL + CELL / 2),
            (float)(GRID_Y + r * CELL + CELL / 2)
        },
        warning,
        40
    );

    PlaySfx(hintSound, hintLoaded);
}

void SudokuGame::Draw() {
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
        DrawNumbers();
        DrawSidePanel();
        DrawNumberPad();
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

void SudokuGame::DrawBackground() {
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

void SudokuGame::DrawTopPanel() {
    Rectangle top = {40, 25, 920, 90};

    DrawRectangleRounded(top, 0.12f, 16, panel);
    DrawRectangleRoundedLinesEx(top, 0.12f, 16, 2, Fade(primary, 0.35f));

    DrawText("SUDOKU", 65, 43, 34, text);

    if (screen == MENU) {
        DrawText("Select difficulty and start the game", 68, 82, 18, muted);

        DrawText(TextFormat("Level: %s", DifficultyText()), 735, 48, 20, primary);
        DrawText(soundOn ? "Sound: ON" : "Sound: OFF", 735, 78, 18, muted);
    }
    else if (screen == PAUSED) {
        DrawText("Game paused", 68, 82, 18, warning);
    }
    else if (screen == OVER && resultDelayTimer < resultPopupDelay) {
        DrawText("Final board shown. Result screen loading...", 68, 82, 18, success);
    }
    else {
        DrawText(status.c_str(), 68, 82, 18, mistakes >= maxMistakes - 1 ? danger : muted);

        Rectangle timeBox = {620, 42, 95, 52};
        Rectangle mistakeBox = {725, 42, 95, 52};
        Rectangle hintBox = {830, 42, 95, 52};

        DrawRectangleRounded(timeBox, 0.18f, 10, Fade(WHITE, 0.75f));
        DrawRectangleRounded(mistakeBox, 0.18f, 10, Fade(WHITE, 0.75f));
        DrawRectangleRounded(hintBox, 0.18f, 10, Fade(WHITE, 0.75f));

        DrawRectangleRoundedLinesEx(timeBox, 0.18f, 10, 2, Fade(warning, 0.45f));
        DrawRectangleRoundedLinesEx(mistakeBox, 0.18f, 10, 2, Fade(danger, 0.45f));
        DrawRectangleRoundedLinesEx(hintBox, 0.18f, 10, 2, Fade(success, 0.45f));

        DrawText("TIME", 652, 48, 12, muted);
        DrawText(
            TimeStr(timer).c_str(),
            (int)(timeBox.x + timeBox.width / 2 - MeasureText(TimeStr(timer).c_str(), 20) / 2),
            67,
            20,
            warning
        );

        DrawText("ERROR", 754, 48, 12, muted);
        DrawText(
            TextFormat("%d/%d", mistakes, maxMistakes),
            (int)(mistakeBox.x + mistakeBox.width / 2 - MeasureText(TextFormat("%d/%d", mistakes, maxMistakes), 20) / 2),
            67,
            20,
            danger
        );

        DrawText("HINTS", 862, 48, 12, muted);
        DrawText(
            TextFormat("%d/%d", hintsUsed, maxHints),
            (int)(hintBox.x + hintBox.width / 2 - MeasureText(TextFormat("%d/%d", hintsUsed, maxHints), 20) / 2),
            67,
            20,
            success
        );
    }
}

void SudokuGame::DrawMenu() {
    Rectangle box = {250, 145, 500, 555};

    DrawRectangleRounded(box, 0.08f, 16, panel);
    DrawRectangleRoundedLinesEx(box, 0.08f, 16, 3, Fade(primary, 0.45f));

    DrawText("SUDOKU MENU", 365, 180, 36, text);
    DrawText("Choose difficulty and solve the puzzle", 338, 225, 18, muted);

    DrawButton({370, 265, 260, 44}, "START GAME", primary, 17);

    DrawButton({340, 330, 320, 45}, difficulty == EASY ? "EASY MODE ✓" : "EASY MODE", primary, 16);
    DrawButton({340, 390, 320, 45}, difficulty == NORMAL ? "NORMAL MODE ✓" : "NORMAL MODE", primary, 16);
    DrawButton({340, 450, 320, 45}, difficulty == HARD ? "HARD MODE ✓" : "HARD MODE", primary, 16);
    DrawButton({340, 510, 320, 45}, difficulty == EXTREME ? "EXTREME MODE ✓" : "EXTREME MODE", primary, 16);

    DrawToggleButton({385, 582, 230, 40}, "Sound", soundOn);
    DrawButton({410, 635, 180, 40}, "EXIT", danger, 16);
}

void SudokuGame::DrawGrid() {
    Rectangle boardBox = {
        (float)GRID_X - 16,
        (float)GRID_Y - 16,
        (float)(CELL * N + 32),
        (float)(CELL * N + 32)
    };

    DrawRectangleRounded(boardBox, 0.04f, 12, {255, 255, 255, 245});
    DrawRectangleRoundedLinesEx(boardBox, 0.04f, 12, 3, Fade(primary, 0.45f));

    int selectedNumber = 0;

    if (selectedRow >= 0 && selectedCol >= 0) {
        selectedNumber = player[selectedRow][selectedCol];
    }

    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            Rectangle cell = {
                (float)(GRID_X + c * CELL),
                (float)(GRID_Y + r * CELL),
                (float)CELL,
                (float)CELL
            };

            Color base = ((r / 3 + c / 3) % 2 == 0)
                ? Color{242, 248, 255, 255}
                : Color{232, 243, 255, 255};

            DrawRectangleRec(cell, base);

            if (selectedRow >= 0 &&
                (selectedRow == r ||
                 selectedCol == c ||
                 (selectedRow / 3 == r / 3 && selectedCol / 3 == c / 3))) {
                DrawRectangleRec(cell, Fade(selectedColor, 0.13f));
            }

            if (selectedNumber != 0 && player[r][c] == selectedNumber) {
                DrawRectangleRec(cell, Fade(sameNumberColor, 0.20f));
            }

            if (player[r][c] != 0 && HasConflict(r, c, player[r][c])) {
                DrawRectangleRec(cell, Fade(wrongColor, 0.22f));
            }

            if (selectedRow == r && selectedCol == c) {
                DrawRectangleRec(cell, Fade(selectedColor, 0.38f));
                DrawRectangleLinesEx(cell, 3, primary);
            }
        }
    }

    for (int i = 0; i <= N; i++) {
        int thickness = (i % 3 == 0) ? 4 : 1;

        DrawRectangle(
            GRID_X + i * CELL - thickness / 2,
            GRID_Y,
            thickness,
            CELL * N,
            i % 3 == 0 ? text : Fade(primary, 0.35f)
        );

        DrawRectangle(
            GRID_X,
            GRID_Y + i * CELL - thickness / 2,
            CELL * N,
            thickness,
            i % 3 == 0 ? text : Fade(primary, 0.35f)
        );
    }
}

void SudokuGame::DrawNumbers() {
    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            int value = player[r][c];

            int x = GRID_X + c * CELL;
            int y = GRID_Y + r * CELL;

            if (value != 0) {
                Color numColor = fixedCell[r][c] ? fixedColor : playerColor;

                if (value != solution[r][c]) {
                    numColor = danger;
                }

                const char* txt = TextFormat("%d", value);
                int tw = MeasureText(txt, 30);

                DrawText(
                    txt,
                    x + CELL / 2 - tw / 2,
                    y + CELL / 2 - 16,
                    30,
                    numColor
                );
            }
            else {
                for (int n = 1; n <= 9; n++) {
                    if (notes[r][c][n]) {
                        int nr = (n - 1) / 3;
                        int nc = (n - 1) % 3;

                        const char* noteTxt = TextFormat("%d", n);

                        DrawText(
                            noteTxt,
                            x + 10 + nc * 16,
                            y + 7 + nr * 16,
                            13,
                            Fade(muted, 0.85f)
                        );
                    }
                }
            }
        }
    }
}

void SudokuGame::DrawSidePanel() {
    Rectangle side = {655, 130, 305, 235};

    DrawRectangleRounded(side, 0.08f, 16, panel);
    DrawRectangleRoundedLinesEx(side, 0.08f, 16, 2, Fade(primary, 0.35f));

    DrawText("GAME INFO", 750, 150, 24, text);

    Rectangle levelBox = {690, 190, 235, 35};
    Rectangle timeBox = {690, 231, 235, 35};
    Rectangle errorBox = {690, 272, 235, 35};
    Rectangle hintBox = {690, 313, 235, 35};

    DrawRectangleRounded(levelBox, 0.18f, 10, Fade(primary, 0.08f));
    DrawRectangleRounded(timeBox, 0.18f, 10, Fade(warning, 0.08f));
    DrawRectangleRounded(errorBox, 0.18f, 10, Fade(danger, 0.08f));
    DrawRectangleRounded(hintBox, 0.18f, 10, Fade(success, 0.08f));

    DrawRectangleRoundedLinesEx(levelBox, 0.18f, 10, 2, Fade(primary, 0.35f));
    DrawRectangleRoundedLinesEx(timeBox, 0.18f, 10, 2, Fade(warning, 0.35f));
    DrawRectangleRoundedLinesEx(errorBox, 0.18f, 10, 2, Fade(danger, 0.35f));
    DrawRectangleRoundedLinesEx(hintBox, 0.18f, 10, 2, Fade(success, 0.35f));

    DrawText("LEVEL", 705, 199, 16, primary);
    DrawText(DifficultyText(), 820, 199, 16, text);

    DrawText("TIME", 705, 240, 16, warning);
    DrawText(TimeStr(timer).c_str(), 820, 240, 16, text);

    DrawText("ERRORS", 705, 281, 16, danger);
    DrawText(TextFormat("%d/%d", mistakes, maxMistakes), 820, 281, 16, text);

    DrawText("HINTS", 705, 322, 16, success);
    DrawText(TextFormat("%d/%d", hintsUsed, maxHints), 820, 322, 16, text);

    DrawText(noteMode ? "MODE: NOTES ON" : "MODE: NORMAL", 705, 352, 13, noteMode ? success : muted);
}

void SudokuGame::DrawNumberPad() {
    Rectangle pad = {655, 380, 305, 215};

    DrawRectangleRounded(pad, 0.08f, 16, panel);
    DrawRectangleRoundedLinesEx(pad, 0.08f, 16, 2, Fade(primary, 0.35f));

    DrawText("NUMBER PAD", 728, 392, 20, text);

    for (int i = 1; i <= 9; i++) {
        int index = i - 1;
        int row = index / 3;
        int col = index % 3;

        Rectangle btn = {
            692.0f + col * 72.0f,
            425.0f + row * 42.0f,
            62.0f,
            32.0f
        };

        DrawButton(btn, TextFormat("%d", i), primary, 16);
    }

    DrawButton({692, 555, 206, 32}, "CLEAR CELL", danger, 14);
}

void SudokuGame::DrawGameButtons() {
    DrawButton({655, 610, 95, 38}, "MENU", danger, 14);
    DrawButton({760, 610, 95, 38}, "RESET", primary, 14);
    DrawButton({865, 610, 95, 38}, "PAUSE", primary, 14);

    DrawButton({655, 670, 95, 38}, "HINT", warning, 14);
    DrawButton({760, 670, 95, 38}, noteMode ? "NOTES ON" : "NOTES", primary, 12);
    DrawButton({865, 670, 95, 38}, soundOn ? "SOUND" : "MUTE", primary, 12);
}

void SudokuGame::DrawPauseScreen() {
    DrawRectangle(0, 0, SW, SH, {255, 255, 255, 185});

    Rectangle box = {300, 225, 400, 345};

    DrawRectangleRounded(box, 0.08f, 16, panel);
    DrawRectangleRoundedLinesEx(box, 0.08f, 16, 3, warning);

    DrawText("PAUSED", 405, 265, 44, warning);

    DrawButton({385, 330, 230, 45}, "RESUME", primary, 18);
    DrawButton({385, 390, 230, 45}, "RESTART", primary, 18);
    DrawButton({385, 450, 230, 45}, "MAIN MENU", danger, 18);

    DrawText("Press P or ESC to continue", 365, 525, 18, muted);
}

void SudokuGame::DrawGameOver() {
    DrawRectangle(0, 0, SW, SH, {255, 255, 255, 195});

    Rectangle box = {250, 205, 500, 390};

    DrawRectangleRounded(box, 0.08f, 16, panel);

    Color border = IsSolved() ? success : danger;

    DrawRectangleRoundedLinesEx(box, 0.08f, 16, 3, border);

    DrawText(
        IsSolved() ? "PUZZLE SOLVED" : "GAME OVER",
        IsSolved() ? 325 : 365,
        245,
        42,
        border
    );

    DrawText(status.c_str(), 315, 320, 24, text);

    DrawText(TextFormat("Time: %s", TimeStr(timer).c_str()), 385, 375, 22, primary);
    DrawText(TextFormat("Mistakes: %d/%d", mistakes, maxMistakes), 385, 410, 20, danger);
    DrawText(TextFormat("Hints Used: %d/%d", hintsUsed, maxHints), 385, 440, 20, warning);

    DrawButton({350, 525, 140, 45}, "REPLAY", primary, 18);
    DrawButton({510, 525, 140, 45}, "MENU", danger, 18);
}

void SudokuGame::DrawButton(Rectangle rect, const char* label, Color color, int fontSize) {
    bool hovered = ButtonHovered(rect);

    bool isExit =
        TextIsEqual(label, "EXIT") ||
        TextIsEqual(label, "MENU") ||
        TextIsEqual(label, "MAIN MENU");

    Color base = isExit ? danger : buttonBase;
    Color hover = isExit ? Color{240, 80, 90, 255} : buttonHover;
    Color border = isExit ? Color{150, 20, 35, 255} : buttonBorder;
    Color glow = isExit ? Color{255, 120, 130, 255} : buttonGlow;

    if (TextIsEqual(label, "HINT")) {
        base = warning;
        hover = {255, 180, 65, 255};
        border = {160, 95, 10, 255};
        glow = {255, 190, 80, 255};
    }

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

void SudokuGame::DrawToggleButton(Rectangle rect, const char* label, bool enabled) {
    DrawButton(
        rect,
        TextFormat("%s: %s", label, enabled ? "ON" : "OFF"),
        enabled ? primary : danger,
        16
    );
}

bool SudokuGame::ButtonClicked(Rectangle rect) const {
    return CheckCollisionPointRec(GetMousePosition(), rect) &&
           IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
}

bool SudokuGame::ButtonHovered(Rectangle rect) const {
    return CheckCollisionPointRec(GetMousePosition(), rect);
}

void SudokuGame::SpawnParticles(Vector2 pos, Color color, int count) {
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

void SudokuGame::UpdateParticles() {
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

const char* SudokuGame::DifficultyText() const {
    if (difficulty == EASY) return "EASY";
    if (difficulty == NORMAL) return "NORMAL";
    if (difficulty == HARD) return "HARD";
    return "EXTREME";
}

std::string SudokuGame::TimeStr(float seconds) const {
    int s = (int)seconds;
    int m = s / 60;
    int r = s % 60;

    char buffer[16];
    sprintf(buffer, "%02d:%02d", m, r);

    return std::string(buffer);
}

bool SudokuGame::WantsToExit() const {
    return wantsExit;
}