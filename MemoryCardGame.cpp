#include "MemoryCardGame.h"
#include <random>
#include <algorithm>
#include <cmath>

MemoryCardGame::MemoryCardGame() {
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

    cardBackColor   = {0, 105, 220, 255};
    cardFrontColor  = {255, 255, 255, 255};
    cardBorderColor = {0, 105, 220, 255};

    buttonBaseColor   = {0, 105, 220, 255};
    buttonHoverColor  = {25, 135, 245, 255};
    buttonBorderColor = {5, 45, 105, 255};
    buttonGlowColor   = {80, 170, 255, 255};
    buttonTextColor   = {255, 255, 255, 255};

    screen = MENU;
    difficulty = NORMAL;

    firstCard = -1;
    secondCard = -1;
    checkingPair = false;
    checkTimer = 0.0f;

    moves = 0;
    matches = 0;
    score = 0;
    bestScore = 0;
    combo = 0;
    starsEarned = 0;

    gameTimer = 0.0f;
    animationTimer = 0.0f;
    previewTimer = 0.0f;

    wantsExit = false;
    soundOn = true;

    backLoaded = false;

    for (int i = 0; i < PAIR_COUNT; i++) {
        faceLoaded[i] = false;
        faceTextures[i].id = 0;
    }

    audioReady = false;
    ownsAudio = false;

    flipLoaded = false;
    matchLoaded = false;
    wrongLoaded = false;
    winLoaded = false;
    clickLoaded = false;

    LoadTextures();

    if (!IsAudioDeviceReady()) {
        InitAudioDevice();
        ownsAudio = true;
    }

    audioReady = IsAudioDeviceReady();

    LoadGeneratedSounds();

    Reset();
    screen = MENU;
}

MemoryCardGame::~MemoryCardGame() {
    UnloadGeneratedSounds();

    if (ownsAudio && audioReady) {
        CloseAudioDevice();
    }

    UnloadTextures();
}

void MemoryCardGame::LoadTextures() {
    if (FileExists("assets/memory/back.png")) {
        backTexture = LoadTexture("assets/memory/back.png");
        backLoaded = backTexture.id != 0;
    }

    const char* paths[PAIR_COUNT] = {
        "assets/memory/img1.png",
        "assets/memory/img2.png",
        "assets/memory/img3.png",
        "assets/memory/img4.png",
        "assets/memory/img5.png",
        "assets/memory/img6.png",
        "assets/memory/img7.png",
        "assets/memory/img8.png"
    };

    for (int i = 0; i < PAIR_COUNT; i++) {
        if (FileExists(paths[i])) {
            faceTextures[i] = LoadTexture(paths[i]);
            faceLoaded[i] = faceTextures[i].id != 0;
        }
    }
}

void MemoryCardGame::UnloadTextures() {
    if (backLoaded) {
        UnloadTexture(backTexture);
        backLoaded = false;
    }

    for (int i = 0; i < PAIR_COUNT; i++) {
        if (faceLoaded[i]) {
            UnloadTexture(faceTextures[i]);
            faceLoaded[i] = false;
        }
    }
}

Sound MemoryCardGame::CreateTone(float frequency, float duration, float volume) {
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

void MemoryCardGame::LoadGeneratedSounds() {
    if (!audioReady) return;

    flipSound = CreateTone(650.0f, 0.08f, 0.35f);
    matchSound = CreateTone(950.0f, 0.16f, 0.40f);
    wrongSound = CreateTone(170.0f, 0.18f, 0.42f);
    winSound = CreateTone(1250.0f, 0.45f, 0.45f);
    clickSound = CreateTone(500.0f, 0.07f, 0.35f);

    flipLoaded = true;
    matchLoaded = true;
    wrongLoaded = true;
    winLoaded = true;
    clickLoaded = true;
}

void MemoryCardGame::UnloadGeneratedSounds() {
    if (!audioReady) return;

    if (flipLoaded) UnloadSound(flipSound);
    if (matchLoaded) UnloadSound(matchSound);
    if (wrongLoaded) UnloadSound(wrongSound);
    if (winLoaded) UnloadSound(winSound);
    if (clickLoaded) UnloadSound(clickSound);

    flipLoaded = false;
    matchLoaded = false;
    wrongLoaded = false;
    winLoaded = false;
    clickLoaded = false;
}

void MemoryCardGame::PlaySfx(Sound sound, bool loaded) {
    if (!soundOn || !audioReady || !loaded) return;
    PlaySound(sound);
}

void MemoryCardGame::Reset() {
    cards.clear();
    particles.clear();

    firstCard = -1;
    secondCard = -1;
    checkingPair = false;
    checkTimer = 0.0f;

    moves = 0;
    matches = 0;
    score = 0;
    combo = 0;
    starsEarned = 0;

    gameTimer = 0.0f;

    if (difficulty == EASY) {
        previewTimer = 2.0f;
    }
    else if (difficulty == NORMAL) {
        previewTimer = 1.3f;
    }
    else if (difficulty == HARD) {
        previewTimer = 0.8f;
    }
    else {
        previewTimer = 0.45f;
    }

    screen = PLAYING;

    InitializeCards();
    ShuffleCards();
}

void MemoryCardGame::StartGame(Difficulty selectedDifficulty) {
    difficulty = selectedDifficulty;
    PlaySfx(clickSound, clickLoaded);
    Reset();
}

void MemoryCardGame::InitializeCards() {
    std::vector<int> ids;

    for (int i = 0; i < PAIR_COUNT; i++) {
        ids.push_back(i);
        ids.push_back(i);
    }

    int cardSize = 105;
    int spacing = 18;
    int startX = 255;
    int startY = 155;

    for (int i = 0; i < TOTAL_CARDS; i++) {
        int row = i / COLS;
        int col = i % COLS;

        Card card;
        card.imageId = ids[i];
        card.flipped = false;
        card.matched = false;
        card.scale = 1.0f;
        card.rotation = 0.0f;
        card.shakeTimer = 0.0f;
        card.glowTimer = 0.0f;

        card.rect = {
            (float)(startX + col * (cardSize + spacing)),
            (float)(startY + row * (cardSize + spacing)),
            (float)cardSize,
            (float)cardSize
        };

        cards.push_back(card);
    }
}

void MemoryCardGame::ShuffleCards() {
    static std::random_device rd;
    static std::mt19937 generator(rd());

    std::shuffle(cards.begin(), cards.end(), generator);

    int cardSize = 105;
    int spacing = 18;
    int startX = 255;
    int startY = 155;

    for (int i = 0; i < TOTAL_CARDS; i++) {
        int row = i / COLS;
        int col = i % COLS;

        cards[i].rect = {
            (float)(startX + col * (cardSize + spacing)),
            (float)(startY + row * (cardSize + spacing)),
            (float)cardSize,
            (float)cardSize
        };
    }
}

void MemoryCardGame::Update() {
    float dt = GetFrameTime();
    animationTimer += dt;

    if (IsKeyPressed(KEY_ESCAPE)) {
        if (screen == MENU) {
            wantsExit = true;
        }
        else {
            screen = MENU;
            PlaySfx(clickSound, clickLoaded);
        }
    }

    if (screen == MENU) {
        UpdateMenu();
    }
    else if (screen == PLAYING) {
        UpdatePlaying();
    }
    else if (screen == PAUSED) {
        if (IsKeyPressed(KEY_P)) {
            screen = PLAYING;
            PlaySfx(clickSound, clickLoaded);
        }

        Rectangle resumeBtn = {385, 360, 230, 45};
        Rectangle menuBtn = {385, 420, 230, 45};

        if (ButtonClicked(resumeBtn)) {
            screen = PLAYING;
            PlaySfx(clickSound, clickLoaded);
        }

        if (ButtonClicked(menuBtn)) {
            screen = MENU;
            PlaySfx(clickSound, clickLoaded);
        }

        UpdateParticles();
    }
    else if (screen == WIN) {
        UpdateParticles();

        Rectangle playBtn = {350, 525, 140, 45};
        Rectangle menuBtn = {510, 525, 140, 45};

        if (ButtonClicked(playBtn) || IsKeyPressed(KEY_R)) {
            PlaySfx(clickSound, clickLoaded);
            Reset();
        }

        if (ButtonClicked(menuBtn)) {
            screen = MENU;
            PlaySfx(clickSound, clickLoaded);
        }
    }
}

void MemoryCardGame::UpdateMenu() {
    Rectangle easyBtn = {340, 260, 320, 48};
    Rectangle normalBtn = {340, 322, 320, 48};
    Rectangle hardBtn = {340, 384, 320, 48};
    Rectangle extremeBtn = {340, 446, 320, 48};
    Rectangle soundBtn = {385, 520, 230, 45};
    Rectangle exitBtn = {410, 578, 180, 42};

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

    UpdateParticles();
}

void MemoryCardGame::UpdatePlaying() {
    float dt = GetFrameTime();

    if (IsKeyPressed(KEY_R)) {
        PlaySfx(clickSound, clickLoaded);
        Reset();
        return;
    }

    if (IsKeyPressed(KEY_P)) {
        screen = PAUSED;
        PlaySfx(clickSound, clickLoaded);
        return;
    }

    Rectangle menuBtn = {220, 675, 145, 40};
    Rectangle resetBtn = {380, 675, 145, 40};
    Rectangle pauseBtn = {540, 675, 145, 40};
    Rectangle soundBtn = {700, 675, 180, 40};

    if (ButtonClicked(menuBtn)) {
        screen = MENU;
        PlaySfx(clickSound, clickLoaded);
        return;
    }

    if (ButtonClicked(resetBtn)) {
        Reset();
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

    gameTimer += dt;

    if (previewTimer > 0.0f) {
        previewTimer -= dt;
    }

    UpdateCards();
    UpdateParticles();

    if (checkingPair) {
        HandlePairChecking();
        return;
    }

    HandleMouseClick();
}

void MemoryCardGame::HandlePairChecking() {
    checkTimer += GetFrameTime();

    float delay = 0.75f;

    if (difficulty == EASY) delay = 0.95f;
    if (difficulty == NORMAL) delay = 0.75f;
    if (difficulty == HARD) delay = 0.55f;
    if (difficulty == EXTREME) delay = 0.38f;

    if (checkTimer >= delay) {
        CheckSelectedCards();
        checkingPair = false;
        checkTimer = 0.0f;
    }
}

void MemoryCardGame::UpdateCards() {
    Vector2 mouse = GetMousePosition();

    for (int i = 0; i < (int)cards.size(); i++) {
        Card& card = cards[i];

        bool hover = CheckCollisionPointRec(mouse, card.rect);
        float targetScale = hover && !card.matched ? 1.06f : 1.0f;

        if (card.scale < targetScale) {
            card.scale += GetFrameTime() * 6.0f;
        }

        if (card.scale > targetScale) {
            card.scale -= GetFrameTime() * 6.0f;
        }

        if (card.scale < 1.0f) card.scale = 1.0f;
        if (card.scale > 1.08f) card.scale = 1.08f;

        if (card.shakeTimer > 0.0f) {
            card.shakeTimer -= GetFrameTime();
            card.rotation = sinf(animationTimer * 55.0f) * 5.0f;
        }
        else {
            card.rotation = 0.0f;
        }

        if (card.glowTimer > 0.0f) {
            card.glowTimer -= GetFrameTime();
        }
    }
}

void MemoryCardGame::UpdateParticles() {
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

void MemoryCardGame::SpawnParticles(Vector2 pos, Color color, int count) {
    for (int i = 0; i < count; i++) {
        Particle p;

        p.position = pos;
        p.velocity = {
            (float)GetRandomValue(-150, 150),
            (float)GetRandomValue(-170, -30)
        };

        p.radius = (float)GetRandomValue(3, 7);
        p.life = (float)GetRandomValue(40, 95) / 100.0f;
        p.color = color;

        particles.push_back(p);
    }
}

void MemoryCardGame::HandleMouseClick() {
    if (!IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) return;

    Vector2 mouse = GetMousePosition();

    for (int i = 0; i < (int)cards.size(); i++) {
        if (CheckCollisionPointRec(mouse, cards[i].rect)) {
            if (!cards[i].flipped && !cards[i].matched) {
                cards[i].flipped = true;
                cards[i].glowTimer = 0.25f;

                PlaySfx(flipSound, flipLoaded);

                if (firstCard == -1) {
                    firstCard = i;
                }
                else if (secondCard == -1 && i != firstCard) {
                    secondCard = i;
                    checkingPair = true;
                    moves++;
                }

                return;
            }
        }
    }
}

void MemoryCardGame::CheckSelectedCards() {
    if (firstCard == -1 || secondCard == -1) return;

    if (cards[firstCard].imageId == cards[secondCard].imageId) {
        cards[firstCard].matched = true;
        cards[secondCard].matched = true;

        cards[firstCard].glowTimer = 0.8f;
        cards[secondCard].glowTimer = 0.8f;

        combo++;
        matches++;

        int comboBonus = combo * 25;

        if (difficulty == EASY) comboBonus = combo * 15;
        if (difficulty == NORMAL) comboBonus = combo * 25;
        if (difficulty == HARD) comboBonus = combo * 40;
        if (difficulty == EXTREME) comboBonus = combo * 60;

        score += 100 + comboBonus;

        Vector2 p1 = {
            cards[firstCard].rect.x + cards[firstCard].rect.width / 2,
            cards[firstCard].rect.y + cards[firstCard].rect.height / 2
        };

        Vector2 p2 = {
            cards[secondCard].rect.x + cards[secondCard].rect.width / 2,
            cards[secondCard].rect.y + cards[secondCard].rect.height / 2
        };

        SpawnParticles(p1, successColor, 22);
        SpawnParticles(p2, primaryColor, 22);

        PlaySfx(matchSound, matchLoaded);

        if (matches == PAIR_COUNT) {
            int timeBonus = 600 - (int)gameTimer * 4;
            int moveBonus = 600 - moves * 12;

            if (difficulty == EASY) {
                timeBonus = 400 - (int)gameTimer * 3;
                moveBonus = 400 - moves * 8;
            }

            if (difficulty == HARD) {
                timeBonus = 800 - (int)gameTimer * 5;
                moveBonus = 800 - moves * 15;
            }

            if (difficulty == EXTREME) {
                timeBonus = 1000 - (int)gameTimer * 6;
                moveBonus = 1000 - moves * 18;
            }

            if (timeBonus < 0) timeBonus = 0;
            if (moveBonus < 0) moveBonus = 0;

            score += timeBonus + moveBonus;

            CalculateStars();

            if (score > bestScore) {
                bestScore = score;
            }

            screen = WIN;

            SpawnParticles({500, 350}, successColor, 90);
            PlaySfx(winSound, winLoaded);
        }
    }
    else {
        cards[firstCard].flipped = false;
        cards[secondCard].flipped = false;

        cards[firstCard].shakeTimer = 0.35f;
        cards[secondCard].shakeTimer = 0.35f;

        combo = 0;

        if (score >= 20) {
            score -= 20;
        }

        PlaySfx(wrongSound, wrongLoaded);
    }

    firstCard = -1;
    secondCard = -1;
}

void MemoryCardGame::CalculateStars() {
    starsEarned = 1;

    if (difficulty == EASY) {
        if (moves <= 24 && gameTimer <= 120) starsEarned = 3;
        else if (moves <= 32 && gameTimer <= 160) starsEarned = 2;
    }
    else if (difficulty == NORMAL) {
        if (moves <= 22 && gameTimer <= 100) starsEarned = 3;
        else if (moves <= 30 && gameTimer <= 140) starsEarned = 2;
    }
    else if (difficulty == HARD) {
        if (moves <= 20 && gameTimer <= 90) starsEarned = 3;
        else if (moves <= 28 && gameTimer <= 125) starsEarned = 2;
    }
    else {
        if (moves <= 18 && gameTimer <= 80) starsEarned = 3;
        else if (moves <= 26 && gameTimer <= 115) starsEarned = 2;
    }
}

const char* MemoryCardGame::GetRankText() const {
    if (starsEarned == 3) return "MASTER MEMORY";
    if (starsEarned == 2) return "SMART PLAYER";
    return "GOOD TRY";
}

bool MemoryCardGame::ButtonClicked(Rectangle rect) const {
    return CheckCollisionPointRec(GetMousePosition(), rect) &&
           IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
}

bool MemoryCardGame::ButtonHovered(Rectangle rect) const {
    return CheckCollisionPointRec(GetMousePosition(), rect);
}

const char* MemoryCardGame::DifficultyText() const {
    if (difficulty == EASY) return "EASY";
    if (difficulty == NORMAL) return "NORMAL";
    if (difficulty == HARD) return "HARD";
    return "EXTREME";
}

void MemoryCardGame::Draw() {
    DrawBackground();
    DrawTopPanel();

    if (screen == MENU) {
        DrawMenu();
    }
    else {
        DrawCards();
        DrawButtons();

        if (screen == PAUSED) {
            DrawPauseScreen();
        }

        if (screen == WIN) {
            DrawWinScreen();
        }
    }
}

void MemoryCardGame::DrawBackground() {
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

void MemoryCardGame::DrawMenu() {
    Rectangle box = {250, 145, 500, 505};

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
        "Match all pairs and build your combo",
        500 - MeasureText("Match all pairs and build your combo", 18) / 2,
        215,
        18,
        mutedText
    );

    DrawButton({340, 260, 320, 48}, "EASY MODE", primaryColor, 18);
    DrawButton({340, 322, 320, 48}, "NORMAL MODE", primaryColor, 18);
    DrawButton({340, 384, 320, 48}, "HARD MODE", primaryColor, 18);
    DrawButton({340, 446, 320, 48}, "EXTREME MODE", primaryColor, 18);

    DrawToggleButton({385, 520, 230, 45}, "Sound", soundOn);
    DrawButton({410, 578, 180, 42}, "EXIT", dangerColor, 18);

    DrawText(
        "ESC: Back/Exit   |   R: Restart   |   P: Pause",
        500 - MeasureText("ESC: Back/Exit   |   R: Restart   |   P: Pause", 14) / 2,
        628,
        14,
        primaryColor
    );
}

void MemoryCardGame::DrawTopPanel() {
    Rectangle top = {70, 25, 860, 82};

    DrawRectangleRounded(top, 0.10f, 16, panelColor);
    DrawRectangleRoundedLinesEx(top, 0.10f, 16, 2, Fade(primaryColor, 0.5f));

    DrawText("MEMORY CARD", 95, 43, 32, textColor);

    if (screen == MENU) {
        DrawText("Select difficulty and start the game", 95, 76, 17, mutedText);
    }
    else {
        DrawText(
            TextFormat("Difficulty: %s | Match all hidden pairs", DifficultyText()),
            95,
            76,
            17,
            mutedText
        );

        int minutes = (int)gameTimer / 60;
        int seconds = (int)gameTimer % 60;

        Rectangle scoreBox = {535, 42, 85, 52};
        Rectangle moveBox  = {630, 42, 85, 52};
        Rectangle comboBox = {725, 42, 85, 52};
        Rectangle timeBox  = {820, 42, 85, 52};

        DrawRectangleRounded(scoreBox, 0.18f, 10, Fade(WHITE, 0.75f));
        DrawRectangleRounded(moveBox, 0.18f, 10, Fade(WHITE, 0.75f));
        DrawRectangleRounded(comboBox, 0.18f, 10, Fade(WHITE, 0.75f));
        DrawRectangleRounded(timeBox, 0.18f, 10, Fade(WHITE, 0.75f));

        DrawRectangleRoundedLinesEx(scoreBox, 0.18f, 10, 2, Fade(successColor, 0.45f));
        DrawRectangleRoundedLinesEx(moveBox, 0.18f, 10, 2, Fade(primaryColor, 0.45f));
        DrawRectangleRoundedLinesEx(comboBox, 0.18f, 10, 2, Fade(warningColor, 0.45f));
        DrawRectangleRoundedLinesEx(timeBox, 0.18f, 10, 2, Fade(secondaryColor, 0.45f));

        DrawText("SCORE", 552, 48, 12, mutedText);
        DrawText(
            TextFormat("%d", score),
            (int)(scoreBox.x + scoreBox.width / 2 - MeasureText(TextFormat("%d", score), 22) / 2),
            66,
            22,
            successColor
        );

        DrawText("MOVES", 647, 48, 12, mutedText);
        DrawText(
            TextFormat("%d", moves),
            (int)(moveBox.x + moveBox.width / 2 - MeasureText(TextFormat("%d", moves), 22) / 2),
            66,
            22,
            primaryColor
        );

        DrawText("COMBO", 742, 48, 12, mutedText);
        DrawText(
            TextFormat("x%d", combo),
            (int)(comboBox.x + comboBox.width / 2 - MeasureText(TextFormat("x%d", combo), 22) / 2),
            66,
            22,
            warningColor
        );

        DrawText("TIME", 849, 48, 12, mutedText);
        DrawText(
            TextFormat("%02d:%02d", minutes, seconds),
            (int)(timeBox.x + timeBox.width / 2 - MeasureText(TextFormat("%02d:%02d", minutes, seconds), 20) / 2),
            67,
            20,
            secondaryColor
        );
    }
}

void MemoryCardGame::DrawCards() {
    for (int i = 0; i < (int)cards.size(); i++) {
        Card& card = cards[i];

        float shakeX = 0.0f;

        if (card.shakeTimer > 0.0f) {
            shakeX = sinf(animationTimer * 55.0f) * 6.0f;
        }

        Rectangle drawRect = card.rect;
        drawRect.x += shakeX;

        float scaledW = drawRect.width * card.scale;
        float scaledH = drawRect.height * card.scale;

        Rectangle scaledRect = {
            drawRect.x - (scaledW - drawRect.width) / 2,
            drawRect.y - (scaledH - drawRect.height) / 2,
            scaledW,
            scaledH
        };

        if (card.matched || card.glowTimer > 0.0f) {
            DrawRectangleRounded(
                {scaledRect.x - 7, scaledRect.y - 7, scaledRect.width + 14, scaledRect.height + 14},
                0.18f,
                12,
                Fade(successColor, 0.24f)
            );
        }

        DrawRectangleRounded(
            {scaledRect.x + 3, scaledRect.y + 4, scaledRect.width, scaledRect.height},
            0.18f,
            12,
            Fade(BLACK, 0.15f)
        );

        DrawRectangleRounded(scaledRect, 0.18f, 12, cardFrontColor);
        DrawRectangleRoundedLinesEx(scaledRect, 0.18f, 12, 2, Fade(cardBorderColor, 0.45f));

        bool showFront = card.flipped || card.matched || previewTimer > 0.0f;

        float padding = 10.0f;

        Rectangle dest = {
            scaledRect.x + padding,
            scaledRect.y + padding,
            scaledRect.width - 2 * padding,
            scaledRect.height - 2 * padding
        };

        if (showFront) {
            if (faceLoaded[card.imageId]) {
                Texture2D tex = faceTextures[card.imageId];

                DrawTexturePro(
                    tex,
                    {0, 0, (float)tex.width, (float)tex.height},
                    dest,
                    {0, 0},
                    card.rotation,
                    WHITE
                );
            }
            else {
                DrawFallbackCardIcon(dest, card.imageId);
            }
        }
        else {
            if (backLoaded) {
                DrawTexturePro(
                    backTexture,
                    {0, 0, (float)backTexture.width, (float)backTexture.height},
                    dest,
                    {0, 0},
                    card.rotation,
                    WHITE
                );
            }
            else {
                DrawRectangleRounded(dest, 0.15f, 10, cardBackColor);

                DrawRectangleRounded(
                    {dest.x, dest.y, dest.width, dest.height / 2},
                    0.15f,
                    10,
                    Fade(WHITE, 0.16f)
                );

                DrawRectangleRoundedLinesEx(dest, 0.15f, 10, 2, buttonBorderColor);

                DrawCircleGradient(
                    dest.x + dest.width / 2,
                    dest.y + dest.height / 2,
                    36,
                    Fade(WHITE, 0.22f),
                    Fade(WHITE, 0.0f)
                );

                DrawText(
                    "?",
                    (int)(dest.x + dest.width / 2 - 12),
                    (int)(dest.y + dest.height / 2 - 27),
                    54,
                    WHITE
                );
            }
        }

        if (card.matched) {
            DrawCircle(
                (int)(scaledRect.x + scaledRect.width - 18),
                (int)(scaledRect.y + 18),
                11,
                successColor
            );

            DrawText(
                "✓",
                (int)(scaledRect.x + scaledRect.width - 25),
                (int)(scaledRect.y + 5),
                27,
                WHITE
            );
        }
    }
}

void MemoryCardGame::DrawFallbackCardIcon(Rectangle rect, int imageId) {
    Color colors[PAIR_COUNT] = {
        primaryColor,
        secondaryColor,
        successColor,
        warningColor,
        {30, 145, 210, 255},
        {0, 130, 180, 255},
        {25, 165, 130, 255},
        {70, 120, 220, 255}
    };

    DrawRectangleRounded(rect, 0.14f, 10, colors[imageId]);

    DrawRectangleRounded(
        {rect.x, rect.y, rect.width, rect.height / 2},
        0.14f,
        10,
        Fade(WHITE, 0.16f)
    );

    DrawCircle(
        (int)(rect.x + rect.width / 2),
        (int)(rect.y + rect.height / 2 - 8),
        22,
        WHITE
    );

    const char* labels[PAIR_COUNT] = {
        "A", "B", "C", "D", "E", "F", "G", "H"
    };

    int tw = MeasureText(labels[imageId], 30);

    DrawText(
        labels[imageId],
        (int)(rect.x + rect.width / 2 - tw / 2),
        (int)(rect.y + rect.height / 2 - 24),
        30,
        colors[imageId]
    );
}

void MemoryCardGame::DrawButtons() {
    DrawButton({220, 675, 145, 40}, "MENU", dangerColor, 16);
    DrawButton({380, 675, 145, 40}, "RESET", primaryColor, 16);
    DrawButton({540, 675, 145, 40}, "PAUSE", primaryColor, 16);
    DrawToggleButton({700, 675, 180, 40}, "Sound", soundOn);
}

void MemoryCardGame::DrawButton(Rectangle rect, const char* label, Color color, int fontSize) {
    bool hovered = ButtonHovered(rect);

    bool isExit =
        TextIsEqual(label, "EXIT") ||
        TextIsEqual(label, "MENU") ||
        TextIsEqual(label, "MAIN MENU");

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

    int tw = MeasureText(label, fontSize);

    DrawText(
        label,
        (int)(rect.x + rect.width / 2 - tw / 2),
        (int)(rect.y + rect.height / 2 - fontSize / 2),
        fontSize,
        buttonTextColor
    );
}

void MemoryCardGame::DrawToggleButton(Rectangle rect, const char* label, bool enabled) {
    DrawButton(
        rect,
        TextFormat("%s: %s", label, enabled ? "ON" : "OFF"),
        enabled ? primaryColor : dangerColor,
        16
    );
}

void MemoryCardGame::DrawPauseScreen() {
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, {255, 255, 255, 185});

    Rectangle box = {300, 235, 400, 280};

    DrawRectangleRounded(box, 0.08f, 16, panelColor);
    DrawRectangleRoundedLinesEx(box, 0.08f, 16, 3, warningColor);

    DrawText("PAUSED", 405, 275, 44, warningColor);

    DrawButton({385, 360, 230, 45}, "RESUME", primaryColor, 18);
    DrawButton({385, 420, 230, 45}, "MAIN MENU", dangerColor, 18);
}

void MemoryCardGame::DrawWinScreen() {
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, {255, 255, 255, 195});

    Rectangle box = {240, 165, 520, 430};

    DrawRectangleRounded(box, 0.08f, 16, panelColor);
    DrawRectangleRoundedLinesEx(box, 0.08f, 16, 3, successColor);

    DrawText("YOU WIN!", 385, 205, 48, successColor);

    int minutes = (int)gameTimer / 60;
    int seconds = (int)gameTimer % 60;

    DrawText(TextFormat("Rank: %s", GetRankText()), 350, 290, 24, warningColor);
    DrawText(TextFormat("Stars: %d / 3", starsEarned), 350, 325, 24, successColor);
    DrawText(TextFormat("Difficulty: %s", DifficultyText()), 350, 360, 22, textColor);
    DrawText(TextFormat("Total Moves: %d", moves), 350, 393, 22, textColor);
    DrawText(TextFormat("Time: %02d:%02d", minutes, seconds), 350, 426, 22, warningColor);
    DrawText(TextFormat("Final Score: %d", score), 350, 459, 22, primaryColor);
    DrawText(TextFormat("Best Score: %d", bestScore), 350, 492, 22, successColor);

    DrawButton({350, 525, 140, 45}, "REPLAY", primaryColor, 18);
    DrawButton({510, 525, 140, 45}, "MENU", dangerColor, 18);
}

bool MemoryCardGame::IsGameWon() const {
    return screen == WIN;
}

bool MemoryCardGame::WantsToExit() const {
    return wantsExit;
}

int MemoryCardGame::GetScore() const {
    return score;
}

int MemoryCardGame::GetStarsEarned() const {
    return starsEarned;
}

const char* MemoryCardGame::GetGameName() const {
    return "Memory Card";
}