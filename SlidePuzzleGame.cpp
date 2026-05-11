#include "SlidePuzzleGame.h"
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <algorithm>

SlidePuzzleGame::SlidePuzzleGame() {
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

    boardColor     = {247, 252, 255, 255};
    tileColor      = {255, 255, 255, 255};
    tileBorderColor = {0, 105, 220, 255};

    buttonBaseColor   = {0, 105, 220, 255};
    buttonHoverColor  = {25, 135, 245, 255};
    buttonBorderColor = {5, 45, 105, 255};
    buttonGlowColor   = {80, 170, 255, 255};
    buttonTextColor   = {255, 255, 255, 255};

    screen = MENU;
    difficulty = NORMAL;

    emptyRow = GRID_SIZE - 1;
    emptyCol = GRID_SIZE - 1;

    moves = 0;
    score = 0;
    bestScore = 0;

    gameTimer = 0.0f;
    animationTimer = 0.0f;
    hintTimer = 0.0f;
    cameraShake = 0.0f;
    previewTimer = 0.0f;

    gameWon = false;
    wantsExit = false;
    soundOn = true;

    anyTextureLoaded = false;
    currentPuzzleIndex = 0;

    audioReady = false;
    ownsAudio = false;

    moveLoaded = false;
    wrongLoaded = false;
    winLoaded = false;
    clickLoaded = false;
    hintLoaded = false;

    srand((unsigned int)time(nullptr));

    for (int i = 0; i < TOTAL_PUZZLES; i++) {
        puzzleLoaded[i] = false;
    }

    if (!IsAudioDeviceReady()) {
        InitAudioDevice();
        ownsAudio = true;
    }

    audioReady = IsAudioDeviceReady();

    LoadAssets();
    LoadGeneratedSounds();

    Reset();
    screen = MENU;
}

SlidePuzzleGame::~SlidePuzzleGame() {
    UnloadAssets();
    UnloadGeneratedSounds();

    if (ownsAudio && audioReady) {
        CloseAudioDevice();
    }
}

void SlidePuzzleGame::LoadAssets() {
    const char* paths[TOTAL_PUZZLES] = {
        "assets/slidepuzzle/puzzle1.png",
        "assets/slidepuzzle/puzzle2.png",
        "assets/slidepuzzle/puzzle3.png",
        "assets/slidepuzzle/puzzle4.png"
    };

    anyTextureLoaded = false;

    for (int i = 0; i < TOTAL_PUZZLES; i++) {
        puzzleLoaded[i] = false;

        if (FileExists(paths[i])) {
            Image img = LoadImage(paths[i]);
            ImageResize(&img, TILE_SIZE * GRID_SIZE, TILE_SIZE * GRID_SIZE);
            puzzleTextures[i] = LoadTextureFromImage(img);
            UnloadImage(img);

            puzzleLoaded[i] = true;
            anyTextureLoaded = true;
        }
    }
}

void SlidePuzzleGame::UnloadAssets() {
    for (int i = 0; i < TOTAL_PUZZLES; i++) {
        if (puzzleLoaded[i]) {
            UnloadTexture(puzzleTextures[i]);
            puzzleLoaded[i] = false;
        }
    }
}

Sound SlidePuzzleGame::CreateTone(float frequency, float duration, float volume) {
    const int sampleRate = 44100;
    int sampleCount = (int)(sampleRate * duration);

    short* samples = new short[sampleCount];

    for (int i = 0; i < sampleCount; i++) {
        float t = (float)i / sampleRate;
        float envelope = 1.0f;

        if (i < sampleCount * 0.10f) {
            envelope = (float)i / (sampleCount * 0.10f);
        }
        else if (i > sampleCount * 0.72f) {
            envelope = 1.0f - ((float)i - sampleCount * 0.72f) / (sampleCount * 0.28f);
        }

        float waveValue = sinf(2.0f * 3.14159f * frequency * t);
        samples[i] = (short)(waveValue * 32767 * volume * envelope);
    }

    Wave wave;
    wave.frameCount = sampleCount;
    wave.sampleRate = sampleRate;
    wave.sampleSize = 16;
    wave.channels = 1;
    wave.data = samples;

    Sound sound = LoadSoundFromWave(wave);

    delete[] samples;

    return sound;
}

void SlidePuzzleGame::LoadGeneratedSounds() {
    if (!audioReady) return;

    moveSound = CreateTone(660.0f, 0.08f, 0.35f);
    wrongSound = CreateTone(180.0f, 0.15f, 0.40f);
    winSound = CreateTone(1250.0f, 0.45f, 0.42f);
    clickSound = CreateTone(520.0f, 0.07f, 0.35f);
    hintSound = CreateTone(900.0f, 0.12f, 0.35f);

    moveLoaded = true;
    wrongLoaded = true;
    winLoaded = true;
    clickLoaded = true;
    hintLoaded = true;
}

void SlidePuzzleGame::UnloadGeneratedSounds() {
    if (!audioReady) return;

    if (moveLoaded) UnloadSound(moveSound);
    if (wrongLoaded) UnloadSound(wrongSound);
    if (winLoaded) UnloadSound(winSound);
    if (clickLoaded) UnloadSound(clickSound);
    if (hintLoaded) UnloadSound(hintSound);

    moveLoaded = false;
    wrongLoaded = false;
    winLoaded = false;
    clickLoaded = false;
    hintLoaded = false;
}

void SlidePuzzleGame::PlaySfx(Sound sound, bool loaded) {
    if (!soundOn || !audioReady || !loaded) return;
    PlaySound(sound);
}

void SlidePuzzleGame::StartGame(Difficulty selectedDifficulty) {
    difficulty = selectedDifficulty;
    PlaySfx(clickSound, clickLoaded);
    Reset();
    screen = PLAYING;
}

void SlidePuzzleGame::Reset() {
    moves = 0;
    score = 0;
    gameTimer = 0.0f;
    hintTimer = 0.0f;
    cameraShake = 0.0f;
    previewTimer = 0.0f;
    gameWon = false;
    wantsExit = false;

    particles.clear();
    moveHistory.clear();

    SelectRandomPuzzle();
    CreateSolvedBoard();
    ShuffleBoard();
}

void SlidePuzzleGame::SelectRandomPuzzle() {
    if (!anyTextureLoaded) {
        currentPuzzleIndex = 0;
        return;
    }

    std::vector<int> loadedIndices;

    for (int i = 0; i < TOTAL_PUZZLES; i++) {
        if (puzzleLoaded[i]) {
            loadedIndices.push_back(i);
        }
    }

    if (!loadedIndices.empty()) {
        currentPuzzleIndex = loadedIndices[GetRandomValue(0, (int)loadedIndices.size() - 1)];
    }
}

void SlidePuzzleGame::CreateSolvedBoard() {
    int value = 1;

    for (int r = 0; r < GRID_SIZE; r++) {
        for (int c = 0; c < GRID_SIZE; c++) {
            board[r][c] = value;
            value++;
        }
    }

    board[GRID_SIZE - 1][GRID_SIZE - 1] = 0;
    emptyRow = GRID_SIZE - 1;
    emptyCol = GRID_SIZE - 1;
}

void SlidePuzzleGame::ShuffleBoard() {
    int shuffleMoves = 80;

    if (difficulty == EASY) {
        shuffleMoves = 35;
    }
    else if (difficulty == NORMAL) {
        shuffleMoves = 90;
    }
    else {
        shuffleMoves = 180;
    }

    int lastRow = -1;
    int lastCol = -1;

    for (int i = 0; i < shuffleMoves; i++) {
        std::vector<Vector2> movable;

        int dr[4] = {-1, 1, 0, 0};
        int dc[4] = {0, 0, -1, 1};

        for (int d = 0; d < 4; d++) {
            int nr = emptyRow + dr[d];
            int nc = emptyCol + dc[d];

            if (nr >= 0 && nr < GRID_SIZE && nc >= 0 && nc < GRID_SIZE) {
                if (!(nr == lastRow && nc == lastCol)) {
                    movable.push_back({(float)nr, (float)nc});
                }
            }
        }

        if (movable.empty()) {
            continue;
        }

        int index = GetRandomValue(0, (int)movable.size() - 1);

        int row = (int)movable[index].x;
        int col = (int)movable[index].y;

        lastRow = emptyRow;
        lastCol = emptyCol;

        board[emptyRow][emptyCol] = board[row][col];
        board[row][col] = 0;

        emptyRow = row;
        emptyCol = col;
    }

    if (IsSolved()) {
        ShuffleBoard();
    }

    moveHistory.clear();
}

bool SlidePuzzleGame::IsSolved() {
    int value = 1;

    for (int r = 0; r < GRID_SIZE; r++) {
        for (int c = 0; c < GRID_SIZE; c++) {
            if (r == GRID_SIZE - 1 && c == GRID_SIZE - 1) {
                if (board[r][c] != 0) {
                    return false;
                }
            }
            else {
                if (board[r][c] != value) {
                    return false;
                }
            }

            value++;
        }
    }

    return true;
}

void SlidePuzzleGame::Update() {
    float dt = GetFrameTime();

    animationTimer += dt;
    previewTimer += dt;

    if (cameraShake > 0.0f) {
        cameraShake -= dt * 8.0f;

        if (cameraShake < 0.0f) {
            cameraShake = 0.0f;
        }
    }

    if (hintTimer > 0.0f) {
        hintTimer -= dt;

        if (hintTimer < 0.0f) {
            hintTimer = 0.0f;
        }
    }

    UpdateParticles();

    if (screen == MENU) {
        UpdateMenu();
    }
    else if (screen == PLAYING) {
        UpdatePlaying();
    }
    else if (screen == PAUSED) {
        UpdatePaused();
    }
    else if (screen == WIN) {
        UpdateWin();
    }
}

void SlidePuzzleGame::UpdateMenu() {
    Rectangle easyBtn = {340, 290, 320, 48};
    Rectangle normalBtn = {340, 355, 320, 48};
    Rectangle hardBtn = {340, 420, 320, 48};
    Rectangle soundBtn = {385, 500, 230, 45};
    Rectangle exitBtn = {410, 560, 180, 42};

    if (ButtonClicked(easyBtn)) StartGame(EASY);
    if (ButtonClicked(normalBtn)) StartGame(NORMAL);
    if (ButtonClicked(hardBtn)) StartGame(HARD);

    if (ButtonClicked(soundBtn)) {
        soundOn = !soundOn;
        PlaySfx(clickSound, clickLoaded);
    }

    if (ButtonClicked(exitBtn)) {
        wantsExit = true;
        PlaySfx(clickSound, clickLoaded);
    }
}

void SlidePuzzleGame::UpdatePlaying() {
    gameTimer += GetFrameTime();

    HandleMouseInput();

    Rectangle menuBtn = {150, 675, 120, 40};
    Rectangle resetBtn = {285, 675, 120, 40};
    Rectangle undoBtn = {420, 675, 120, 40};
    Rectangle hintBtn = {555, 675, 120, 40};
    Rectangle pauseBtn = {690, 675, 120, 40};
    Rectangle soundBtn = {825, 675, 130, 40};

    if (ButtonClicked(menuBtn)) {
        screen = MENU;
        PlaySfx(clickSound, clickLoaded);
    }

    if (ButtonClicked(resetBtn)) {
        StartGame(difficulty);
    }

    if (ButtonClicked(undoBtn)) {
        UndoMove();
    }

    if (ButtonClicked(hintBtn)) {
        ShowHint();
    }

    if (ButtonClicked(pauseBtn)) {
        screen = PAUSED;
        PlaySfx(clickSound, clickLoaded);
    }

    if (ButtonClicked(soundBtn)) {
        soundOn = !soundOn;
        PlaySfx(clickSound, clickLoaded);
    }
}

void SlidePuzzleGame::UpdatePaused() {
    Rectangle resumeBtn = {385, 350, 230, 45};
    Rectangle menuBtn = {385, 410, 230, 45};

    if (ButtonClicked(resumeBtn)) {
        screen = PLAYING;
        PlaySfx(clickSound, clickLoaded);
    }

    if (ButtonClicked(menuBtn)) {
        screen = MENU;
        PlaySfx(clickSound, clickLoaded);
    }
}

void SlidePuzzleGame::UpdateWin() {
    Rectangle againBtn = {350, 520, 140, 45};
    Rectangle menuBtn = {510, 520, 140, 45};

    if (ButtonClicked(againBtn)) {
        StartGame(difficulty);
    }

    if (ButtonClicked(menuBtn)) {
        screen = MENU;
        PlaySfx(clickSound, clickLoaded);
    }
}

void SlidePuzzleGame::HandleMouseInput() {
    if (!IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        return;
    }

    Vector2 mouse = GetMousePosition();

    int col = (int)((mouse.x - GRID_X) / TILE_SIZE);
    int row = (int)((mouse.y - GRID_Y) / TILE_SIZE);

    if (row >= 0 && row < GRID_SIZE && col >= 0 && col < GRID_SIZE) {
        TryMoveTile(row, col);
    }
}

bool SlidePuzzleGame::IsTileMovable(int row, int col) const {
    int distance = abs(row - emptyRow) + abs(col - emptyCol);
    return distance == 1;
}

void SlidePuzzleGame::TryMoveTile(int row, int col) {
    if (!IsTileMovable(row, col)) {
        cameraShake = 0.20f;
        PlaySfx(wrongSound, wrongLoaded);
        return;
    }

    MoveRecord record;
    record.movedRow = row;
    record.movedCol = col;
    record.emptyRowBefore = emptyRow;
    record.emptyColBefore = emptyCol;
    moveHistory.push_back(record);

    board[emptyRow][emptyCol] = board[row][col];
    board[row][col] = 0;

    emptyRow = row;
    emptyCol = col;

    moves++;

    int movePenalty = moves * 2;
    int timePenalty = (int)gameTimer;

    score = 10000 - movePenalty - timePenalty;

    if (score < 0) {
        score = 0;
    }

    Vector2 particlePos = {
        GRID_X + emptyCol * TILE_SIZE + TILE_SIZE / 2.0f,
        GRID_Y + emptyRow * TILE_SIZE + TILE_SIZE / 2.0f
    };

    SpawnParticles(particlePos, primaryColor, 18);
    PlaySfx(moveSound, moveLoaded);

    if (IsSolved()) {
        gameWon = true;
        screen = WIN;

        int difficultyBonus = 0;

        if (difficulty == EASY) {
            difficultyBonus = 500;
        }
        else if (difficulty == NORMAL) {
            difficultyBonus = 1200;
        }
        else {
            difficultyBonus = 2200;
        }

        score += difficultyBonus;

        if (score > bestScore) {
            bestScore = score;
        }

        SpawnParticles({500, 360}, successColor, 120);
        PlaySfx(winSound, winLoaded);
    }
}

void SlidePuzzleGame::UndoMove() {
    if (moveHistory.empty()) {
        cameraShake = 0.20f;
        PlaySfx(wrongSound, wrongLoaded);
        return;
    }

    MoveRecord record = moveHistory.back();
    moveHistory.pop_back();

    board[record.movedRow][record.movedCol] =
        board[record.emptyRowBefore][record.emptyColBefore];

    board[record.emptyRowBefore][record.emptyColBefore] = 0;

    emptyRow = record.emptyRowBefore;
    emptyCol = record.emptyColBefore;

    if (moves > 0) {
        moves--;
    }

    PlaySfx(moveSound, moveLoaded);
}

void SlidePuzzleGame::ShowHint() {
    hintTimer = 2.0f;
    cameraShake = 0.10f;
    PlaySfx(hintSound, hintLoaded);
}

void SlidePuzzleGame::SpawnParticles(Vector2 pos, Color color, int count) {
    for (int i = 0; i < count; i++) {
        Particle p;

        p.position = pos;
        p.velocity = {
            (float)GetRandomValue(-140, 140),
            (float)GetRandomValue(-160, -30)
        };

        p.radius = (float)GetRandomValue(3, 7);
        p.life = (float)GetRandomValue(40, 95) / 100.0f;
        p.color = color;

        particles.push_back(p);
    }
}

void SlidePuzzleGame::UpdateParticles() {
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

bool SlidePuzzleGame::ButtonClicked(Rectangle rect) const {
    return CheckCollisionPointRec(GetMousePosition(), rect) &&
           IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
}

bool SlidePuzzleGame::ButtonHovered(Rectangle rect) const {
    return CheckCollisionPointRec(GetMousePosition(), rect);
}

const char* SlidePuzzleGame::DifficultyText() const {
    if (difficulty == EASY) return "EASY";
    if (difficulty == NORMAL) return "NORMAL";
    return "HARD";
}

void SlidePuzzleGame::Draw() {
    float shakeX = 0.0f;
    float shakeY = 0.0f;

    if (cameraShake > 0.0f) {
        shakeX = (float)GetRandomValue(-4, 4) * cameraShake;
        shakeY = (float)GetRandomValue(-3, 3) * cameraShake;
    }

    BeginMode2D({{shakeX, shakeY}, {0, 0}, 0.0f, 1.0f});

    DrawBackground();

    if (screen == MENU) {
        DrawMenu();
    }
    else {
        DrawTopPanel();
        DrawBoard();
        DrawTiles();
        DrawPreviewPanel();
        DrawButtons();

        if (screen == PAUSED) {
            DrawPauseScreen();
        }

        if (screen == WIN) {
            DrawWinScreen();
        }
    }

    EndMode2D();
}

void SlidePuzzleGame::DrawBackground() {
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

    for (int i = 0; i < 70; i++) {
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

void SlidePuzzleGame::DrawMenu() {
    Rectangle box = {250, 130, 500, 520};

    DrawRectangleRounded(box, 0.08f, 16, panelColor);
    DrawRectangleRoundedLinesEx(box, 0.08f, 16, 3, Fade(primaryColor, 0.45f));

    DrawText("SLIDE PUZZLE", 335, 175, 38, textColor);
    DrawText("Arrange the image tiles in correct order", 325, 220, 18, mutedText);

    DrawButton({340, 290, 320, 48}, "EASY MODE", primaryColor);
    DrawButton({340, 355, 320, 48}, "NORMAL MODE", primaryColor);
    DrawButton({340, 420, 320, 48}, "HARD MODE", primaryColor);

    DrawToggleButton({385, 500, 230, 45}, "Sound", soundOn);
    DrawButton({410, 560, 180, 42}, "EXIT", dangerColor);

    DrawText("Image Puzzle | Undo | Hint | Score | Timer", 330, 615, 16, primaryColor);
}

void SlidePuzzleGame::DrawTopPanel() {
    Rectangle top = {60, 25, 880, 92};

    DrawRectangleRounded(top, 0.10f, 16, panelColor);
    DrawRectangleRoundedLinesEx(top, 0.10f, 16, 2, Fade(primaryColor, 0.35f));

    DrawText("SLIDE PUZZLE", 90, 43, 32, textColor);
    DrawText(TextFormat("Difficulty: %s | Click a tile beside the empty space", DifficultyText()), 92, 78, 17, mutedText);

    int minutes = (int)gameTimer / 60;
    int seconds = (int)gameTimer % 60;

    DrawText(TextFormat("Moves: %d", moves), 610, 42, 21, primaryColor);
    DrawText(TextFormat("Score: %d", score), 610, 72, 21, successColor);

    DrawText(TextFormat("Time: %02d:%02d", minutes, seconds), 790, 42, 21, warningColor);
    DrawText(TextFormat("Best: %d", bestScore), 790, 72, 21, secondaryColor);
}

void SlidePuzzleGame::DrawBoard() {
    Rectangle boardRect = {
        (float)GRID_X - 18,
        (float)GRID_Y - 18,
        (float)(GRID_SIZE * TILE_SIZE + 36),
        (float)(GRID_SIZE * TILE_SIZE + 36)
    };

    DrawRectangleRounded(boardRect, 0.04f, 16, boardColor);
    DrawRectangleRoundedLinesEx(boardRect, 0.04f, 16, 3, Fade(primaryColor, 0.45f));

    for (int r = 0; r < GRID_SIZE; r++) {
        for (int c = 0; c < GRID_SIZE; c++) {
            Rectangle cell = {
                (float)(GRID_X + c * TILE_SIZE),
                (float)(GRID_Y + r * TILE_SIZE),
                (float)TILE_SIZE - 4,
                (float)TILE_SIZE - 4
            };

            DrawRectangleRounded(cell, 0.05f, 8, Fade(WHITE, 0.55f));
            DrawRectangleRoundedLinesEx(cell, 0.05f, 8, 1, Fade(primaryColor, 0.12f));
        }
    }
}

void SlidePuzzleGame::DrawTiles() {
    Vector2 mouse = GetMousePosition();

    for (int r = 0; r < GRID_SIZE; r++) {
        for (int c = 0; c < GRID_SIZE; c++) {
            int value = board[r][c];

            if (value == 0) {
                Rectangle emptyRect = {
                    (float)(GRID_X + c * TILE_SIZE + 4),
                    (float)(GRID_Y + r * TILE_SIZE + 4),
                    (float)TILE_SIZE - 8,
                    (float)TILE_SIZE - 8
                };

                DrawRectangleRounded(emptyRect, 0.08f, 10, Fade(primaryColor, 0.10f));
                DrawRectangleRoundedLinesEx(emptyRect, 0.08f, 10, 2, Fade(primaryColor, 0.25f));
                DrawText("EMPTY", (int)emptyRect.x + 24, (int)emptyRect.y + 45, 18, Fade(primaryColor, 0.55f));
                continue;
            }

            Rectangle dest = {
                (float)(GRID_X + c * TILE_SIZE + 4),
                (float)(GRID_Y + r * TILE_SIZE + 4),
                (float)TILE_SIZE - 8,
                (float)TILE_SIZE - 8
            };

            bool hovered = CheckCollisionPointRec(mouse, dest);
            bool movable = IsTileMovable(r, c);

            Color border = movable ? successColor : tileBorderColor;

            if (hovered && movable) {
                DrawRectangleRounded(
                    {dest.x - 4, dest.y - 4, dest.width + 8, dest.height + 8},
                    0.08f,
                    10,
                    Fade(successColor, 0.22f)
                );
            }

            int tileIndex = value - 1;
            int sourceRow = tileIndex / GRID_SIZE;
            int sourceCol = tileIndex % GRID_SIZE;

            if (anyTextureLoaded && puzzleLoaded[currentPuzzleIndex]) {
                Rectangle source = {
                    (float)(sourceCol * TILE_SIZE),
                    (float)(sourceRow * TILE_SIZE),
                    (float)TILE_SIZE,
                    (float)TILE_SIZE
                };

                DrawTexturePro(
                    puzzleTextures[currentPuzzleIndex],
                    source,
                    dest,
                    {0, 0},
                    0.0f,
                    WHITE
                );

                DrawRectangleRoundedLinesEx(dest, 0.06f, 10, 3, border);
            }
            else {
                Color tileMain = primaryColor;

                if (value % 3 == 0) {
                    tileMain = successColor;
                }
                else if (value % 3 == 1) {
                    tileMain = primaryColor;
                }
                else {
                    tileMain = secondaryColor;
                }

                DrawRectangleRounded(dest, 0.08f, 10, tileMain);

                DrawRectangleRounded(
                    {dest.x, dest.y, dest.width, dest.height / 2},
                    0.08f,
                    10,
                    Fade(WHITE, 0.16f)
                );

                DrawRectangleRoundedLinesEx(dest, 0.08f, 10, 3, border);

                int fontSize = 38;
                const char* numberText = TextFormat("%d", value);
                int textWidth = MeasureText(numberText, fontSize);

                DrawText(
                    numberText,
                    (int)(dest.x + dest.width / 2 - textWidth / 2),
                    (int)(dest.y + dest.height / 2 - fontSize / 2),
                    fontSize,
                    WHITE
                );
            }

            if (hintTimer > 0.0f) {
                int correctRow = (value - 1) / GRID_SIZE;
                int correctCol = (value - 1) % GRID_SIZE;

                if (correctRow == r && correctCol == c) {
                    DrawRectangleRoundedLinesEx(dest, 0.08f, 10, 5, successColor);
                }
                else {
                    DrawRectangleRoundedLinesEx(dest, 0.08f, 10, 4, warningColor);
                }
            }
        }
    }
}

void SlidePuzzleGame::DrawPreviewPanel() {
    Rectangle panel = {640, 155, 310, 460};

    DrawRectangleRounded(panel, 0.08f, 16, panelColor);
    DrawRectangleRoundedLinesEx(panel, 0.08f, 16, 2, Fade(primaryColor, 0.35f));

    DrawText("PREVIEW", 735, 180, 25, textColor);

    Rectangle previewBox = {690, 230, 210, 210};

    DrawRectangleRounded(previewBox, 0.06f, 12, Fade(WHITE, 0.80f));
    DrawRectangleRoundedLinesEx(previewBox, 0.06f, 12, 2, Fade(primaryColor, 0.35f));

    if (anyTextureLoaded && puzzleLoaded[currentPuzzleIndex]) {
        DrawTexturePro(
            puzzleTextures[currentPuzzleIndex],
            {0, 0, (float)(GRID_SIZE * TILE_SIZE), (float)(GRID_SIZE * TILE_SIZE)},
            previewBox,
            {0, 0},
            0.0f,
            WHITE
        );
    }
    else {
        DrawText("1", 725, 255, 36, primaryColor);
        DrawText("2", 785, 255, 36, secondaryColor);
        DrawText("3", 845, 255, 36, successColor);

        DrawText("4", 725, 315, 36, warningColor);
        DrawText("5", 785, 315, 36, primaryColor);
        DrawText("6", 845, 315, 36, secondaryColor);

        DrawText("7", 725, 375, 36, successColor);
        DrawText("8", 785, 375, 36, warningColor);
        DrawText("9", 845, 375, 36, primaryColor);
    }

    DrawText("GOAL:", 690, 475, 21, textColor);
    DrawText("Arrange all tiles", 690, 510, 18, mutedText);
    DrawText("from 1 to 15", 690, 535, 18, mutedText);
    DrawText("empty tile at end", 690, 560, 18, mutedText);

    if (hintTimer > 0.0f) {
        DrawText("HINT ACTIVE!", 690, 590, 20, warningColor);
    }
}

void SlidePuzzleGame::DrawButtons() {
    DrawButton({150, 675, 120, 40}, "MENU", dangerColor, 15);
    DrawButton({285, 675, 120, 40}, "RESET", primaryColor, 15);
    DrawButton({420, 675, 120, 40}, "UNDO", primaryColor, 15);
    DrawButton({555, 675, 120, 40}, "HINT", primaryColor, 15);
    DrawButton({690, 675, 120, 40}, "PAUSE", primaryColor, 15);
    DrawToggleButton({825, 675, 130, 40}, "Sound", soundOn);
}

void SlidePuzzleGame::DrawPauseScreen() {
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, {255, 255, 255, 185});

    Rectangle box = {300, 235, 400, 300};

    DrawRectangleRounded(box, 0.08f, 16, panelColor);
    DrawRectangleRoundedLinesEx(box, 0.08f, 16, 3, warningColor);

    DrawText("PAUSED", 405, 275, 44, warningColor);
    DrawText("Puzzle is stopped", 390, 325, 22, textColor);

    DrawButton({385, 350, 230, 45}, "RESUME", primaryColor);
    DrawButton({385, 410, 230, 45}, "MAIN MENU", dangerColor);
}

void SlidePuzzleGame::DrawWinScreen() {
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, {255, 255, 255, 195});

    Rectangle box = {240, 180, 520, 420};

    DrawRectangleRounded(box, 0.08f, 16, panelColor);
    DrawRectangleRoundedLinesEx(box, 0.08f, 16, 3, successColor);

    DrawText("PUZZLE SOLVED!", 305, 225, 44, successColor);

    int minutes = (int)gameTimer / 60;
    int seconds = (int)gameTimer % 60;

    DrawText(TextFormat("Difficulty: %s", DifficultyText()), 345, 310, 24, warningColor);
    DrawText(TextFormat("Final Score: %d", score), 345, 345, 24, successColor);
    DrawText(TextFormat("Best Score: %d", bestScore), 345, 380, 24, primaryColor);
    DrawText(TextFormat("Moves: %d", moves), 345, 415, 24, secondaryColor);
    DrawText(TextFormat("Time: %02d:%02d", minutes, seconds), 345, 450, 24, textColor);

    DrawButton({350, 520, 140, 45}, "AGAIN", primaryColor);
    DrawButton({510, 520, 140, 45}, "MENU", dangerColor);
}

void SlidePuzzleGame::DrawButton(Rectangle rect, const char* text, Color color, int fontSize) {
    bool hovered = ButtonHovered(rect);

    bool isExit =
        TextIsEqual(text, "EXIT") ||
        TextIsEqual(text, "MENU") ||
        TextIsEqual(text, "MAIN MENU");

    Color base = isExit ? dangerColor : buttonBaseColor;
    Color hover = isExit ? Color{240, 80, 90, 255} : buttonHoverColor;
    Color border = isExit ? Color{150, 20, 35, 255} : buttonBorderColor;
    Color glow = isExit ? Color{255, 120, 130, 255} : buttonGlowColor;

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

void SlidePuzzleGame::DrawToggleButton(Rectangle rect, const char* text, bool enabled) {
    DrawButton(
        rect,
        TextFormat("%s: %s", text, enabled ? "ON" : "OFF"),
        primaryColor,
        14
    );
}

bool SlidePuzzleGame::WantsToExit() const {
    return wantsExit;
}

int SlidePuzzleGame::GetScore() const {
    return score;
}