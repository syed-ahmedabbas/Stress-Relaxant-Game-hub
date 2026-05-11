#include "WordSearchGame.h"
#include <cstdlib>
#include <ctime>
#include <algorithm>
#include <cmath>

WordSearchGame::WordSearchGame() {
    bgTop = {238, 248, 255, 255};
    bgBottom = {255, 255, 255, 255};
    panelColor = {255, 255, 255, 240};

    primaryColor = {0, 105, 220, 255};
    secondaryColor = {80, 170, 255, 255};
    textColor = {20, 35, 55, 255};
    mutedText = {95, 115, 135, 255};

    dangerColor = {220, 60, 70, 255};
    successColor = {0, 155, 110, 255};
    warningColor = {240, 160, 40, 255};

    cellBaseColor = {247, 252, 255, 255};

    buttonBaseColor = {0, 105, 220, 255};
    buttonHoverColor = {25, 135, 245, 255};
    buttonBorderColor = {5, 45, 105, 255};
    buttonGlowColor = {80, 170, 255, 255};
    buttonTextColor = {255, 255, 255, 255};

    state = MENU;
    difficulty = NORMAL;

    selecting = false;
    wantsExit = false;
    soundOn = true;
    paused = false;

    startRow = startCol = endRow = endCol = -1;

    wordsFound = 0;
    score = 0;
    bestScore = 0;
    hintsUsed = 0;
    maxHints = 3;
    combo = 0;
    maxCombo = 0;
    wrongAttempts = 0;

    gameTimer = 0.0f;
    animationTimer = 0.0f;
    cameraShake = 0.0f;
    resultDelayTimer = 0.0f;
    resultPopupDelay = 0.35f;
    autoReturnDelay = 4.0f;
    comboTimer = 0.0f;

    audioReady = false;
    ownsAudio = false;

    clickLoaded = false;
    foundLoaded = false;
    errorLoaded = false;
    winLoaded = false;
    hintLoaded = false;

    srand((unsigned int)time(nullptr));

    if (!IsAudioDeviceReady()) {
        InitAudioDevice();
        ownsAudio = true;
    }

    audioReady = IsAudioDeviceReady();
    LoadGeneratedSounds();

    Reset();
    state = MENU;
}

WordSearchGame::~WordSearchGame() {
    UnloadGeneratedSounds();

    if (ownsAudio && audioReady) {
        CloseAudioDevice();
    }
}

Sound WordSearchGame::CreateTone(float frequency, float duration, float volume) {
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

        if (envelope < 0.0f) {
            envelope = 0.0f;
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

void WordSearchGame::LoadGeneratedSounds() {
    if (!audioReady) return;

    clickSound = CreateTone(520.0f, 0.07f, 0.35f);
    foundSound = CreateTone(950.0f, 0.13f, 0.40f);
    errorSound = CreateTone(170.0f, 0.18f, 0.40f);
    winSound = CreateTone(1250.0f, 0.45f, 0.45f);
    hintSound = CreateTone(780.0f, 0.13f, 0.35f);

    clickLoaded = true;
    foundLoaded = true;
    errorLoaded = true;
    winLoaded = true;
    hintLoaded = true;
}

void WordSearchGame::UnloadGeneratedSounds() {
    if (!audioReady) return;

    if (clickLoaded) UnloadSound(clickSound);
    if (foundLoaded) UnloadSound(foundSound);
    if (errorLoaded) UnloadSound(errorSound);
    if (winLoaded) UnloadSound(winSound);
    if (hintLoaded) UnloadSound(hintSound);

    clickLoaded = false;
    foundLoaded = false;
    errorLoaded = false;
    winLoaded = false;
    hintLoaded = false;
}

void WordSearchGame::PlaySfx(Sound sound, bool loaded) {
    if (!soundOn || !audioReady || !loaded) return;
    PlaySound(sound);
}

void WordSearchGame::StartGame(Difficulty selectedDifficulty) {
    difficulty = selectedDifficulty;
    PlaySfx(clickSound, clickLoaded);
    Reset();
    state = PLAYING;
}

void WordSearchGame::Reset() {
    selecting = false;
    startRow = startCol = endRow = endCol = -1;

    wordsFound = 0;
    score = 0;
    hintsUsed = 0;
    wrongAttempts = 0;
    combo = 0;
    maxCombo = 0;
    comboTimer = 0.0f;

    maxHints = MaxHintsForDifficulty();
    paused = false;

    gameTimer = (float)TimeForDifficulty();
    resultDelayTimer = 0.0f;
    cameraShake = 0.0f;
    wantsExit = false;

    particles.clear();
    InitGrid();
}

int WordSearchGame::WordCountForDifficulty() const {
    if (difficulty == EASY) return 6;
    if (difficulty == NORMAL) return 8;
    return 10;
}

int WordSearchGame::TimeForDifficulty() const {
    if (difficulty == EASY) return 210;
    if (difficulty == NORMAL) return 160;
    return 120;
}

int WordSearchGame::MaxHintsForDifficulty() const {
    if (difficulty == EASY) return 4;
    if (difficulty == NORMAL) return 3;
    return 2;
}

const char* WordSearchGame::DifficultyText() const {
    if (difficulty == EASY) return "EASY";
    if (difficulty == NORMAL) return "MEDIUM";
    return "HARD";
}

void WordSearchGame::TogglePause() {
    paused = !paused;
    PlaySfx(clickSound, clickLoaded);
}

void WordSearchGame::InitGrid() {
    for (int r = 0; r < GRID_SIZE; r++) {
        for (int c = 0; c < GRID_SIZE; c++) {
            grid[r][c].letter = ' ';
            grid[r][c].selected = false;
            grid[r][c].found = false;
            grid[r][c].hint = false;
            grid[r][c].foundColor = successColor;
        }
    }

    std::vector<std::string> wordPool = {
        "CLASS", "OBJECT", "METHOD", "PUBLIC", "PRIVATE",
        "STATIC", "CONST", "VIRTUAL", "INHERIT", "BASE",
        "DERIVED", "MEMBER", "FIELD", "DATA", "ACCESS",
        "SETTER", "GETTER", "POINTER", "VECTOR", "STRING",
        "STACK", "QUEUE", "TEMPLATE", "GENERIC", "TRY",
        "CATCH", "THROW", "FILE", "STREAM", "HEADER",
        "SOURCE", "MAIN", "SCOPE", "DEBUG", "ERROR",
        "SYNTAX", "LOGIC", "LOOP", "WHILE", "RETURN",
        "FLOAT", "DOUBLE", "BOOL", "CHAR", "STRUCT",
        "OPERATOR", "ABSTRACT", "PURE", "ENCAPS", "FUNCTION"
    };

    std::vector<Color> discoveredColors = {
        {0, 125, 95, 255},
        {0, 105, 220, 255},
        {145, 70, 200, 255},
        {210, 95, 20, 255},
        {200, 40, 80, 255},
        {20, 130, 160, 255},
        {105, 100, 220, 255},
        {180, 120, 0, 255},
        {30, 130, 60, 255},
        {190, 60, 150, 255}
    };

    words.clear();

    int targetWords = WordCountForDifficulty();

    while ((int)words.size() < targetWords) {
        int index = GetRandomValue(0, (int)wordPool.size() - 1);
        std::string selected = wordPool[index];

        bool exists = false;

        for (int i = 0; i < (int)words.size(); i++) {
            if (words[i].word == selected) {
                exists = true;
                break;
            }
        }

        if (!exists && (int)selected.length() <= GRID_SIZE) {
            WordEntry entry;
            entry.word = selected;
            entry.found = false;
            entry.color = discoveredColors[words.size() % discoveredColors.size()];

            if (PlaceWord(entry.word, entry.color, entry.cells)) {
                words.push_back(entry);
            }
        }
    }

    FillRandomLetters();
}

bool WordSearchGame::PlaceWord(const std::string& word, Color color, std::vector<std::pair<int, int>>& outCells) {
    const int directions[8][2] = {
        {0, 1}, {0, -1}, {1, 0}, {-1, 0},
        {1, 1}, {1, -1}, {-1, 1}, {-1, -1}
    };

    for (int attempt = 0; attempt < 500; attempt++) {
        int dir = GetRandomValue(0, 7);
        int dr = directions[dir][0];
        int dc = directions[dir][1];

        int row = GetRandomValue(0, GRID_SIZE - 1);
        int col = GetRandomValue(0, GRID_SIZE - 1);

        int endR = row + dr * ((int)word.length() - 1);
        int endC = col + dc * ((int)word.length() - 1);

        if (!IsValidCell(endR, endC)) continue;

        bool canPlace = true;

        for (int i = 0; i < (int)word.length(); i++) {
            int r = row + dr * i;
            int c = col + dc * i;

            if (grid[r][c].letter != ' ' && grid[r][c].letter != word[i]) {
                canPlace = false;
                break;
            }
        }

        if (!canPlace) continue;

        outCells.clear();

        for (int i = 0; i < (int)word.length(); i++) {
            int r = row + dr * i;
            int c = col + dc * i;

            grid[r][c].letter = word[i];
            outCells.push_back({r, c});
        }

        return true;
    }

    return false;
}

void WordSearchGame::FillRandomLetters() {
    const char letters[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";

    for (int r = 0; r < GRID_SIZE; r++) {
        for (int c = 0; c < GRID_SIZE; c++) {
            if (grid[r][c].letter == ' ') {
                grid[r][c].letter = letters[GetRandomValue(0, 25)];
            }
        }
    }
}

std::pair<int, int> WordSearchGame::ScreenToGrid(Vector2 mouse) const {
    int col = (int)((mouse.x - GRID_X) / CELL_SIZE);
    int row = (int)((mouse.y - GRID_Y) / CELL_SIZE);
    return {row, col};
}

bool WordSearchGame::IsValidCell(int row, int col) const {
    return row >= 0 && row < GRID_SIZE && col >= 0 && col < GRID_SIZE;
}

void WordSearchGame::Update() {
    float dt = GetFrameTime();

    animationTimer += dt;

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

    if (state == GAME_WON) {
        resultDelayTimer += dt;

        if (resultDelayTimer >= autoReturnDelay) {
            Reset();
            state = MENU;
        }

        return;
    }

    if (state == PLAYING) {
        if (IsKeyPressed(KEY_P)) {
            TogglePause();
        }

        HandleGameButtons();

        if (paused) return;

        gameTimer -= dt;

        if (comboTimer > 0.0f) {
            comboTimer -= dt;

            if (comboTimer <= 0.0f) {
                combo = 0;
            }
        }

        if (gameTimer <= 0.0f) {
            gameTimer = 0.0f;
            cameraShake = 0.8f;
            Reset();
            state = MENU;
            return;
        }

        UpdateSelection();
    }
}

void WordSearchGame::HandleMenuInput() {
    Rectangle easyBtn = {340, 275, 320, 48};
    Rectangle normalBtn = {340, 340, 320, 48};
    Rectangle hardBtn = {340, 405, 320, 48};
    Rectangle soundBtn = {385, 490, 230, 45};
    Rectangle exitBtn = {410, 550, 180, 42};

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

void WordSearchGame::HandleGameButtons() {
    Rectangle menuBtn = {150, 690, 120, 40};
    Rectangle resetBtn = {285, 690, 120, 40};
    Rectangle hintBtn = {420, 690, 120, 40};
    Rectangle pauseBtn = {555, 690, 120, 40};
    Rectangle soundBtn = {690, 690, 180, 40};

    if (ButtonClicked(menuBtn)) {
        state = MENU;
        PlaySfx(clickSound, clickLoaded);
        return;
    }

    if (ButtonClicked(resetBtn)) {
        StartGame(difficulty);
        return;
    }

    if (ButtonClicked(hintBtn)) {
        UseHint();
        return;
    }

    if (ButtonClicked(pauseBtn)) {
        TogglePause();
        return;
    }

    if (ButtonClicked(soundBtn)) {
        soundOn = !soundOn;
        PlaySfx(clickSound, clickLoaded);
    }
}

void WordSearchGame::UpdateSelection() {
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        auto cell = ScreenToGrid(GetMousePosition());
        int row = cell.first;
        int col = cell.second;

        if (IsValidCell(row, col)) {
            selecting = true;
            startRow = row;
            startCol = col;
            endRow = row;
            endCol = col;

            ClearSelection();
            grid[row][col].selected = true;
        }
    }

    if (selecting && IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
        auto cell = ScreenToGrid(GetMousePosition());
        int row = cell.first;
        int col = cell.second;

        if (IsValidCell(row, col)) {
            endRow = row;
            endCol = col;

            ClearSelection();

            std::vector<std::pair<int, int>> selectedCells;
            GetSelectedCells(selectedCells);

            for (int i = 0; i < (int)selectedCells.size(); i++) {
                int r = selectedCells[i].first;
                int c = selectedCells[i].second;

                grid[r][c].selected = true;
            }
        }
    }

    if (selecting && IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
        CheckSelection();
        ClearSelection();
        selecting = false;
    }
}

void WordSearchGame::ClearSelection() {
    for (int r = 0; r < GRID_SIZE; r++) {
        for (int c = 0; c < GRID_SIZE; c++) {
            grid[r][c].selected = false;
        }
    }
}

void WordSearchGame::GetSelectedCells(std::vector<std::pair<int, int>>& selectedCells) const {
    selectedCells.clear();

    int diffR = endRow - startRow;
    int diffC = endCol - startCol;

    bool validLine = false;

    if (diffR == 0) validLine = true;
    else if (diffC == 0) validLine = true;
    else if (std::abs(diffR) == std::abs(diffC)) validLine = true;

    if (!validLine) return;

    int stepR = 0;
    int stepC = 0;

    if (diffR > 0) stepR = 1;
    if (diffR < 0) stepR = -1;

    if (diffC > 0) stepC = 1;
    if (diffC < 0) stepC = -1;

    int steps = std::max(std::abs(diffR), std::abs(diffC));

    for (int i = 0; i <= steps; i++) {
        int r = startRow + stepR * i;
        int c = startCol + stepC * i;

        if (IsValidCell(r, c)) {
            selectedCells.push_back({r, c});
        }
    }
}

void WordSearchGame::CheckSelection() {
    std::vector<std::pair<int, int>> selectedCells;
    GetSelectedCells(selectedCells);

    if (selectedCells.empty()) {
        wrongAttempts++;
        combo = 0;
        cameraShake = 0.25f;
        PlaySfx(errorSound, errorLoaded);
        return;
    }

    std::string forward = "";
    std::string backward = "";

    for (int i = 0; i < (int)selectedCells.size(); i++) {
        int r = selectedCells[i].first;
        int c = selectedCells[i].second;

        forward += grid[r][c].letter;
    }

    for (int i = (int)selectedCells.size() - 1; i >= 0; i--) {
        int r = selectedCells[i].first;
        int c = selectedCells[i].second;

        backward += grid[r][c].letter;
    }

    bool foundWord = false;

    for (int i = 0; i < (int)words.size(); i++) {
        if (words[i].found) continue;

        if (forward == words[i].word || backward == words[i].word) {
            words[i].found = true;
            wordsFound++;

            combo++;
            comboTimer = 8.0f;

            if (combo > maxCombo) {
                maxCombo = combo;
            }

            score += 100 + (int)words[i].word.length() * 5 + combo * 20;

            for (int j = 0; j < (int)selectedCells.size(); j++) {
                int r = selectedCells[j].first;
                int c = selectedCells[j].second;

                grid[r][c].found = true;
                grid[r][c].hint = false;
                grid[r][c].foundColor = words[i].color;
            }

            Vector2 particlePos = {
                (float)(GRID_X + selectedCells[0].second * CELL_SIZE + CELL_SIZE / 2),
                (float)(GRID_Y + selectedCells[0].first * CELL_SIZE + CELL_SIZE / 2)
            };

            SpawnParticles(particlePos, words[i].color, 35);
            PlaySfx(foundSound, foundLoaded);

            foundWord = true;

            if (wordsFound == (int)words.size()) {
                ApplyWinBonus();
                state = GAME_WON;
                resultDelayTimer = 0.0f;

                SpawnParticles({500, 350}, successColor, 120);
                PlaySfx(winSound, winLoaded);
            }

            break;
        }
    }

    if (!foundWord) {
        wrongAttempts++;
        combo = 0;

        score -= 15;

        if (score < 0) {
            score = 0;
        }

        cameraShake = 0.25f;
        PlaySfx(errorSound, errorLoaded);
    }
}

void WordSearchGame::UseHint() {
    if (state != PLAYING || paused) return;

    if (hintsUsed >= maxHints) {
        cameraShake = 0.25f;
        PlaySfx(errorSound, errorLoaded);
        return;
    }

    for (int i = 0; i < (int)words.size(); i++) {
        if (!words[i].found && !words[i].cells.empty()) {
            int r = words[i].cells[0].first;
            int c = words[i].cells[0].second;

            grid[r][c].hint = true;
            hintsUsed++;

            score -= 25;

            if (score < 0) {
                score = 0;
            }

            SpawnParticles(
                {
                    (float)(GRID_X + c * CELL_SIZE + CELL_SIZE / 2),
                    (float)(GRID_Y + r * CELL_SIZE + CELL_SIZE / 2)
                },
                warningColor,
                25
            );

            PlaySfx(hintSound, hintLoaded);
            return;
        }
    }
}

void WordSearchGame::ApplyWinBonus() {
    score += (int)gameTimer * 2;
    score += maxCombo * 50;
    score -= hintsUsed * 40;
    score -= wrongAttempts * 20;

    if (score < 0) {
        score = 0;
    }

    if (score > bestScore) {
        bestScore = score;
    }
}

void WordSearchGame::SpawnParticles(Vector2 pos, Color color, int count) {
    for (int i = 0; i < count; i++) {
        Particle p;

        p.position = pos;
        p.velocity = {
            (float)GetRandomValue(-130, 130),
            (float)GetRandomValue(-160, -30)
        };

        p.radius = (float)GetRandomValue(3, 7);
        p.life = (float)GetRandomValue(40, 95) / 100.0f;
        p.color = color;

        particles.push_back(p);
    }
}

void WordSearchGame::UpdateParticles() {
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

bool WordSearchGame::ButtonClicked(Rectangle rect) const {
    return CheckCollisionPointRec(GetMousePosition(), rect) &&
           IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
}

bool WordSearchGame::ButtonHovered(Rectangle rect) const {
    return CheckCollisionPointRec(GetMousePosition(), rect);
}

void WordSearchGame::Draw() {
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
        DrawGrid();
        DrawWordList();
        DrawAdvancedStats();
        DrawButtons();

        if (paused) {
            DrawPauseScreen();
        }

        if (state == GAME_WON && resultDelayTimer >= resultPopupDelay) {
            DrawWinScreen();
        }
    }

    EndMode2D();
}

void WordSearchGame::DrawBackground() {
    DrawRectangleGradientV(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, bgTop, bgBottom);

    DrawCircleGradient(140, 120, 190, Fade(primaryColor, 0.14f), Fade(primaryColor, 0.0f));
    DrawCircleGradient(860, 620, 230, Fade(secondaryColor, 0.12f), Fade(secondaryColor, 0.0f));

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

void WordSearchGame::DrawTopPanel() {
    Rectangle top = {70, 25, 860, 82};

    DrawRectangleRounded(top, 0.10f, 16, panelColor);
    DrawRectangleRoundedLinesEx(top, 0.10f, 16, 2, Fade(primaryColor, 0.5f));

    DrawText("WORD SEARCH", 95, 43, 32, textColor);

    if (state == MENU) {
        DrawText("Select difficulty and start the game", 95, 76, 17, mutedText);

        DrawText(TextFormat("Score: %d", score), 700, 43, 18, primaryColor);
        DrawText(TextFormat("Best: %d", bestScore), 700, 73, 17, successColor);

        DrawText("OOP WORDS", 815, 58, 18, secondaryColor);
    }
    else {
        DrawText(
            TextFormat("Difficulty: %s | Drag letters in a straight line", DifficultyText()),
            95,
            76,
            17,
            mutedText
        );

        int minutes = (int)gameTimer / 60;
        int seconds = (int)gameTimer % 60;

        DrawText(TextFormat("Found: %d/%d", wordsFound, (int)words.size()), 620, 42, 18, primaryColor);
        DrawText(TextFormat("Score: %d", score), 620, 72, 18, successColor);

        DrawText(TextFormat("Time: %02d:%02d", minutes, seconds), 770, 42, 18, warningColor);
        DrawText(TextFormat("Hints: %d/%d", hintsUsed, maxHints), 770, 72, 18, secondaryColor);
    }
}

void WordSearchGame::DrawMenu() {
    Rectangle box = {250, 145, 500, 475};

    DrawRectangleRounded(box, 0.08f, 16, panelColor);
    DrawRectangleRoundedLinesEx(box, 0.08f, 16, 3, Fade(primaryColor, 0.45f));

    DrawText(
        "SELECT DIFFICULTY",
        500 - MeasureText("SELECT DIFFICULTY", 32) / 2,
        180,
        32,
        textColor
    );

    DrawText(
        "Find OOP and C++ words",
        500 - MeasureText("Find OOP and C++ words", 18) / 2,
        220,
        18,
        mutedText
    );

    DrawButton({340, 275, 320, 48}, "EASY MODE", primaryColor, 16);
    DrawButton({340, 340, 320, 48}, "MEDIUM MODE", primaryColor, 16);
    DrawButton({340, 405, 320, 48}, "HARD MODE", primaryColor, 16);

    DrawToggleButton({385, 490, 230, 45}, "Sound", soundOn);
    DrawButton({410, 550, 180, 42}, "EXIT", dangerColor, 16);

    DrawText(
        "Bright White + Blue Theme | Clean Buttons",
        500 - MeasureText("Bright White + Blue Theme | Clean Buttons", 14) / 2,
        595,
        14,
        primaryColor
    );
}

void WordSearchGame::DrawGrid() {
    for (int r = 0; r < GRID_SIZE; r++) {
        for (int c = 0; c < GRID_SIZE; c++) {
            int x = GRID_X + c * CELL_SIZE;
            int y = GRID_Y + r * CELL_SIZE;

            Color cellColor = cellBaseColor;
            Color borderColor = Fade(primaryColor, 0.25f);
            Color letterColor = textColor;

            if (grid[r][c].found) {
                cellColor = grid[r][c].foundColor;
                letterColor = WHITE;
                borderColor = Fade(BLACK, 0.35f);
            }

            if (grid[r][c].hint) {
                cellColor = {255, 246, 225, 255};
                borderColor = warningColor;
                letterColor = textColor;
            }

            if (grid[r][c].selected) {
                cellColor = primaryColor;
                letterColor = WHITE;
                borderColor = buttonBorderColor;
            }

            Rectangle cellRect = {
                (float)x,
                (float)y,
                (float)CELL_SIZE - 3,
                (float)CELL_SIZE - 3
            };

            DrawRectangleRounded(cellRect, 0.12f, 8, cellColor);
            DrawRectangleRoundedLinesEx(cellRect, 0.12f, 8, 2, borderColor);

            char letterText[2] = {grid[r][c].letter, '\0'};
            int fontSize = 23;
            int tw = MeasureText(letterText, fontSize);

            DrawText(
                letterText,
                x + CELL_SIZE / 2 - tw / 2,
                y + CELL_SIZE / 2 - fontSize / 2,
                fontSize,
                letterColor
            );
        }
    }
}

void WordSearchGame::DrawWordList() {
    int panelX = 610;
    int panelY = 145;
    int panelW = 340;
    int panelH = 470;

    Rectangle panel = {(float)panelX, (float)panelY, (float)panelW, (float)panelH};

    DrawRectangleRounded(panel, 0.08f, 12, panelColor);
    DrawRectangleRoundedLinesEx(panel, 0.08f, 12, 2, Fade(primaryColor, 0.35f));

    DrawText("FIND THESE WORDS", panelX + 55, panelY + 25, 22, textColor);

    int y = panelY + 70;

    for (int i = 0; i < (int)words.size(); i++) {
        Color color = words[i].found ? words[i].color : primaryColor;

        DrawText(words[i].word.c_str(), panelX + 45, y, 23, color);

        if (words[i].found) {
            int textWidth = MeasureText(words[i].word.c_str(), 23);

            DrawLineEx(
                {(float)panelX + 45, (float)y + 14},
                {(float)panelX + 45 + textWidth, (float)y + 14},
                3.0f,
                words[i].color
            );

            DrawRectangleRounded(
                {(float)panelX + 205, (float)y - 1, 75, 24},
                0.35f,
                10,
                words[i].color
            );

            DrawText("FOUND", panelX + 218, y + 4, 14, WHITE);
        }

        y += 36;
    }
}

void WordSearchGame::DrawAdvancedStats() {
    Rectangle box = {610, 630, 340, 45};

    DrawRectangleRounded(box, 0.18f, 10, panelColor);
    DrawRectangleRoundedLinesEx(box, 0.18f, 10, 2, Fade(primaryColor, 0.35f));

    DrawText(TextFormat("Combo: x%d", combo), 628, 645, 15, secondaryColor);
    DrawText(TextFormat("Best: %d", bestScore), 735, 645, 15, successColor);
    DrawText(TextFormat("Wrong: %d", wrongAttempts), 840, 645, 15, dangerColor);
}

void WordSearchGame::DrawButtons() {
    DrawButton({150, 690, 120, 40}, "MENU", dangerColor, 16);
    DrawButton({285, 690, 120, 40}, "RESET", primaryColor, 16);
    DrawButton({420, 690, 120, 40}, TextFormat("HINT %d/%d", hintsUsed, maxHints), primaryColor, 14);
    DrawButton({555, 690, 120, 40}, paused ? "RESUME" : "PAUSE", primaryColor, 15);
    DrawToggleButton({690, 690, 180, 40}, "Sound", soundOn);
}

void WordSearchGame::DrawPauseScreen() {
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, {255, 255, 255, 185});

    Rectangle box = {300, 250, 400, 230};

    DrawRectangleRounded(box, 0.08f, 16, panelColor);
    DrawRectangleRoundedLinesEx(box, 0.08f, 16, 3, warningColor);

    DrawText("PAUSED", 405, 285, 44, warningColor);
    DrawText("Click PAUSE again or press P", 345, 365, 22, textColor);
    DrawText("Your timer is stopped", 390, 405, 20, mutedText);
}

void WordSearchGame::DrawWinScreen() {
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, {255, 255, 255, 195});

    Rectangle box = {235, 185, 530, 430};

    DrawRectangleRounded(box, 0.08f, 16, panelColor);
    DrawRectangleRoundedLinesEx(box, 0.08f, 16, 3, successColor);

    DrawText("YOU FOUND ALL!", 295, 225, 42, successColor);

    DrawText(TextFormat("Final Score: %d", score), 345, 310, 25, textColor);
    DrawText(TextFormat("Best Score: %d", bestScore), 345, 345, 25, primaryColor);
    DrawText(TextFormat("Max Combo: x%d", maxCombo), 345, 380, 25, secondaryColor);
    DrawText(TextFormat("Hints Used: %d/%d", hintsUsed, maxHints), 345, 415, 24, warningColor);
    DrawText(TextFormat("Wrong Attempts: %d", wrongAttempts), 345, 450, 24, dangerColor);
    DrawText(TextFormat("Time Bonus Added: %d", (int)gameTimer * 2), 345, 485, 22, successColor);

    int remaining = (int)(autoReturnDelay - resultDelayTimer) + 1;

    if (remaining < 0) {
        remaining = 0;
    }

    DrawText(TextFormat("Returning to menu in %d...", remaining), 335, 545, 22, textColor);
}

void WordSearchGame::DrawButton(Rectangle rect, const char* text, Color accentColor, int fontSize) {
    bool hovered = ButtonHovered(rect);

    bool isDanger =
        TextIsEqual(text, "EXIT") ||
        TextIsEqual(text, "MENU") ||
        TextIsEqual(text, "MAIN MENU") ||
        TextIsEqual(text, "BACK TO MENU");

    Color base = isDanger ? dangerColor : buttonBaseColor;
    Color hover = isDanger ? Color{240, 80, 90, 255} : buttonHoverColor;
    Color border = isDanger ? Color{150, 20, 35, 255} : buttonBorderColor;
    Color glow = isDanger ? Color{255, 120, 130, 255} : buttonGlowColor;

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

void WordSearchGame::DrawToggleButton(Rectangle rect, const char* text, bool enabled) {
    DrawButton(
        rect,
        TextFormat("%s: %s", text, enabled ? "ON" : "OFF"),
        enabled ? primaryColor : dangerColor,
        16
    );
}

bool WordSearchGame::WantsToExit() const {
    return wantsExit;
}

int WordSearchGame::GetScore() const {
    return score;
}