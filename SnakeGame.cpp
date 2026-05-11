#include "SnakeGame.h"
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <algorithm>
#include <cstring>

SnakeGame::SnakeGame() {
    bgTop          = {238, 248, 255, 255};
    bgBottom       = {255, 255, 255, 255};
    panelColor     = {255, 255, 255, 240};

    primaryColor   = {0, 105, 220, 255};
    secondaryColor = {80, 170, 255, 255};

    snakeColor     = {0, 155, 110, 255};
    foodColor      = {220, 60, 70, 255};

    textColor      = {20, 35, 55, 255};
    mutedText      = {95, 115, 135, 255};

    dangerColor    = {220, 60, 70, 255};
    successColor   = {0, 155, 110, 255};
    warningColor   = {240, 160, 40, 255};

    boardColor     = {247, 252, 255, 255};
    gridLineColor  = {0, 105, 220, 255};

    buttonBaseColor   = {0, 105, 220, 255};
    buttonHoverColor  = {25, 135, 245, 255};
    buttonBorderColor = {5, 45, 105, 255};
    buttonGlowColor   = {80, 170, 255, 255};
    buttonTextColor   = {255, 255, 255, 255};

    state = MENU;
    difficulty = NORMAL;

    score = 0;
    bestScore = 0;
    level = 1;
    foodsEaten = 0;

    running = false;
    wantsExit = false;
    soundOn = true;

    goldenFoodActive = false;
    shieldActive = false;
    doubleScoreActive = false;
    ghostActive = false;

    activePower = POWER_NONE;
    powerTimer = 0.0f;
    powerSpawnCooldown = 7.0f;

    powerUp.active = false;
    powerUp.type = POWER_NONE;
    powerUp.position = {0, 0};
    powerUp.spawnTimer = 0.0f;

    goldenFood = {0, 0};
    goldenFoodTimer = 0.0f;

    lastUpdateTime = 0.0;
    baseMoveInterval = 0.12f;
    moveInterval = baseMoveInterval;

    gameTimer = 0.0f;
    animationTimer = 0.0f;
    cameraShake = 0.0f;

    audioReady = false;
    ownsAudio = false;

    eatLoaded = false;
    clickLoaded = false;
    gameOverLoaded = false;
    powerLoaded = false;
    levelLoaded = false;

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

SnakeGame::~SnakeGame() {
    UnloadGeneratedSounds();

    if (ownsAudio && audioReady) {
        CloseAudioDevice();
    }
}

Sound SnakeGame::CreateTone(float frequency, float duration, float volume) {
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

void SnakeGame::LoadGeneratedSounds() {
    if (!audioReady) return;

    eatSound = CreateTone(850.0f, 0.08f, 0.35f);
    clickSound = CreateTone(520.0f, 0.07f, 0.35f);
    gameOverSound = CreateTone(160.0f, 0.35f, 0.45f);
    powerSound = CreateTone(1150.0f, 0.18f, 0.40f);
    levelSound = CreateTone(1400.0f, 0.25f, 0.42f);

    eatLoaded = true;
    clickLoaded = true;
    gameOverLoaded = true;
    powerLoaded = true;
    levelLoaded = true;
}

void SnakeGame::UnloadGeneratedSounds() {
    if (!audioReady) return;

    if (eatLoaded) UnloadSound(eatSound);
    if (clickLoaded) UnloadSound(clickSound);
    if (gameOverLoaded) UnloadSound(gameOverSound);
    if (powerLoaded) UnloadSound(powerSound);
    if (levelLoaded) UnloadSound(levelSound);

    eatLoaded = false;
    clickLoaded = false;
    gameOverLoaded = false;
    powerLoaded = false;
    levelLoaded = false;
}

void SnakeGame::PlaySfx(Sound sound, bool loaded) {
    if (!soundOn || !audioReady || !loaded) return;
    PlaySound(sound);
}

void SnakeGame::StartGame(Difficulty selectedDifficulty) {
    difficulty = selectedDifficulty;

    if (difficulty == EASY) {
        baseMoveInterval = 0.17f;
    }
    else if (difficulty == NORMAL) {
        baseMoveInterval = 0.11f;
    }
    else if (difficulty == HARD) {
        baseMoveInterval = 0.085f;
    }
    else {
        baseMoveInterval = 0.065f;
    }

    PlaySfx(clickSound, clickLoaded);
    Reset();
    state = PLAYING;
}

void SnakeGame::Reset() {
    snake.body.clear();

    snake.body.push_back({6, 9});
    snake.body.push_back({5, 9});
    snake.body.push_back({4, 9});

    snake.direction = {1, 0};
    snake.addSegment = false;

    score = 0;
    running = false;
    wantsExit = false;

    lastUpdateTime = 0.0;
    moveInterval = baseMoveInterval;
    gameTimer = 0.0f;
    cameraShake = 0.0f;

    ResetAdvancedSystems();

    food = GenerateRandomFood();
    GenerateObstacles();
}

void SnakeGame::ResetAdvancedSystems() {
    level = 1;
    foodsEaten = 0;

    activePower = POWER_NONE;
    powerTimer = 0.0f;
    powerSpawnCooldown = 6.0f;

    powerUp.active = false;
    powerUp.type = POWER_NONE;
    powerUp.position = {0, 0};
    powerUp.spawnTimer = 0.0f;

    goldenFoodActive = false;
    goldenFoodTimer = 0.0f;

    shieldActive = false;
    doubleScoreActive = false;
    ghostActive = false;

    obstacles.clear();
    particles.clear();
}

bool SnakeGame::EventTriggered(double interval) {
    double currentTime = GetTime();

    if (currentTime - lastUpdateTime >= interval) {
        lastUpdateTime = currentTime;
        return true;
    }

    return false;
}

bool SnakeGame::ElementInSnake(Vector2 position) const {
    for (int i = 0; i < (int)snake.body.size(); i++) {
        if ((int)snake.body[i].x == (int)position.x &&
            (int)snake.body[i].y == (int)position.y) {
            return true;
        }
    }

    return false;
}

bool SnakeGame::ElementInObstacles(Vector2 position) const {
    for (int i = 0; i < (int)obstacles.size(); i++) {
        if ((int)obstacles[i].x == (int)position.x &&
            (int)obstacles[i].y == (int)position.y) {
            return true;
        }
    }

    return false;
}

bool SnakeGame::IsBlockedCell(Vector2 position) const {
    return ElementInSnake(position) || ElementInObstacles(position);
}

Vector2 SnakeGame::GenerateRandomFood() {
    Vector2 position;

    do {
        position.x = (float)GetRandomValue(0, CELL_COUNT - 1);
        position.y = (float)GetRandomValue(0, CELL_COUNT - 1);
    } while (IsBlockedCell(position));

    return position;
}

void SnakeGame::GenerateObstacles() {
    obstacles.clear();

    int obstacleCount = 0;

    if (difficulty == EASY) {
        obstacleCount = 0;
    }
    else if (difficulty == NORMAL) {
        obstacleCount = 3 + level / 2;
    }
    else if (difficulty == HARD) {
        obstacleCount = 10 + level;
    }
    else {
        obstacleCount = 14 + level;
    }

    if (obstacleCount > 28) {
        obstacleCount = 28;
    }

    for (int i = 0; i < obstacleCount; i++) {
        Vector2 pos;

        do {
            pos.x = (float)GetRandomValue(1, CELL_COUNT - 2);
            pos.y = (float)GetRandomValue(1, CELL_COUNT - 2);
        } while (
            IsBlockedCell(pos) ||
            ((int)pos.x >= 3 && (int)pos.x <= 8 && (int)pos.y >= 7 && (int)pos.y <= 11)
        );

        obstacles.push_back(pos);
    }
}

void SnakeGame::Update() {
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
        UpdateMenu();
    }
    else if (state == PLAYING) {
        UpdatePlaying();
    }
    else if (state == PAUSED) {
        UpdatePaused();
    }
    else if (state == GAME_OVER) {
        UpdateGameOver();
    }
}

void SnakeGame::UpdateMenu() {
    Rectangle easyBtn = {340, 265, 320, 48};
    Rectangle normalBtn = {340, 325, 320, 48};
    Rectangle hardBtn = {340, 385, 320, 48};
    Rectangle extremeBtn = {340, 445, 320, 48};
    Rectangle soundBtn = {385, 515, 230, 45};
    Rectangle exitBtn = {410, 575, 180, 42};

    if (ButtonClicked(easyBtn)) StartGame(EASY);
    if (ButtonClicked(normalBtn)) StartGame(NORMAL);
    if (ButtonClicked(hardBtn)) StartGame(HARD);
    if (ButtonClicked(extremeBtn)) StartGame(EXTREME);

    if (ButtonClicked(soundBtn)) {
        soundOn = !soundOn;
        PlaySfx(clickSound, clickLoaded);
    }

    if (ButtonClicked(exitBtn)) {
        wantsExit = true;
        PlaySfx(clickSound, clickLoaded);
    }
}

void SnakeGame::UpdatePlaying() {
    float dt = GetFrameTime();

    gameTimer += dt;

    UpdatePowerUp(dt);
    UpdateGoldenFood(dt);

    HandleGameButtons();
    HandleGameInput();

    if (running) {
        if (EventTriggered(moveInterval)) {
            UpdateSnake();
            CheckFoodCollision();
            CheckGoldenFoodCollision();
            CheckPowerUpCollision();
            CheckObstacleCollision();
            CheckWallCollision();
            CheckTailCollision();
        }
    }
}

void SnakeGame::UpdatePaused() {
    Rectangle resumeBtn = {385, 355, 230, 45};
    Rectangle menuBtn = {385, 415, 230, 45};

    if (ButtonClicked(resumeBtn)) {
        state = PLAYING;
        PlaySfx(clickSound, clickLoaded);
    }

    if (ButtonClicked(menuBtn)) {
        state = MENU;
        PlaySfx(clickSound, clickLoaded);
    }
}

void SnakeGame::UpdateGameOver() {
    Rectangle againBtn = {350, 500, 140, 45};
    Rectangle menuBtn = {510, 500, 140, 45};

    if (ButtonClicked(againBtn)) {
        Reset();
        state = PLAYING;
        PlaySfx(clickSound, clickLoaded);
    }

    if (ButtonClicked(menuBtn)) {
        state = MENU;
        PlaySfx(clickSound, clickLoaded);
    }
}

void SnakeGame::HandleGameButtons() {
    Rectangle menuBtn = {220, 675, 145, 40};
    Rectangle resetBtn = {380, 675, 145, 40};
    Rectangle pauseBtn = {540, 675, 145, 40};
    Rectangle soundBtn = {700, 675, 180, 40};

    if (ButtonClicked(menuBtn)) {
        state = MENU;
        PlaySfx(clickSound, clickLoaded);
    }

    if (ButtonClicked(resetBtn)) {
        Reset();
        PlaySfx(clickSound, clickLoaded);
    }

    if (ButtonClicked(pauseBtn)) {
        state = PAUSED;
        PlaySfx(clickSound, clickLoaded);
    }

    if (ButtonClicked(soundBtn)) {
        soundOn = !soundOn;
        PlaySfx(clickSound, clickLoaded);
    }
}

void SnakeGame::HandleGameInput() {
    if ((IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) && snake.direction.y != 1) {
        snake.direction = {0, -1};
        running = true;
    }
    else if ((IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) && snake.direction.y != -1) {
        snake.direction = {0, 1};
        running = true;
    }
    else if ((IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) && snake.direction.x != 1) {
        snake.direction = {-1, 0};
        running = true;
    }
    else if ((IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) && snake.direction.x != -1) {
        snake.direction = {1, 0};
        running = true;
    }
}

void SnakeGame::UpdateSnake() {
    Vector2 newHead = {
        snake.body[0].x + snake.direction.x,
        snake.body[0].y + snake.direction.y
    };

    snake.body.push_front(newHead);

    if (snake.addSegment) {
        snake.addSegment = false;
    }
    else {
        snake.body.pop_back();
    }
}

void SnakeGame::CheckFoodCollision() {
    if ((int)snake.body[0].x == (int)food.x &&
        (int)snake.body[0].y == (int)food.y) {

        Vector2 particlePos = {
            OFFSET_X + food.x * CELL_SIZE + CELL_SIZE / 2.0f,
            OFFSET_Y + food.y * CELL_SIZE + CELL_SIZE / 2.0f
        };

        SpawnParticles(particlePos, foodColor, 24);

        food = GenerateRandomFood();
        snake.addSegment = true;

        foodsEaten++;

        int addScore = 10;

        if (doubleScoreActive) {
            addScore *= 2;
        }

        score += addScore;

        if (score > bestScore) {
            bestScore = score;
        }

        if (foodsEaten % 5 == 0) {
            level++;

            if (moveInterval > 0.045f) {
                moveInterval -= 0.008f;
            }

            GenerateObstacles();
            SpawnParticles({500, 360}, warningColor, 60);
            PlaySfx(levelSound, levelLoaded);
        }
        else {
            if (moveInterval > 0.045f) {
                moveInterval -= 0.003f;
            }

            PlaySfx(eatSound, eatLoaded);
        }
    }
}

void SnakeGame::SpawnGoldenFood() {
    goldenFoodActive = true;

    do {
        goldenFood.x = (float)GetRandomValue(0, CELL_COUNT - 1);
        goldenFood.y = (float)GetRandomValue(0, CELL_COUNT - 1);
    } while (
        IsBlockedCell(goldenFood) ||
        ((int)goldenFood.x == (int)food.x && (int)goldenFood.y == (int)food.y)
    );

    goldenFoodTimer = 6.0f;
}

void SnakeGame::UpdateGoldenFood(float dt) {
    if (!goldenFoodActive) {
        if (GetRandomValue(0, 700) == 1) {
            SpawnGoldenFood();
        }

        return;
    }

    goldenFoodTimer -= dt;

    if (goldenFoodTimer <= 0.0f) {
        goldenFoodActive = false;
    }
}

void SnakeGame::CheckGoldenFoodCollision() {
    if (!goldenFoodActive) return;

    Vector2 head = snake.body[0];

    if ((int)head.x == (int)goldenFood.x &&
        (int)head.y == (int)goldenFood.y) {

        int addScore = doubleScoreActive ? 100 : 50;
        score += addScore;

        if (score > bestScore) {
            bestScore = score;
        }

        snake.addSegment = true;

        Vector2 particlePos = {
            OFFSET_X + goldenFood.x * CELL_SIZE + CELL_SIZE / 2.0f,
            OFFSET_Y + goldenFood.y * CELL_SIZE + CELL_SIZE / 2.0f
        };

        SpawnParticles(particlePos, warningColor, 45);
        goldenFoodActive = false;

        PlaySfx(eatSound, eatLoaded);
    }
}

void SnakeGame::SpawnPowerUp() {
    powerUp.active = true;

    int randomPower = GetRandomValue(1, 4);
    powerUp.type = (PowerType)randomPower;

    do {
        powerUp.position.x = (float)GetRandomValue(0, CELL_COUNT - 1);
        powerUp.position.y = (float)GetRandomValue(0, CELL_COUNT - 1);
    } while (
        IsBlockedCell(powerUp.position) ||
        ((int)powerUp.position.x == (int)food.x && (int)powerUp.position.y == (int)food.y)
    );

    powerUp.spawnTimer = 7.0f;
}

void SnakeGame::UpdatePowerUp(float dt) {
    if (activePower != POWER_NONE) {
        powerTimer -= dt;

        if (powerTimer <= 0.0f) {
            EndPowerUp();
        }
    }

    if (!powerUp.active) {
        powerSpawnCooldown -= dt;

        if (powerSpawnCooldown <= 0.0f) {
            SpawnPowerUp();
        }

        return;
    }

    powerUp.spawnTimer -= dt;

    if (powerUp.spawnTimer <= 0.0f) {
        powerUp.active = false;
        powerSpawnCooldown = (float)GetRandomValue(7, 12);
    }
}

void SnakeGame::ApplyPowerUp(PowerType type) {
    EndPowerUp();

    activePower = type;
    powerTimer = 7.0f;

    if (type == POWER_SHIELD) {
        shieldActive = true;
    }
    else if (type == POWER_SLOW) {
        moveInterval += 0.06f;
    }
    else if (type == POWER_DOUBLE_SCORE) {
        doubleScoreActive = true;
    }
    else if (type == POWER_GHOST) {
        ghostActive = true;
    }
}

void SnakeGame::EndPowerUp() {
    if (activePower == POWER_SLOW) {
        moveInterval = baseMoveInterval;

        float speedBonus = foodsEaten * 0.003f;

        if (moveInterval - speedBonus > 0.045f) {
            moveInterval -= speedBonus;
        }
    }

    shieldActive = false;
    doubleScoreActive = false;
    ghostActive = false;

    activePower = POWER_NONE;
    powerTimer = 0.0f;
}

void SnakeGame::CheckPowerUpCollision() {
    if (!powerUp.active) return;

    Vector2 head = snake.body[0];

    if ((int)head.x == (int)powerUp.position.x &&
        (int)head.y == (int)powerUp.position.y) {

        ApplyPowerUp(powerUp.type);

        Vector2 particlePos = {
            OFFSET_X + powerUp.position.x * CELL_SIZE + CELL_SIZE / 2.0f,
            OFFSET_Y + powerUp.position.y * CELL_SIZE + CELL_SIZE / 2.0f
        };

        SpawnParticles(particlePos, PowerColor(powerUp.type), 35);

        powerUp.active = false;
        powerSpawnCooldown = (float)GetRandomValue(7, 12);

        PlaySfx(powerSound, powerLoaded);
    }
}

void SnakeGame::CheckObstacleCollision() {
    if (ghostActive) return;

    Vector2 head = snake.body[0];

    for (int i = 0; i < (int)obstacles.size(); i++) {
        if ((int)head.x == (int)obstacles[i].x &&
            (int)head.y == (int)obstacles[i].y) {

            if (shieldActive) {
                shieldActive = false;
                activePower = POWER_NONE;

                obstacles.erase(obstacles.begin() + i);

                cameraShake = 0.45f;
                PlaySfx(gameOverSound, gameOverLoaded);
                return;
            }

            GameOver();
            return;
        }
    }
}

void SnakeGame::CheckWallCollision() {
    bool wallHit =
        snake.body[0].x < 0 || snake.body[0].x >= CELL_COUNT ||
        snake.body[0].y < 0 || snake.body[0].y >= CELL_COUNT;

    if (!wallHit) return;

    if (ghostActive) {
        if (snake.body[0].x < 0) snake.body[0].x = CELL_COUNT - 1;
        if (snake.body[0].x >= CELL_COUNT) snake.body[0].x = 0;
        if (snake.body[0].y < 0) snake.body[0].y = CELL_COUNT - 1;
        if (snake.body[0].y >= CELL_COUNT) snake.body[0].y = 0;
        return;
    }

    if (shieldActive) {
        shieldActive = false;
        activePower = POWER_NONE;
        cameraShake = 0.45f;

        if (snake.body[0].x < 0) snake.body[0].x = 0;
        if (snake.body[0].x >= CELL_COUNT) snake.body[0].x = CELL_COUNT - 1;
        if (snake.body[0].y < 0) snake.body[0].y = 0;
        if (snake.body[0].y >= CELL_COUNT) snake.body[0].y = CELL_COUNT - 1;

        PlaySfx(gameOverSound, gameOverLoaded);
        return;
    }

    GameOver();
}

void SnakeGame::CheckTailCollision() {
    if (ghostActive) return;

    Vector2 head = snake.body[0];

    for (int i = 1; i < (int)snake.body.size(); i++) {
        if ((int)head.x == (int)snake.body[i].x &&
            (int)head.y == (int)snake.body[i].y) {

            if (shieldActive) {
                shieldActive = false;
                activePower = POWER_NONE;

                if (snake.body.size() > 4) {
                    snake.body.pop_back();
                    snake.body.pop_back();
                }

                cameraShake = 0.45f;
                PlaySfx(gameOverSound, gameOverLoaded);
                return;
            }

            GameOver();
            return;
        }
    }
}

void SnakeGame::GameOver() {
    running = false;
    state = GAME_OVER;
    cameraShake = 0.8f;
    PlaySfx(gameOverSound, gameOverLoaded);
}

void SnakeGame::SpawnParticles(Vector2 pos, Color color, int count) {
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

void SnakeGame::UpdateParticles() {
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

bool SnakeGame::ButtonClicked(Rectangle rect) const {
    return CheckCollisionPointRec(GetMousePosition(), rect) &&
           IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
}

bool SnakeGame::ButtonHovered(Rectangle rect) const {
    return CheckCollisionPointRec(GetMousePosition(), rect);
}

const char* SnakeGame::DifficultyText() const {
    if (difficulty == EASY) return "EASY";
    if (difficulty == NORMAL) return "MEDIUM";
    if (difficulty == HARD) return "HARD";
    return "EXTREME";
}

const char* SnakeGame::PowerText(PowerType type) const {
    if (type == POWER_SHIELD) return "SHIELD";
    if (type == POWER_SLOW) return "SLOW";
    if (type == POWER_DOUBLE_SCORE) return "2X";
    if (type == POWER_GHOST) return "GHOST";
    return "NONE";
}

Color SnakeGame::PowerColor(PowerType type) const {
    if (type == POWER_SHIELD) return primaryColor;
    if (type == POWER_SLOW) return secondaryColor;
    if (type == POWER_DOUBLE_SCORE) return warningColor;
    if (type == POWER_GHOST) return {190, 60, 150, 255};
    return WHITE;
}

void SnakeGame::Draw() {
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
        DrawObstacles();
        DrawFood();
        DrawGoldenFood();
        DrawPowerUp();
        DrawSnake();
        DrawSidePanel();
        DrawAdvancedInfo();
        DrawButtons();

        if (state == PAUSED) {
            DrawPauseScreen();
        }

        if (state == GAME_OVER) {
            DrawGameOverScreen();
        }
    }

    EndMode2D();
}

void SnakeGame::DrawBackground() {
    DrawRectangleGradientV(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, bgTop, bgBottom);

    DrawCircleGradient(140, 120, 190, Fade(primaryColor, 0.14f), Fade(primaryColor, 0.0f));
    DrawCircleGradient(860, 620, 230, Fade(secondaryColor, 0.12f), Fade(secondaryColor, 0.0f));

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

void SnakeGame::DrawMenu() {
    Rectangle box = {250, 145, 500, 500};

    DrawRectangleRounded(box, 0.08f, 16, panelColor);
    DrawRectangleRoundedLinesEx(box, 0.08f, 16, 3, Fade(primaryColor, 0.45f));

    DrawText(
        "SELECT DIFFICULTY",
        500 - MeasureText("SELECT DIFFICULTY", 32) / 2,
        175,
        32,
        textColor
    );

    DrawText(
        "Choose your snake challenge level",
        500 - MeasureText("Choose your snake challenge level", 17) / 2,
        215,
        17,
        mutedText
    );

    DrawButton({340, 265, 320, 48}, "EASY MODE", primaryColor);
    DrawButton({340, 325, 320, 48}, "MEDIUM MODE", primaryColor);
    DrawButton({340, 385, 320, 48}, "HARD MODE", primaryColor);
    DrawButton({340, 445, 320, 48}, "EXTREME MODE", primaryColor);

    DrawToggleButton({385, 515, 230, 45}, "Sound", soundOn);
    DrawButton({410, 575, 180, 42}, "EXIT", dangerColor);

    DrawText(
        "Power-ups | Golden Food | Obstacles | Levels",
        500 - MeasureText("Power-ups | Golden Food | Obstacles | Levels", 15) / 2,
        622,
        15,
        primaryColor
    );
}

void SnakeGame::DrawTopPanel() {
    Rectangle top = {70, 25, 860, 82};

    DrawRectangleRounded(top, 0.10f, 16, panelColor);
    DrawRectangleRoundedLinesEx(top, 0.10f, 16, 2, Fade(primaryColor, 0.5f));

    DrawText("SNAKE GAME", 95, 43, 32, textColor);

    if (state == MENU) {
        DrawText("Select difficulty and start the game", 95, 76, 17, mutedText);

        DrawText(TextFormat("Score: %d", score), 700, 43, 19, primaryColor);
        DrawText(TextFormat("Best: %d", bestScore), 700, 73, 17, successColor);

        DrawText(TextFormat("Level: %d", level), 815, 58, 18, secondaryColor);
    }
    else if (state == PAUSED) {
        DrawText("Game paused. Press resume to continue", 95, 76, 17, warningColor);

        DrawText(TextFormat("Score: %d", score), 665, 43, 19, primaryColor);
        DrawText(TextFormat("Best: %d", bestScore), 665, 73, 17, successColor);

        int minutes = (int)gameTimer / 60;
        int seconds = (int)gameTimer % 60;

        DrawText(TextFormat("Time: %02d:%02d", minutes, seconds), 790, 43, 19, warningColor);
        DrawText(TextFormat("Level: %d", level), 790, 73, 17, secondaryColor);
    }
    else if (state == GAME_OVER) {
        DrawText("Game over. Try again or return to menu", 95, 76, 17, dangerColor);

        DrawText(TextFormat("Score: %d", score), 665, 43, 19, primaryColor);
        DrawText(TextFormat("Best: %d", bestScore), 665, 73, 17, successColor);

        int minutes = (int)gameTimer / 60;
        int seconds = (int)gameTimer % 60;

        DrawText(TextFormat("Time: %02d:%02d", minutes, seconds), 790, 43, 19, warningColor);
        DrawText(TextFormat("Level: %d", level), 790, 73, 17, secondaryColor);
    }
    else {
        DrawText(
            TextFormat("Difficulty: %s | Arrow Keys / WASD to move", DifficultyText()),
            95,
            76,
            17,
            mutedText
        );

        DrawText(TextFormat("Score: %d", score), 665, 43, 19, primaryColor);
        DrawText(TextFormat("Best: %d", bestScore), 665, 73, 17, successColor);

        int minutes = (int)gameTimer / 60;
        int seconds = (int)gameTimer % 60;

        DrawText(TextFormat("Time: %02d:%02d", minutes, seconds), 790, 43, 19, warningColor);
        DrawText(TextFormat("Level: %d", level), 790, 73, 17, secondaryColor);
    }
}

void SnakeGame::DrawGrid() {
    Rectangle board = {
        (float)OFFSET_X - 15,
        (float)OFFSET_Y - 15,
        (float)(CELL_COUNT * CELL_SIZE + 30),
        (float)(CELL_COUNT * CELL_SIZE + 30)
    };

    DrawRectangleRounded(board, 0.04f, 12, boardColor);
    DrawRectangleRoundedLinesEx(board, 0.04f, 12, 3, Fade(primaryColor, 0.45f));

    for (int i = 0; i <= CELL_COUNT; i++) {
        DrawLine(
            OFFSET_X + i * CELL_SIZE,
            OFFSET_Y,
            OFFSET_X + i * CELL_SIZE,
            OFFSET_Y + CELL_COUNT * CELL_SIZE,
            Fade(gridLineColor, 0.12f)
        );

        DrawLine(
            OFFSET_X,
            OFFSET_Y + i * CELL_SIZE,
            OFFSET_X + CELL_COUNT * CELL_SIZE,
            OFFSET_Y + i * CELL_SIZE,
            Fade(gridLineColor, 0.12f)
        );
    }
}

void SnakeGame::DrawSnake() {
    for (int i = 0; i < (int)snake.body.size(); i++) {
        float x = OFFSET_X + snake.body[i].x * CELL_SIZE;
        float y = OFFSET_Y + snake.body[i].y * CELL_SIZE;

        Rectangle segment = {
            x + 2,
            y + 2,
            (float)CELL_SIZE - 4,
            (float)CELL_SIZE - 4
        };

        Color color = snakeColor;

        if (i == 0) {
            color = ghostActive ? PowerColor(POWER_GHOST) : primaryColor;
        }

        if (shieldActive && i == 0) {
            DrawCircleGradient(
                x + CELL_SIZE / 2,
                y + CELL_SIZE / 2,
                28,
                Fade(primaryColor, 0.40f),
                Fade(primaryColor, 0.0f)
            );
        }

        DrawRectangleRounded(segment, 0.35f, 8, color);
        DrawRectangleRoundedLinesEx(segment, 0.35f, 8, 1, Fade(WHITE, 0.65f));

        if (i == 0) {
            DrawCircle(x + CELL_SIZE * 0.35f, y + CELL_SIZE * 0.35f, 3, WHITE);
            DrawCircle(x + CELL_SIZE * 0.65f, y + CELL_SIZE * 0.35f, 3, WHITE);
        }
    }
}

void SnakeGame::DrawFood() {
    float x = OFFSET_X + food.x * CELL_SIZE + CELL_SIZE / 2.0f;
    float y = OFFSET_Y + food.y * CELL_SIZE + CELL_SIZE / 2.0f;

    float pulse = 1.0f + 0.12f * sinf(animationTimer * 6.0f);

    DrawCircleGradient(x, y, 28 * pulse, Fade(foodColor, 0.35f), Fade(foodColor, 0.0f));
    DrawCircle((int)x, (int)y, (CELL_SIZE / 2 - 3) * pulse, foodColor);
    DrawCircleLines((int)x, (int)y, CELL_SIZE / 2, WHITE);
}

void SnakeGame::DrawGoldenFood() {
    if (!goldenFoodActive) return;

    float x = OFFSET_X + goldenFood.x * CELL_SIZE + CELL_SIZE / 2.0f;
    float y = OFFSET_Y + goldenFood.y * CELL_SIZE + CELL_SIZE / 2.0f;

    float pulse = 1.0f + 0.20f * sinf(animationTimer * 8.0f);

    DrawCircleGradient(x, y, 34 * pulse, Fade(warningColor, 0.45f), Fade(warningColor, 0.0f));
    DrawCircle((int)x, (int)y, 14 * pulse, warningColor);
    DrawCircleLines((int)x, (int)y, 18 * pulse, WHITE);

    DrawText("+50", (int)x - 13, (int)y - 7, 13, WHITE);
}

void SnakeGame::DrawPowerUp() {
    if (!powerUp.active) return;

    float x = OFFSET_X + powerUp.position.x * CELL_SIZE + CELL_SIZE / 2.0f;
    float y = OFFSET_Y + powerUp.position.y * CELL_SIZE + CELL_SIZE / 2.0f;

    Color c = PowerColor(powerUp.type);
    float pulse = 1.0f + 0.15f * sinf(animationTimer * 7.0f);

    DrawCircleGradient(x, y, 30 * pulse, Fade(c, 0.45f), Fade(c, 0.0f));
    DrawCircle((int)x, (int)y, 15 * pulse, c);
    DrawCircleLines((int)x, (int)y, 18 * pulse, WHITE);

    const char* label = PowerText(powerUp.type);
    int tw = MeasureText(label, 10);

    DrawText(label, (int)(x - tw / 2), (int)y - 5, 10, WHITE);
}

void SnakeGame::DrawObstacles() {
    for (int i = 0; i < (int)obstacles.size(); i++) {
        float x = OFFSET_X + obstacles[i].x * CELL_SIZE;
        float y = OFFSET_Y + obstacles[i].y * CELL_SIZE;

        Rectangle block = {
            x + 3,
            y + 3,
            (float)CELL_SIZE - 6,
            (float)CELL_SIZE - 6
        };

        DrawRectangleRounded(block, 0.20f, 8, Fade(dangerColor, 0.90f));
        DrawRectangleRoundedLinesEx(block, 0.20f, 8, 2, WHITE);

        DrawLineEx(
            {block.x + 8, block.y + 8},
            {block.x + block.width - 8, block.y + block.height - 8},
            3,
            WHITE
        );

        DrawLineEx(
            {block.x + block.width - 8, block.y + 8},
            {block.x + 8, block.y + block.height - 8},
            3,
            WHITE
        );
    }
}

void SnakeGame::DrawSidePanel() {
    Rectangle panel = {685, 155, 275, 320};

    DrawRectangleRounded(panel, 0.08f, 12, panelColor);
    DrawRectangleRoundedLinesEx(panel, 0.08f, 12, 2, Fade(primaryColor, 0.35f));

    DrawText("GAME INFO", 760, 180, 24, textColor);

    DrawText(TextFormat("Score: %d", score), 715, 230, 20, successColor);
    DrawText(TextFormat("Best: %d", bestScore), 715, 260, 20, primaryColor);
    DrawText(TextFormat("Food Eaten: %d", foodsEaten), 715, 290, 20, warningColor);
    DrawText(TextFormat("Snake Length: %d", (int)snake.body.size()), 715, 320, 20, secondaryColor);

    DrawText("Controls:", 715, 370, 20, textColor);
    DrawText("Arrow Keys / WASD", 715, 400, 18, mutedText);
    DrawText("Mouse buttons for menu", 715, 425, 18, mutedText);
}

void SnakeGame::DrawAdvancedInfo() {
    Rectangle panelBox = {685, 500, 275, 145};

    DrawRectangleRounded(panelBox, 0.08f, 12, panelColor);
    DrawRectangleRoundedLinesEx(panelBox, 0.08f, 12, 2, Fade(primaryColor, 0.35f));

    DrawText("ADVANCED SYSTEM", 720, 520, 20, textColor);

    DrawText(TextFormat("Level: %d", level), 715, 555, 17, warningColor);
    DrawText(TextFormat("Obstacles: %d", (int)obstacles.size()), 715, 580, 17, dangerColor);

    if (activePower != POWER_NONE) {
        DrawText(TextFormat("Power: %s", PowerText(activePower)), 715, 605, 17, PowerColor(activePower));
        DrawText(TextFormat("Time: %.1fs", powerTimer), 715, 630, 17, textColor);
    }
    else {
        DrawText("Power: NONE", 715, 605, 17, mutedText);
        DrawText("Wait for power-up", 715, 630, 17, mutedText);
    }
}

void SnakeGame::DrawButtons() {
    DrawButton({220, 675, 145, 40}, "MENU", dangerColor);
    DrawButton({380, 675, 145, 40}, "RESET", primaryColor);
    DrawButton({540, 675, 145, 40}, "PAUSE", primaryColor);
    DrawToggleButton({700, 675, 180, 40}, "Sound", soundOn);
}

void SnakeGame::DrawPauseScreen() {
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, {255, 255, 255, 185});

    Rectangle box = {300, 235, 400, 300};

    DrawRectangleRounded(box, 0.08f, 16, panelColor);
    DrawRectangleRoundedLinesEx(box, 0.08f, 16, 3, warningColor);

    DrawText("PAUSED", 405, 275, 44, warningColor);

    DrawButton({385, 355, 230, 45}, "RESUME", primaryColor);
    DrawButton({385, 415, 230, 45}, "MAIN MENU", dangerColor);
}

void SnakeGame::DrawGameOverScreen() {
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, {255, 255, 255, 195});

    Rectangle box = {240, 190, 520, 390};

    DrawRectangleRounded(box, 0.08f, 16, panelColor);
    DrawRectangleRoundedLinesEx(box, 0.08f, 16, 3, dangerColor);

    DrawText("GAME OVER", 330, 230, 48, dangerColor);

    int minutes = (int)gameTimer / 60;
    int seconds = (int)gameTimer % 60;

    DrawText(TextFormat("Difficulty: %s", DifficultyText()), 365, 315, 24, warningColor);
    DrawText(TextFormat("Final Score: %d", score), 365, 350, 24, successColor);
    DrawText(TextFormat("Best Score: %d", bestScore), 365, 385, 24, primaryColor);
    DrawText(TextFormat("Level Reached: %d", level), 365, 420, 24, secondaryColor);
    DrawText(TextFormat("Time: %02d:%02d", minutes, seconds), 365, 455, 24, textColor);

    DrawButton({350, 500, 140, 45}, "RETRY", primaryColor);
    DrawButton({510, 500, 140, 45}, "MENU", dangerColor);
}

void SnakeGame::DrawButton(Rectangle rect, const char* text, Color color, int fontSize) {
    bool hovered = ButtonHovered(rect);

    bool isDanger =
        std::strcmp(text, "EXIT") == 0 ||
        std::strcmp(text, "MENU") == 0 ||
        std::strcmp(text, "MAIN MENU") == 0 ||
        std::strcmp(text, "BACK TO MENU") == 0;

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

void SnakeGame::DrawToggleButton(Rectangle rect, const char* text, bool enabled) {
    DrawButton(
        rect,
        TextFormat("%s: %s", text, enabled ? "ON" : "OFF"),
        enabled ? primaryColor : dangerColor,
        16
    );
}

bool SnakeGame::WantsToExit() const {
    return wantsExit;
}

int SnakeGame::GetScore() const {
    return score;
}