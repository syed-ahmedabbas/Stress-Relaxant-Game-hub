#include "PingPongGame.h"
#include <cmath>
#include <algorithm>

PingPongGame::PingPongGame() {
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

    arenaColor     = {247, 252, 255, 255};
    arenaLineColor = {0, 105, 220, 255};

    buttonBaseColor   = {0, 105, 220, 255};
    buttonHoverColor  = {25, 135, 245, 255};
    buttonBorderColor = {5, 45, 105, 255};
    buttonGlowColor   = {80, 170, 255, 255};
    buttonTextColor   = {255, 255, 255, 255};

    audioReady = false;
    ownsAudio = false;

    paddleLoaded = false;
    wallLoaded = false;
    scoreLoaded = false;
    clickLoaded = false;
    winLoaded = false;

    soundOn = true;

    if (!IsAudioDeviceReady()) {
        InitAudioDevice();
        ownsAudio = true;
    }

    audioReady = IsAudioDeviceReady();

    LoadGeneratedSounds();

    Reset();
}

PingPongGame::~PingPongGame() {
    UnloadGeneratedSounds();

    if (ownsAudio && audioReady) {
        CloseAudioDevice();
    }
}

Sound PingPongGame::CreateTone(float frequency, float duration, float volume) {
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

void PingPongGame::LoadGeneratedSounds() {
    if (!audioReady) return;

    paddleSound = CreateTone(720.0f, 0.06f, 0.35f);
    wallSound = CreateTone(420.0f, 0.05f, 0.28f);
    scoreSound = CreateTone(250.0f, 0.25f, 0.40f);
    clickSound = CreateTone(520.0f, 0.07f, 0.35f);
    winSound = CreateTone(1100.0f, 0.45f, 0.42f);

    paddleLoaded = true;
    wallLoaded = true;
    scoreLoaded = true;
    clickLoaded = true;
    winLoaded = true;
}

void PingPongGame::UnloadGeneratedSounds() {
    if (!audioReady) return;

    if (paddleLoaded) UnloadSound(paddleSound);
    if (wallLoaded) UnloadSound(wallSound);
    if (scoreLoaded) UnloadSound(scoreSound);
    if (clickLoaded) UnloadSound(clickSound);
    if (winLoaded) UnloadSound(winSound);

    paddleLoaded = false;
    wallLoaded = false;
    scoreLoaded = false;
    clickLoaded = false;
    winLoaded = false;
}

void PingPongGame::PlaySfx(Sound sound, bool loaded) {
    if (!soundOn || !audioReady || !loaded) return;
    PlaySound(sound);
}

void PingPongGame::Reset() {
    mode = MENU;
    previousMode = PLAY_AI;
    difficulty = NORMAL;

    wantsExit = false;

    player1.rect = {60, SCREEN_HEIGHT / 2.0f - 65, 22, 130};
    player1.speed = 680;

    player2.rect = {SCREEN_WIDTH - 82.0f, SCREEN_HEIGHT / 2.0f - 65, 22, 130};
    player2.speed = 680;

    animationTimer = 0.0f;
    cameraShake = 0.0f;
    serveDelay = 0.0f;

    ResetMatch();
}

void PingPongGame::ResetMatch() {
    score1 = 0;
    score2 = 0;
    miss1 = 0;
    miss2 = 0;

    timer = 60.0f;

    player1.rect.y = SCREEN_HEIGHT / 2.0f - 65;
    player2.rect.y = SCREEN_HEIGHT / 2.0f - 65;

    ballTrail.clear();
    particles.clear();

    ResetBall();
}

void PingPongGame::ResetBall() {
    ball.position = {SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f};
    ball.radius = 11;

    float baseSpeed = 430.0f;

    if (difficulty == EASY) {
        baseSpeed = 370.0f;
    }
    else if (difficulty == NORMAL) {
        baseSpeed = 430.0f;
    }
    else {
        baseSpeed = 510.0f;
    }

    float speedX = GetRandomValue(0, 1) == 0 ? -baseSpeed : baseSpeed;
    float speedY = (float)GetRandomValue(-260, 260);

    ball.velocity = {speedX, speedY};

    serveDelay = 0.55f;
    ballTrail.clear();
}

void PingPongGame::Update() {
    float dt = GetFrameTime();

    animationTimer += dt;

    if (cameraShake > 0.0f) {
        cameraShake -= dt * 8.0f;

        if (cameraShake < 0.0f) {
            cameraShake = 0.0f;
        }
    }

    UpdateParticles();

    if (mode == MENU) {
        UpdateMenu();
    }
    else if (mode == PLAY_AI || mode == PLAY_2P) {
        UpdateGame();
    }
    else if (mode == GAME_OVER) {
        UpdateGameOver();
    }
    else if (mode == PAUSED) {
        UpdatePaused();
    }
}

void PingPongGame::UpdateMenu() {
    Rectangle aiBtn = {310, 300, 380, 48};
    Rectangle twoPlayerBtn = {310, 365, 380, 48};

    Rectangle easyBtn = {300, 450, 120, 42};
    Rectangle normalBtn = {440, 450, 120, 42};
    Rectangle hardBtn = {580, 450, 120, 42};

    Rectangle soundBtn = {385, 525, 230, 45};
    Rectangle exitBtn = {410, 585, 180, 42};

    if (ButtonClicked(aiBtn)) {
        ResetMatch();
        previousMode = PLAY_AI;
        mode = PLAY_AI;
        PlaySfx(clickSound, clickLoaded);
    }

    if (ButtonClicked(twoPlayerBtn)) {
        ResetMatch();
        previousMode = PLAY_2P;
        mode = PLAY_2P;
        PlaySfx(clickSound, clickLoaded);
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

void PingPongGame::UpdateGame() {
    float dt = GetFrameTime();

    Rectangle menuBtn = {235, 685, 170, 40};
    Rectangle resetBtn = {420, 685, 150, 40};
    Rectangle pauseBtn = {585, 685, 150, 40};
    Rectangle soundBtn = {750, 685, 170, 40};

    if (ButtonClicked(menuBtn)) {
        mode = MENU;
        PlaySfx(clickSound, clickLoaded);
        return;
    }

    if (ButtonClicked(resetBtn)) {
        ResetMatch();
        PlaySfx(clickSound, clickLoaded);
        return;
    }

    if (ButtonClicked(pauseBtn)) {
        previousMode = mode;
        mode = PAUSED;
        PlaySfx(clickSound, clickLoaded);
        return;
    }

    if (ButtonClicked(soundBtn)) {
        soundOn = !soundOn;
        PlaySfx(clickSound, clickLoaded);
    }

    timer -= dt;

    if (timer <= 0.0f) {
        timer = 0.0f;
        mode = GAME_OVER;
        PlaySfx(winSound, winLoaded);
        return;
    }

    ControlPlayerWithMouse();

    if (mode == PLAY_AI) {
        UpdateAI(dt);
    }
    else if (mode == PLAY_2P) {
        if (IsKeyDown(KEY_UP)) {
            MovePaddle(player2, -1, dt);
        }

        if (IsKeyDown(KEY_DOWN)) {
            MovePaddle(player2, 1, dt);
        }
    }

    ClampPaddle(player1);
    ClampPaddle(player2);

    if (serveDelay > 0.0f) {
        serveDelay -= dt;
        return;
    }

    ball.position.x += ball.velocity.x * dt;
    ball.position.y += ball.velocity.y * dt;

    UpdateBallTrail();
    CheckCollisions();

    if (miss1 >= 5 || miss2 >= 5) {
        mode = GAME_OVER;
        PlaySfx(winSound, winLoaded);
    }
}

void PingPongGame::ControlPlayerWithMouse() {
    float targetY = GetMouseY() - player1.rect.height / 2.0f;
    player1.rect.y += (targetY - player1.rect.y) * 0.25f;
}

void PingPongGame::UpdatePaused() {
    Rectangle resumeBtn = {380, 350, 240, 45};
    Rectangle menuBtn = {380, 410, 240, 45};
    Rectangle resetBtn = {380, 470, 240, 45};

    if (ButtonClicked(resumeBtn)) {
        mode = previousMode;
        PlaySfx(clickSound, clickLoaded);
    }

    if (ButtonClicked(menuBtn)) {
        mode = MENU;
        PlaySfx(clickSound, clickLoaded);
    }

    if (ButtonClicked(resetBtn)) {
        ResetMatch();
        mode = previousMode;
        PlaySfx(clickSound, clickLoaded);
    }
}

void PingPongGame::UpdateGameOver() {
    Rectangle menuBtn = {375, 445, 250, 45};
    Rectangle playAgainBtn = {375, 500, 250, 45};

    if (ButtonClicked(menuBtn)) {
        Reset();
        PlaySfx(clickSound, clickLoaded);
    }

    if (ButtonClicked(playAgainBtn)) {
        ResetMatch();
        mode = previousMode;
        PlaySfx(clickSound, clickLoaded);
    }
}

void PingPongGame::MovePaddle(Paddle& paddle, float direction, float dt) {
    paddle.rect.y += direction * paddle.speed * dt;
}

void PingPongGame::ClampPaddle(Paddle& paddle) {
    if (paddle.rect.y < 130) {
        paddle.rect.y = 130;
    }

    if (paddle.rect.y + paddle.rect.height > SCREEN_HEIGHT - 80) {
        paddle.rect.y = SCREEN_HEIGHT - 80 - paddle.rect.height;
    }
}

void PingPongGame::UpdateAI(float dt) {
    float center = player2.rect.y + player2.rect.height / 2.0f;

    float reaction = 1.0f;

    if (difficulty == EASY) {
        reaction = 0.65f;
    }
    else if (difficulty == NORMAL) {
        reaction = 0.85f;
    }
    else {
        reaction = 1.08f;
    }

    float targetY = ball.position.y;

    if (difficulty == EASY) {
        targetY += sinf(animationTimer * 3.0f) * 45.0f;
    }
    else if (difficulty == NORMAL) {
        targetY += sinf(animationTimer * 2.0f) * 18.0f;
    }

    if (targetY < center - 12) {
        MovePaddle(player2, -reaction, dt);
    }
    else if (targetY > center + 12) {
        MovePaddle(player2, reaction, dt);
    }
}

void PingPongGame::CheckCollisions() {
    if (ball.position.y - ball.radius <= 130) {
        ball.position.y = 130 + ball.radius;
        ball.velocity.y *= -1;

        PlaySfx(wallSound, wallLoaded);
        cameraShake = 0.25f;
    }

    if (ball.position.y + ball.radius >= SCREEN_HEIGHT - 80) {
        ball.position.y = SCREEN_HEIGHT - 80 - ball.radius;
        ball.velocity.y *= -1;

        PlaySfx(wallSound, wallLoaded);
        cameraShake = 0.25f;
    }

    if (CheckCollisionCircleRec(ball.position, ball.radius, player1.rect)) {
        ball.position.x = player1.rect.x + player1.rect.width + ball.radius;

        float paddleCenter = player1.rect.y + player1.rect.height / 2.0f;
        float hitOffset = (ball.position.y - paddleCenter) / (player1.rect.height / 2.0f);

        ball.velocity.x = fabs(ball.velocity.x) * 1.06f;
        ball.velocity.y = hitOffset * 430.0f;

        SpawnParticles(ball.position, primaryColor, 18);
        PlaySfx(paddleSound, paddleLoaded);
        cameraShake = 0.4f;
    }

    if (CheckCollisionCircleRec(ball.position, ball.radius, player2.rect)) {
        ball.position.x = player2.rect.x - ball.radius;

        float paddleCenter = player2.rect.y + player2.rect.height / 2.0f;
        float hitOffset = (ball.position.y - paddleCenter) / (player2.rect.height / 2.0f);

        ball.velocity.x = -fabs(ball.velocity.x) * 1.06f;
        ball.velocity.y = hitOffset * 430.0f;

        SpawnParticles(ball.position, secondaryColor, 18);
        PlaySfx(paddleSound, paddleLoaded);
        cameraShake = 0.4f;
    }

    if (ball.position.x < 0) {
        score2++;
        miss1++;

        PlaySfx(scoreSound, scoreLoaded);
        cameraShake = 1.0f;
        SpawnParticles({80, ball.position.y}, dangerColor, 35);

        ResetBall();
    }

    if (ball.position.x > SCREEN_WIDTH) {
        score1++;
        miss2++;

        PlaySfx(scoreSound, scoreLoaded);
        cameraShake = 1.0f;
        SpawnParticles({920, ball.position.y}, dangerColor, 35);

        ResetBall();
    }
}

void PingPongGame::UpdateBallTrail() {
    ballTrail.push_back(ball.position);

    if ((int)ballTrail.size() > 20) {
        ballTrail.erase(ballTrail.begin());
    }
}

void PingPongGame::SpawnParticles(Vector2 pos, Color color, int count) {
    for (int i = 0; i < count; i++) {
        Particle p;

        p.position = pos;
        p.velocity = {
            (float)GetRandomValue(-180, 180),
            (float)GetRandomValue(-180, 180)
        };

        p.radius = (float)GetRandomValue(3, 7);
        p.life = (float)GetRandomValue(35, 80) / 100.0f;
        p.color = color;

        particles.push_back(p);
    }
}

void PingPongGame::UpdateParticles() {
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

bool PingPongGame::ButtonClicked(Rectangle rect) const {
    return CheckCollisionPointRec(GetMousePosition(), rect) &&
           IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
}

bool PingPongGame::ButtonHovered(Rectangle rect) const {
    return CheckCollisionPointRec(GetMousePosition(), rect);
}

const char* PingPongGame::DifficultyText() const {
    if (difficulty == EASY) return "EASY";
    if (difficulty == NORMAL) return "NORMAL";
    return "HARD";
}

const char* PingPongGame::ModeText() const {
    if (mode == PLAY_AI) return "VS COMPUTER";
    if (mode == PLAY_2P) return "2 PLAYER";
    if (mode == PAUSED) return "PAUSED";
    if (mode == GAME_OVER) return "GAME OVER";
    return "MENU";
}

void PingPongGame::Draw() {
    float shakeX = 0.0f;
    float shakeY = 0.0f;

    if (cameraShake > 0.0f) {
        shakeX = (float)GetRandomValue(-4, 4) * cameraShake;
        shakeY = (float)GetRandomValue(-3, 3) * cameraShake;
    }

    BeginMode2D({{shakeX, shakeY}, {0, 0}, 0.0f, 1.0f});

    DrawBackground();
    DrawTopPanel();

    if (mode == MENU) {
        DrawMenu();
    }
    else if (mode == PLAY_AI || mode == PLAY_2P) {
        DrawGame();
        DrawButtons();
    }
    else if (mode == GAME_OVER) {
        DrawGame();
        DrawGameOver();
    }
    else if (mode == PAUSED) {
        DrawGame();
        DrawPauseScreen();
    }

    EndMode2D();
}

void PingPongGame::DrawBackground() {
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

void PingPongGame::DrawTopPanel() {
    Rectangle top = {60, 25, 880, 92};

    DrawRectangleRounded(top, 0.10f, 16, panelColor);
    DrawRectangleRoundedLinesEx(top, 0.10f, 16, 2, Fade(primaryColor, 0.35f));

    DrawText("PING PONG ARENA", 90, 43, 31, textColor);
    DrawText(TextFormat("Mode: %s | Difficulty: %s", ModeText(), DifficultyText()), 92, 80, 16, mutedText);

    Rectangle p1Box = {505, 43, 90, 50};
    Rectangle p2Box = {610, 43, 90, 50};
    Rectangle timeBox = {715, 43, 90, 50};
    Rectangle missBox = {820, 43, 90, 50};

    DrawRectangleRounded(p1Box, 0.18f, 10, Fade(WHITE, 0.75f));
    DrawRectangleRounded(p2Box, 0.18f, 10, Fade(WHITE, 0.75f));
    DrawRectangleRounded(timeBox, 0.18f, 10, Fade(WHITE, 0.75f));
    DrawRectangleRounded(missBox, 0.18f, 10, Fade(WHITE, 0.75f));

    DrawRectangleRoundedLinesEx(p1Box, 0.18f, 10, 2, Fade(primaryColor, 0.45f));
    DrawRectangleRoundedLinesEx(p2Box, 0.18f, 10, 2, Fade(secondaryColor, 0.45f));
    DrawRectangleRoundedLinesEx(timeBox, 0.18f, 10, 2, Fade(warningColor, 0.45f));
    DrawRectangleRoundedLinesEx(missBox, 0.18f, 10, 2, Fade(dangerColor, 0.45f));

    DrawText("P1", 535, 49, 13, mutedText);
    DrawText(TextFormat("%d", score1), 535, 67, 22, primaryColor);

    DrawText("P2", 640, 49, 13, mutedText);
    DrawText(TextFormat("%d", score2), 640, 67, 22, secondaryColor);

    DrawText("TIME", 743, 49, 13, mutedText);
    DrawText(TextFormat("%02d", (int)timer), 743, 67, 22, warningColor);

    DrawText("MISS", 848, 49, 13, mutedText);
    DrawText(TextFormat("%d-%d", miss1, miss2), 845, 67, 22, dangerColor);
}

void PingPongGame::DrawMenu() {
    Rectangle box = {230, 155, 540, 500};

    DrawRectangleRounded(box, 0.08f, 16, panelColor);
    DrawRectangleRoundedLinesEx(box, 0.08f, 16, 3, Fade(primaryColor, 0.45f));

    DrawText("SELECT GAME MODE", 315, 200, 38, textColor);
    DrawText("Choose mode, difficulty and start playing", 325, 245, 18, mutedText);

    DrawButton({310, 300, 380, 48}, "PLAYER VS COMPUTER", primaryColor);
    DrawButton({310, 365, 380, 48}, "PLAYER VS PLAYER", primaryColor);

    DrawText("DIFFICULTY", 430, 425, 19, warningColor);

    DrawButton({300, 450, 120, 42}, difficulty == EASY ? "EASY ✓" : "EASY", primaryColor, 15);
    DrawButton({440, 450, 120, 42}, difficulty == NORMAL ? "NORMAL ✓" : "NORMAL", primaryColor, 15);
    DrawButton({580, 450, 120, 42}, difficulty == HARD ? "HARD ✓" : "HARD", primaryColor, 15);

    DrawToggleButton({385, 525, 230, 45}, "Sound", soundOn);
    DrawButton({410, 585, 180, 42}, "EXIT", dangerColor);

    DrawText("P1: Mouse Control | P2: AI or UP/DOWN Keys", 320, 675, 17, primaryColor);
}

void PingPongGame::DrawGame() {
    Rectangle arena = {40, 130, 920, 535};

    DrawRectangleRounded(arena, 0.03f, 12, arenaColor);
    DrawRectangleRoundedLinesEx(arena, 0.03f, 12, 3, Fade(primaryColor, 0.45f));

    DrawRectangleGradientV(
        45,
        135,
        910,
        525,
        {250, 253, 255, 255},
        {235, 246, 255, 255}
    );

    for (int y = 145; y < 650; y += 42) {
        DrawRectangle(SCREEN_WIDTH / 2 - 2, y, 4, 24, Fade(arenaLineColor, 0.35f));
    }

    DrawCircleLines(SCREEN_WIDTH / 2, 398, 95, Fade(arenaLineColor, 0.20f));
    DrawLineEx({40, 130}, {960, 130}, 3, Fade(arenaLineColor, 0.25f));
    DrawLineEx({40, 665}, {960, 665}, 3, Fade(arenaLineColor, 0.25f));

    DrawRectangleRounded(
        {player1.rect.x - 7, player1.rect.y - 7, player1.rect.width + 14, player1.rect.height + 14},
        0.35f,
        10,
        Fade(primaryColor, 0.22f)
    );

    DrawRectangleRounded(
        {player2.rect.x - 7, player2.rect.y - 7, player2.rect.width + 14, player2.rect.height + 14},
        0.35f,
        10,
        Fade(secondaryColor, 0.22f)
    );

    DrawRectangleRounded(player1.rect, 0.35f, 10, primaryColor);
    DrawRectangleRounded(player2.rect, 0.35f, 10, secondaryColor);

    DrawRectangleRoundedLinesEx(player1.rect, 0.35f, 10, 2, WHITE);
    DrawRectangleRoundedLinesEx(player2.rect, 0.35f, 10, 2, WHITE);

    for (int i = 0; i < (int)ballTrail.size(); i++) {
        float alpha = (float)i / (float)ballTrail.size();
        DrawCircleV(ballTrail[i], ball.radius * alpha, Fade(primaryColor, alpha * 0.30f));
    }

    DrawCircleV(ball.position, ball.radius + 10, Fade(primaryColor, 0.18f));
    DrawCircleV(ball.position, ball.radius + 5, Fade(secondaryColor, 0.25f));
    DrawCircleV(ball.position, ball.radius, primaryColor);
    DrawCircleV(ball.position, ball.radius - 4, WHITE);
    DrawCircleLines((int)ball.position.x, (int)ball.position.y, ball.radius + 3, primaryColor);

    if (serveDelay > 0.0f) {
        DrawText("GET READY!", 410, 365, 36, warningColor);
    }

    if (mode == PLAY_AI) {
        DrawText("Player 1: Mouse   |   Player 2: Computer AI", 315, 640, 18, mutedText);
    }
    else {
        DrawText("Player 1: Mouse   |   Player 2: UP / DOWN keys", 315, 640, 18, mutedText);
    }
}

void PingPongGame::DrawGameOver() {
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, {255, 255, 255, 195});

    Rectangle box = {250, 220, 500, 345};

    DrawRectangleRounded(box, 0.08f, 16, panelColor);
    DrawRectangleRoundedLinesEx(box, 0.08f, 16, 3, dangerColor);

    DrawText("GAME OVER", 340, 255, 46, dangerColor);

    if (score1 > score2) {
        DrawText("PLAYER 1 WINS!", 330, 335, 32, primaryColor);
    }
    else if (score2 > score1) {
        DrawText("PLAYER 2 WINS!", 330, 335, 32, secondaryColor);
    }
    else {
        DrawText("MATCH DRAW!", 360, 335, 32, mutedText);
    }

    DrawText(TextFormat("Final Score: %d - %d", score1, score2), 360, 390, 24, textColor);

    DrawButton({375, 445, 250, 45}, "BACK TO MENU", dangerColor);
    DrawButton({375, 500, 250, 45}, "PLAY AGAIN", primaryColor);
}

void PingPongGame::DrawPauseScreen() {
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, {255, 255, 255, 185});

    Rectangle box = {310, 245, 380, 300};

    DrawRectangleRounded(box, 0.08f, 16, panelColor);
    DrawRectangleRoundedLinesEx(box, 0.08f, 16, 3, warningColor);

    DrawText("PAUSED", 405, 280, 44, warningColor);

    DrawButton({380, 350, 240, 45}, "RESUME", primaryColor);
    DrawButton({380, 410, 240, 45}, "MAIN MENU", dangerColor);
    DrawButton({380, 470, 240, 45}, "RESTART", primaryColor);
}

void PingPongGame::DrawButtons() {
    DrawButton({235, 685, 170, 40}, "MENU", dangerColor, 16);
    DrawButton({420, 685, 150, 40}, "RESET", primaryColor, 16);
    DrawButton({585, 685, 150, 40}, "PAUSE", primaryColor, 16);
    DrawButton({750, 685, 170, 40}, soundOn ? "SOUND ON" : "SOUND OFF", primaryColor, 16);
}

void PingPongGame::DrawButton(Rectangle rect, const char* text, Color color, int fontSize) {
    bool hovered = ButtonHovered(rect);

    bool isExit =
        TextIsEqual(text, "EXIT") ||
        TextIsEqual(text, "MENU") ||
        TextIsEqual(text, "MAIN MENU") ||
        TextIsEqual(text, "BACK TO MENU");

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

void PingPongGame::DrawToggleButton(Rectangle rect, const char* text, bool enabled) {
    DrawButton(
        rect,
        TextFormat("%s: %s", text, enabled ? "ON" : "OFF"),
        primaryColor,
        16
    );
}

bool PingPongGame::WantsToExit() const {
    return wantsExit;
}