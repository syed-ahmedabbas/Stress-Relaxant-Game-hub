#include "GameHub.h"
#include <cmath>
#include <algorithm>

GameHub::GameHub() {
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

    state = HUB_MENU;
    selectedGame = GAME_NONE;
    activeGame = GAME_NONE;

    animationTimer = 0.0f;
    transitionTimer = 0.0f;
    shakeTimer = 0.0f;
    impactTimer = 0.0f;

    dropY = -220.0f;
    dropVelocity = 0.0f;
    impactDone = false;

    snakeHeadX = -260.0f;
    snakeTailX = -760.0f;
    snakeMouthOpen = 0.0f;
    snakeMenuEatAlpha = 0.0f;
    snakeBiteDone = false;

    ballX = 500.0f;
    ballY = 360.0f;
    ballVX = 700.0f;
    ballVY = 420.0f;
    leftPaddleY = 300.0f;
    rightPaddleY = 300.0f;

    wantsExit = false;
    soundOn = true;

    audioReady = false;
    ownsAudio = false;

    clickLoaded = false;
    impactLoaded = false;
    softFallLoaded = false;
    biteLoaded = false;
    whooshLoaded = false;
    flipLoaded = false;
    bounceLoaded = false;
    breakLoaded = false;

    symbolFontLoaded = false;
    symbolFont = GetFontDefault();

    if (!IsAudioDeviceReady()) {
        InitAudioDevice();
        ownsAudio = true;
    }

    audioReady = IsAudioDeviceReady();

    int queenCodepoints[] = {
        0x265B
    };

    if (FileExists("assets/fonts/chess.ttf")) {
        symbolFont = LoadFontEx("assets/fonts/chess.ttf", 180, queenCodepoints, 1);
        SetTextureFilter(symbolFont.texture, TEXTURE_FILTER_BILINEAR);
        symbolFontLoaded = true;
    }
    else if (FileExists("chess.ttf")) {
        symbolFont = LoadFontEx("chess.ttf", 180, queenCodepoints, 1);
        SetTextureFilter(symbolFont.texture, TEXTURE_FILTER_BILINEAR);
        symbolFontLoaded = true;
    }

    LoadGeneratedSounds();
    CreateCards();
    LoadCardImages();
}

GameHub::~GameHub() {
    CloseActiveGame();
    UnloadCardImages();
    UnloadGeneratedSounds();

    if (symbolFontLoaded) {
        UnloadFont(symbolFont);
    }

    if (ownsAudio && audioReady) {
        CloseAudioDevice();
    }
}

Sound GameHub::CreateTone(float frequency, float duration, float volume) {
    const int sampleRate = 44100;
    int sampleCount = (int)(sampleRate * duration);

    short* samples = new short[sampleCount];

    for (int i = 0; i < sampleCount; i++) {
        float t = (float)i / sampleRate;
        float envelope = 1.0f;

        if (i < sampleCount * 0.08f) {
            envelope = (float)i / (sampleCount * 0.08f);
        }
        else if (i > sampleCount * 0.68f) {
            envelope = 1.0f - ((float)i - sampleCount * 0.68f) / (sampleCount * 0.32f);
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

void GameHub::LoadGeneratedSounds() {
    if (!audioReady) return;

    clickSound = CreateTone(520.0f, 0.07f, 0.35f);
    impactSound = CreateTone(85.0f, 0.42f, 0.60f);
    softFallSound = CreateTone(360.0f, 0.55f, 0.20f);
    biteSound = CreateTone(180.0f, 0.18f, 0.48f);
    whooshSound = CreateTone(260.0f, 0.25f, 0.32f);
    flipSound = CreateTone(820.0f, 0.12f, 0.30f);
    bounceSound = CreateTone(600.0f, 0.07f, 0.33f);
    breakSound = CreateTone(170.0f, 0.42f, 0.50f);

    clickLoaded = true;
    impactLoaded = true;
    softFallLoaded = true;
    biteLoaded = true;
    whooshLoaded = true;
    flipLoaded = true;
    bounceLoaded = true;
    breakLoaded = true;
}

void GameHub::UnloadGeneratedSounds() {
    if (!audioReady) return;

    if (clickLoaded) UnloadSound(clickSound);
    if (impactLoaded) UnloadSound(impactSound);
    if (softFallLoaded) UnloadSound(softFallSound);
    if (biteLoaded) UnloadSound(biteSound);
    if (whooshLoaded) UnloadSound(whooshSound);
    if (flipLoaded) UnloadSound(flipSound);
    if (bounceLoaded) UnloadSound(bounceSound);
    if (breakLoaded) UnloadSound(breakSound);

    clickLoaded = false;
    impactLoaded = false;
    softFallLoaded = false;
    biteLoaded = false;
    whooshLoaded = false;
    flipLoaded = false;
    bounceLoaded = false;
    breakLoaded = false;
}

void GameHub::PlaySfx(Sound sound, bool loaded) {
    if (!soundOn || !audioReady || !loaded) return;
    PlaySound(sound);
}

void GameHub::CreateCards() {
    cards.clear();

    const int cardW = 250;
    const int cardH = 130;
    const int gapX = 45;
    const int gapY = 30;

    const int startX = 80;
    const int startY = 160;

    GameCard cardList[9] = {
        {
            GAME_CHESS,
            "CHESS",
            "Classic strategy",
            {0, 0, (float)cardW, (float)cardH},
            {245, 167, 35, 255},
            {255, 215, 90, 255},
            "Q",
            "assets/game_icons/chess.png",
            {},
            false,
            1.0f
        },
        {
            GAME_MEMORY,
            "MEMORY",
            "Match the cards",
            {0, 0, (float)cardW, (float)cardH},
            {0, 145, 220, 255},
            {90, 205, 255, 255},
            "◆",
            "assets/game_icons/memory.png",
            {},
            false,
            1.0f
        },
        {
            GAME_PINGPONG,
            "PING PONG",
            "Fast arcade match",
            {0, 0, (float)cardW, (float)cardH},
            {20, 170, 105, 255},
            {120, 230, 160, 255},
            "●",
            "assets/game_icons/pingpong.png",
            {},
            false,
            1.0f
        },
        {
            GAME_SLIDE,
            "SLIDE PUZZLE",
            "Arrange tiles",
            {0, 0, (float)cardW, (float)cardH},
            {160, 95, 220, 255},
            {220, 170, 255, 255},
            "▦",
            "assets/game_icons/slidepuzzle.png",
            {},
            false,
            1.0f
        },
        {
            GAME_SNAKE,
            "SNAKE",
            "Eat and grow",
            {0, 0, (float)cardW, (float)cardH},
            {0, 155, 110, 255},
            {100, 230, 170, 255},
            "S",
            "assets/game_icons/snake.png",
            {},
            false,
            1.0f
        },
        {
            GAME_TICTACTOE,
            "TIC TAC TOE",
            "X and O battle",
            {0, 0, (float)cardW, (float)cardH},
            {235, 80, 80, 255},
            {255, 150, 150, 255},
            "OXO",
            "assets/game_icons/tictactoe.png",
            {},
            false,
            1.0f
        },
        {
            GAME_WORDSEARCH,
            "WORD SEARCH",
            "Find hidden words",
            {0, 0, (float)cardW, (float)cardH},
            {0, 105, 220, 255},
            {80, 170, 255, 255},
            "ABC",
            "assets/game_icons/wordsearch.png",
            {},
            false,
            1.0f
        },
        {
            GAME_SUDOKU,
            "SUDOKU",
            "Calm number grid",
            {0, 0, (float)cardW, (float)cardH},
            {0, 105, 220, 255},
            {80, 170, 255, 255},
            "9",
            "assets/game_icons/sudoku.png",
            {},
            false,
            1.0f
        },
        {
            GAME_MINESWEEPER,
            "MINESWEEPER",
            "Reveal safe cells",
            {0, 0, (float)cardW, (float)cardH},
            {220, 120, 45, 255},
            {255, 190, 90, 255},
            "*",
            "assets/game_icons/minesweeper.png",
            {},
            false,
            1.0f
        }
    };

    for (int i = 0; i < 9; i++) {
        int row = i / 3;
        int col = i % 3;

        cardList[i].rect.x = (float)(startX + col * (cardW + gapX));
        cardList[i].rect.y = (float)(startY + row * (cardH + gapY));

        cards.push_back(cardList[i]);
    }
}

void GameHub::LoadCardImages() {
    for (int i = 0; i < (int)cards.size(); i++) {
        if (FileExists(cards[i].imagePath)) {
            cards[i].image = LoadTexture(cards[i].imagePath);
            cards[i].imageLoaded = cards[i].image.id != 0;
        }
        else {
            cards[i].imageLoaded = false;
        }
    }
}

void GameHub::UnloadCardImages() {
    for (int i = 0; i < (int)cards.size(); i++) {
        if (cards[i].imageLoaded) {
            UnloadTexture(cards[i].image);
            cards[i].imageLoaded = false;
        }
    }
}

bool GameHub::ButtonClicked(Rectangle rect) const {
    return CheckCollisionPointRec(GetMousePosition(), rect) &&
           IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
}

bool GameHub::ButtonHovered(Rectangle rect) const {
    return CheckCollisionPointRec(GetMousePosition(), rect);
}

void GameHub::Update() {
    float dt = GetFrameTime();
    animationTimer += dt;

    if (shakeTimer > 0.0f) {
        shakeTimer -= dt * 6.5f;
        if (shakeTimer < 0.0f) shakeTimer = 0.0f;
    }

    if (impactTimer > 0.0f) {
        impactTimer -= dt;
        if (impactTimer < 0.0f) impactTimer = 0.0f;
    }

    if (state == HUB_MENU) {
        UpdateMenu();
    }
    else if (state == HUB_TRANSITION) {
        UpdateTransition();
    }
    else if (state == HUB_PLAYING) {
        UpdatePlaying();
    }
}

void GameHub::UpdateMenu() {
    if (IsKeyPressed(KEY_ESCAPE)) {
        wantsExit = true;
        return;
    }

    Rectangle exitBtn = {410, 695, 180, 40};
    Rectangle soundBtn = {760, 695, 160, 40};

    if (ButtonClicked(exitBtn)) {
        wantsExit = true;
        PlaySfx(clickSound, clickLoaded);
        return;
    }

    if (ButtonClicked(soundBtn)) {
        soundOn = !soundOn;
        PlaySfx(clickSound, clickLoaded);
        return;
    }

    for (int i = 0; i < (int)cards.size(); i++) {
        bool hovered = ButtonHovered(cards[i].rect);
        float target = hovered ? 1.04f : 1.0f;

        if (cards[i].hoverScale < target) cards[i].hoverScale += GetFrameTime() * 6.0f;
        if (cards[i].hoverScale > target) cards[i].hoverScale -= GetFrameTime() * 6.0f;

        if (cards[i].hoverScale < 1.0f) cards[i].hoverScale = 1.0f;
        if (cards[i].hoverScale > 1.04f) cards[i].hoverScale = 1.04f;

        if (ButtonClicked(cards[i].rect)) {
            StartTransition(cards[i].id);
            return;
        }
    }
}

void GameHub::StartTransition(GameId id) {
    selectedGame = id;
    state = HUB_TRANSITION;

    transitionTimer = 0.0f;
    shakeTimer = 0.0f;
    impactTimer = 0.0f;

    dropY = -220.0f;
    dropVelocity = 0.0f;
    impactDone = false;

    snakeHeadX = -260.0f;
    snakeTailX = -760.0f;
    snakeMouthOpen = 0.0f;
    snakeMenuEatAlpha = 0.0f;
    snakeBiteDone = false;

    ballX = 500.0f;
    ballY = 360.0f;
    ballVX = 700.0f;
    ballVY = 420.0f;
    leftPaddleY = 300.0f;
    rightPaddleY = 300.0f;

    fallingLetters.clear();
    puzzlePieces.clear();

    if (id == GAME_WORDSEARCH) {
        PrepareWordSearchTransition();
        PlaySfx(softFallSound, softFallLoaded);
    }
    else if (id == GAME_SLIDE) {
        PreparePuzzleTransition();
        PlaySfx(whooshSound, whooshLoaded);
    }
    else if (id == GAME_SUDOKU) {
        PlaySfx(softFallSound, softFallLoaded);
    }
    else if (id == GAME_MINESWEEPER) {
        PlaySfx(breakSound, breakLoaded);
    }
    else {
        PlaySfx(whooshSound, whooshLoaded);
    }
}

void GameHub::PrepareWordSearchTransition() {
    const char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";

    for (int i = 0; i < 140; i++) {
        FallingLetter l;

        l.letter = alphabet[GetRandomValue(0, 25)];
        l.position = {
            (float)GetRandomValue(30, 970),
            (float)GetRandomValue(-850, -40)
        };

        l.velocity = {
            (float)GetRandomValue(-25, 25),
            (float)GetRandomValue(210, 420)
        };

        l.rotation = (float)GetRandomValue(-40, 40);
        l.rotationSpeed = (float)GetRandomValue(-120, 120);
        l.landed = false;

        fallingLetters.push_back(l);
    }
}

void GameHub::PreparePuzzleTransition() {
    const int cols = 5;
    const int rows = 4;

    float pieceW = (float)SCREEN_WIDTH / cols;
    float pieceH = (float)SCREEN_HEIGHT / rows;

    for (int y = 0; y < rows; y++) {
        for (int x = 0; x < cols; x++) {
            PuzzlePiece p;

            p.rect = {
                x * pieceW,
                y * pieceH,
                pieceW,
                pieceH
            };

            p.position = {x * pieceW, y * pieceH};

            float centerX = p.position.x + pieceW / 2.0f;
            float centerY = p.position.y + pieceH / 2.0f;

            p.velocity = {
                (centerX - 500.0f) * 1.8f + (float)GetRandomValue(-120, 120),
                (centerY - 375.0f) * 1.8f + (float)GetRandomValue(-120, 120)
            };

            p.rotation = 0.0f;
            p.rotationSpeed = (float)GetRandomValue(-180, 180);

            puzzlePieces.push_back(p);
        }
    }
}

void GameHub::UpdateTransition() {
    float dt = GetFrameTime();
    transitionTimer += dt;

    if (selectedGame == GAME_CHESS) UpdateChessTransition(dt);
    else if (selectedGame == GAME_WORDSEARCH) UpdateWordSearchTransition(dt);
    else if (selectedGame == GAME_SNAKE) UpdateSnakeTransition(dt);
    else if (selectedGame == GAME_TICTACTOE) UpdateTicTacToeTransition(dt);
    else if (selectedGame == GAME_SLIDE) UpdatePuzzleTransition(dt);
    else if (selectedGame == GAME_MEMORY) UpdateMemoryTransition(dt);
    else if (selectedGame == GAME_PINGPONG) UpdatePingPongTransition(dt);
    else if (selectedGame == GAME_SUDOKU) UpdateSudokuTransition(dt);
    else if (selectedGame == GAME_MINESWEEPER) UpdateMinesweeperTransition(dt);
    else UpdateDefaultTransition(dt);
}

void GameHub::UpdateChessTransition(float dt) {
    const float groundY = 360.0f;

    if (!impactDone) {
        dropVelocity += 2300.0f * dt;
        dropY += dropVelocity * dt;

        if (dropY >= groundY) {
            dropY = groundY;
            dropVelocity = 0.0f;
            impactDone = true;
            shakeTimer = 1.0f;
            impactTimer = 0.75f;
            PlaySfx(impactSound, impactLoaded);
        }
    }
    else {
        dropY = groundY;
        dropVelocity = 0.0f;
    }

    if (transitionTimer >= 2.85f) {
        LaunchSelectedGame();
    }
}

void GameHub::UpdateTicTacToeTransition(float dt) {
    const float groundY = 330.0f;

    if (!impactDone) {
        dropVelocity += 2300.0f * dt;
        dropY += dropVelocity * dt;

        if (dropY >= groundY) {
            dropY = groundY;
            dropVelocity = 0.0f;
            impactDone = true;
            shakeTimer = 1.0f;
            impactTimer = 0.75f;
            PlaySfx(impactSound, impactLoaded);
        }
    }
    else {
        dropY = groundY;
        dropVelocity = 0.0f;
    }

    if (transitionTimer >= 2.75f) {
        LaunchSelectedGame();
    }
}

void GameHub::UpdateSnakeTransition(float dt) {
    snakeHeadX += 520.0f * dt;
    snakeTailX += 520.0f * dt;

    if (snakeHeadX > 350.0f && !snakeBiteDone) {
        snakeBiteDone = true;
        PlaySfx(biteSound, biteLoaded);
        shakeTimer = 0.35f;
    }

    if (snakeHeadX > 350.0f && snakeHeadX < 720.0f) {
        snakeMouthOpen = 1.0f;
        snakeMenuEatAlpha += dt * 1.4f;
        if (snakeMenuEatAlpha > 1.0f) snakeMenuEatAlpha = 1.0f;
    }
    else {
        snakeMouthOpen -= dt * 3.0f;
        if (snakeMouthOpen < 0.0f) snakeMouthOpen = 0.0f;
    }

    if (transitionTimer >= 3.35f) {
        LaunchSelectedGame();
    }
}

void GameHub::UpdatePingPongTransition(float dt) {
    ballX += ballVX * dt;
    ballY += ballVY * dt;

    if (ballX < 180.0f) {
        ballX = 180.0f;
        ballVX *= -1.0f;
        shakeTimer = 0.18f;
        PlaySfx(bounceSound, bounceLoaded);
    }

    if (ballX > 820.0f) {
        ballX = 820.0f;
        ballVX *= -1.0f;
        shakeTimer = 0.18f;
        PlaySfx(bounceSound, bounceLoaded);
    }

    if (ballY < 220.0f) {
        ballY = 220.0f;
        ballVY *= -1.0f;
        PlaySfx(bounceSound, bounceLoaded);
    }

    if (ballY > 530.0f) {
        ballY = 530.0f;
        ballVY *= -1.0f;
        PlaySfx(bounceSound, bounceLoaded);
    }

    float targetLeft = ballY - 75.0f + sinf(animationTimer * 3.0f) * 25.0f;
    float targetRight = ballY - 75.0f + cosf(animationTimer * 3.0f) * 25.0f;

    leftPaddleY += (targetLeft - leftPaddleY) * dt * 6.5f;
    rightPaddleY += (targetRight - rightPaddleY) * dt * 6.5f;

    if (leftPaddleY < 220.0f) leftPaddleY = 220.0f;
    if (leftPaddleY > 410.0f) leftPaddleY = 410.0f;

    if (rightPaddleY < 220.0f) rightPaddleY = 220.0f;
    if (rightPaddleY > 410.0f) rightPaddleY = 410.0f;

    if (transitionTimer >= 2.7f) {
        LaunchSelectedGame();
    }
}

void GameHub::UpdateWordSearchTransition(float dt) {
    bool allLanded = true;

    for (int i = 0; i < (int)fallingLetters.size(); i++) {
        if (!fallingLetters[i].landed) {
            fallingLetters[i].position.x += fallingLetters[i].velocity.x * dt;
            fallingLetters[i].position.y += fallingLetters[i].velocity.y * dt;
            fallingLetters[i].rotation += fallingLetters[i].rotationSpeed * dt;

            float ground = 580.0f + (float)((i % 7) * 4);

            if (fallingLetters[i].position.y >= ground) {
                fallingLetters[i].position.y = ground;
                fallingLetters[i].velocity = {0, 0};
                fallingLetters[i].landed = true;
            }
        }

        if (!fallingLetters[i].landed) {
            allLanded = false;
        }
    }

    if (allLanded && !impactDone) {
        impactDone = true;
        impactTimer = 0.55f;
        shakeTimer = 0.25f;
        PlaySfx(softFallSound, softFallLoaded);
    }

    if (transitionTimer >= 3.15f) {
        LaunchSelectedGame();
    }
}

void GameHub::UpdatePuzzleTransition(float dt) {
    if (transitionTimer > 0.75f && !impactDone) {
        impactDone = true;
        shakeTimer = 0.9f;
        impactTimer = 0.8f;
        PlaySfx(breakSound, breakLoaded);
    }

    if (impactDone) {
        for (int i = 0; i < (int)puzzlePieces.size(); i++) {
            puzzlePieces[i].position.x += puzzlePieces[i].velocity.x * dt;
            puzzlePieces[i].position.y += puzzlePieces[i].velocity.y * dt;
            puzzlePieces[i].velocity.y += 260.0f * dt;
            puzzlePieces[i].rotation += puzzlePieces[i].rotationSpeed * dt;
        }
    }

    if (transitionTimer >= 2.75f) {
        LaunchSelectedGame();
    }
}

void GameHub::UpdateMemoryTransition(float dt) {
    if (transitionTimer > 0.65f && !impactDone) {
        impactDone = true;
        impactTimer = 0.5f;
        PlaySfx(flipSound, flipLoaded);
    }

    if (transitionTimer >= 2.35f) {
        LaunchSelectedGame();
    }
}

void GameHub::UpdateSudokuTransition(float dt) {
    if (transitionTimer > 0.85f && !impactDone) {
        impactDone = true;
        impactTimer = 0.45f;
        PlaySfx(softFallSound, softFallLoaded);
    }

    if (transitionTimer >= 2.55f) {
        LaunchSelectedGame();
    }
}

void GameHub::UpdateMinesweeperTransition(float dt) {
    if (transitionTimer > 0.85f && !impactDone) {
        impactDone = true;
        shakeTimer = 0.75f;
        impactTimer = 0.65f;
        PlaySfx(breakSound, breakLoaded);
    }

    if (transitionTimer >= 2.65f) {
        LaunchSelectedGame();
    }
}

void GameHub::UpdateDefaultTransition(float dt) {
    const float groundY = 360.0f;

    if (!impactDone) {
        dropVelocity += 2100.0f * dt;
        dropY += dropVelocity * dt;

        if (dropY >= groundY) {
            dropY = groundY;
            dropVelocity = 0.0f;
            impactDone = true;
            shakeTimer = 0.65f;
            impactTimer = 0.5f;
            PlaySfx(impactSound, impactLoaded);
        }
    }
    else {
        dropY = groundY;
        dropVelocity = 0.0f;
    }

    if (transitionTimer >= 2.3f) {
        LaunchSelectedGame();
    }
}

void GameHub::LaunchSelectedGame() {
    CloseActiveGame();

    activeGame = selectedGame;

    if (selectedGame == GAME_CHESS) {
        chessGame = std::make_unique<ChessGame>();
    }
    else if (selectedGame == GAME_MEMORY) {
        memoryGame = std::make_unique<MemoryCardGame>();
    }
    else if (selectedGame == GAME_PINGPONG) {
        pingPongGame = std::make_unique<PingPongGame>();
    }
    else if (selectedGame == GAME_SLIDE) {
        slidePuzzleGame = std::make_unique<SlidePuzzleGame>();
    }
    else if (selectedGame == GAME_SNAKE) {
        snakeGame = std::make_unique<SnakeGame>();
    }
    else if (selectedGame == GAME_TICTACTOE) {
        ticTacToeGame = std::make_unique<TicTacToeGame>();
    }
    else if (selectedGame == GAME_WORDSEARCH) {
        wordSearchGame = std::make_unique<WordSearchGame>();
    }
    else if (selectedGame == GAME_SUDOKU) {
        sudokuGame = std::make_unique<SudokuGame>();
    }
    else if (selectedGame == GAME_MINESWEEPER) {
        minesweeperGame = std::make_unique<MinesweeperGame>();
    }

    selectedGame = GAME_NONE;
    state = HUB_PLAYING;
}

void GameHub::CloseActiveGame() {
    chessGame.reset();
    memoryGame.reset();
    pingPongGame.reset();
    slidePuzzleGame.reset();
    snakeGame.reset();
    ticTacToeGame.reset();
    wordSearchGame.reset();
    sudokuGame.reset();
    minesweeperGame.reset();

    activeGame = GAME_NONE;
}

void GameHub::UpdatePlaying() {
    if (IsKeyPressed(KEY_ESCAPE)) {
        CloseActiveGame();
        state = HUB_MENU;
        PlaySfx(clickSound, clickLoaded);
        return;
    }

    if (activeGame == GAME_CHESS && chessGame) {
        chessGame->Update();
        if (chessGame->WantsToExit()) {
            CloseActiveGame();
            state = HUB_MENU;
        }
    }
    else if (activeGame == GAME_MEMORY && memoryGame) {
        memoryGame->Update();
        if (memoryGame->WantsToExit()) {
            CloseActiveGame();
            state = HUB_MENU;
        }
    }
    else if (activeGame == GAME_PINGPONG && pingPongGame) {
        pingPongGame->Update();
        if (pingPongGame->WantsToExit()) {
            CloseActiveGame();
            state = HUB_MENU;
        }
    }
    else if (activeGame == GAME_SLIDE && slidePuzzleGame) {
        slidePuzzleGame->Update();
        if (slidePuzzleGame->WantsToExit()) {
            CloseActiveGame();
            state = HUB_MENU;
        }
    }
    else if (activeGame == GAME_SNAKE && snakeGame) {
        snakeGame->Update();
        if (snakeGame->WantsToExit()) {
            CloseActiveGame();
            state = HUB_MENU;
        }
    }
    else if (activeGame == GAME_TICTACTOE && ticTacToeGame) {
        ticTacToeGame->Update();
        if (ticTacToeGame->WantsToExit()) {
            CloseActiveGame();
            state = HUB_MENU;
        }
    }
    else if (activeGame == GAME_WORDSEARCH && wordSearchGame) {
        wordSearchGame->Update();
        if (wordSearchGame->WantsToExit()) {
            CloseActiveGame();
            state = HUB_MENU;
        }
    }
    else if (activeGame == GAME_SUDOKU && sudokuGame) {
        sudokuGame->Update();
        if (sudokuGame->WantsToExit()) {
            CloseActiveGame();
            state = HUB_MENU;
        }
    }
    else if (activeGame == GAME_MINESWEEPER && minesweeperGame) {
        minesweeperGame->Update();
        if (minesweeperGame->WantsToExit()) {
            CloseActiveGame();
            state = HUB_MENU;
        }
    }
    else {
        CloseActiveGame();
        state = HUB_MENU;
    }
}

void GameHub::Draw() {
    float shakeX = 0.0f;
    float shakeY = 0.0f;

    if (shakeTimer > 0.0f) {
        shakeX = (float)GetRandomValue(-9, 9) * shakeTimer;
        shakeY = (float)GetRandomValue(-7, 7) * shakeTimer;
    }

    BeginMode2D({{shakeX, shakeY}, {0, 0}, 0.0f, 1.0f});

    if (state == HUB_MENU) {
        DrawBackground();
        DrawMenu();
    }
    else if (state == HUB_TRANSITION) {
        DrawTransition();
    }
    else if (state == HUB_PLAYING) {
        if (activeGame == GAME_CHESS && chessGame) chessGame->Draw();
        else if (activeGame == GAME_MEMORY && memoryGame) memoryGame->Draw();
        else if (activeGame == GAME_PINGPONG && pingPongGame) pingPongGame->Draw();
        else if (activeGame == GAME_SLIDE && slidePuzzleGame) slidePuzzleGame->Draw();
        else if (activeGame == GAME_SNAKE && snakeGame) snakeGame->Draw();
        else if (activeGame == GAME_TICTACTOE && ticTacToeGame) ticTacToeGame->Draw();
        else if (activeGame == GAME_WORDSEARCH && wordSearchGame) wordSearchGame->Draw();
        else if (activeGame == GAME_SUDOKU && sudokuGame) sudokuGame->Draw();
        else if (activeGame == GAME_MINESWEEPER && minesweeperGame) minesweeperGame->Draw();
    }

    EndMode2D();
}

void GameHub::DrawBackground() {
    DrawRectangleGradientV(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, bgTop, bgBottom);

    DrawCircleGradient(140, 120, 220, Fade(primaryColor, 0.16f), Fade(primaryColor, 0.0f));
    DrawCircleGradient(880, 640, 260, Fade(secondaryColor, 0.14f), Fade(secondaryColor, 0.0f));

    for (int i = 0; i < 95; i++) {
        int x = (i * 97) % SCREEN_WIDTH;
        int y = (i * 53) % SCREEN_HEIGHT;
        float pulse = 0.10f + 0.08f * sinf(animationTimer * 2.0f + i);
        DrawCircle(x, y, 2, Fade(primaryColor, pulse));
    }
}

void GameHub::DrawHeader() {
    Rectangle top = {60, 25, 880, 95};

    DrawRectangleRounded(top, 0.10f, 16, panelColor);
    DrawRectangleRoundedLinesEx(top, 0.10f, 16, 2, Fade(primaryColor, 0.35f));

    DrawText("STRESS RELAXANT GAMES", 90, 43, 34, textColor);
    DrawText("Choose a relaxing game from the collection", 92, 80, 17, mutedText);

    DrawText("9 Games Collection", 720, 45, 20, primaryColor);
    DrawText("ESC: Exit / Back", 745, 75, 16, warningColor);
}

void GameHub::DrawMenu() {
    DrawHeader();

    for (int i = 0; i < (int)cards.size(); i++) {
        DrawCard(cards[i]);
    }

    DrawHubButton({410, 695, 180, 40}, "EXIT", dangerColor, {240, 80, 90, 255}, 18);
    DrawHubButton({760, 695, 160, 40}, soundOn ? "SOUND ON" : "SOUND OFF", primaryColor, {25, 135, 245, 255}, 16);
}

void GameHub::DrawCard(GameCard& card) {
    bool hovered = ButtonHovered(card.rect);

    float scaledW = card.rect.width * card.hoverScale;
    float scaledH = card.rect.height * card.hoverScale;

    Rectangle r = {
        card.rect.x - (scaledW - card.rect.width) / 2,
        card.rect.y - (scaledH - card.rect.height) / 2,
        scaledW,
        scaledH
    };

    if (hovered) {
        DrawRectangleRounded(
            {r.x - 7, r.y - 7, r.width + 14, r.height + 14},
            0.12f,
            12,
            Fade(card.accentColor, 0.40f)
        );
    }

    DrawRectangleRounded(
        {r.x + 5, r.y + 6, r.width, r.height},
        0.12f,
        12,
        Fade(BLACK, 0.20f)
    );

    DrawRectangleRounded(r, 0.12f, 12, card.mainColor);

    if (card.imageLoaded) {
        Rectangle source = {
            0,
            0,
            (float)card.image.width,
            (float)card.image.height
        };

        Rectangle destination = {
            r.x,
            r.y,
            r.width,
            r.height
        };

        DrawTexturePro(
            card.image,
            source,
            destination,
            {0, 0},
            0.0f,
            WHITE
        );

        DrawRectangleRounded(
            r,
            0.12f,
            12,
            Fade(card.mainColor, 0.20f)
        );
    }
    else {
        DrawRectangleRounded(
            {r.x, r.y, r.width, r.height / 2},
            0.12f,
            12,
            Fade(WHITE, 0.20f)
        );

        DrawCircle(
            (int)(r.x + r.width - 48),
            (int)(r.y + 38),
            34,
            Fade(WHITE, 0.28f)
        );

        int symSize = 40;

        if (card.id == GAME_TICTACTOE || card.id == GAME_WORDSEARCH) {
            symSize = 25;
        }

        if (card.id == GAME_SUDOKU || card.id == GAME_MINESWEEPER) {
            symSize = 42;
        }

        int sw = MeasureText(card.symbol, symSize);

        DrawText(
            card.symbol,
            (int)(r.x + r.width - 48 - sw / 2),
            (int)(r.y + 22),
            symSize,
            WHITE
        );
    }

    DrawRectangleRoundedLinesEx(
        r,
        0.12f,
        12,
        3,
        Fade(BLACK, 0.30f)
    );

    DrawRectangleRounded(
        {r.x, r.y + r.height - 46, r.width, 46},
        0.10f,
        10,
        Fade(BLACK, 0.42f)
    );

    DrawText(
        card.title.c_str(),
        (int)r.x + 14,
        (int)r.y + 82,
        20,
        WHITE
    );

    DrawText(
        card.subtitle.c_str(),
        (int)r.x + 14,
        (int)r.y + 108,
        13,
        Fade(WHITE, 0.88f)
    );
}

void GameHub::DrawHubButton(Rectangle rect, const char* label, Color base, Color hover, int fontSize) {
    bool hovered = ButtonHovered(rect);
    Color finalColor = hovered ? hover : base;

    DrawRectangleRounded({rect.x + 2, rect.y + 3, rect.width, rect.height}, 0.25f, 12, Fade(BLACK, 0.16f));
    DrawRectangleRounded(rect, 0.25f, 12, finalColor);
    DrawRectangleRounded({rect.x, rect.y, rect.width, rect.height / 2}, 0.25f, 12, Fade(WHITE, hovered ? 0.16f : 0.10f));
    DrawRectangleRoundedLinesEx(rect, 0.25f, 12, 2, Fade(BLACK, 0.35f));

    int tw = MeasureText(label, fontSize);

    DrawText(
        label,
        (int)(rect.x + rect.width / 2 - tw / 2),
        (int)(rect.y + rect.height / 2 - fontSize / 2),
        fontSize,
        WHITE
    );
}

void GameHub::DrawTransition() {
    DrawBackground();

    float fadeFake = 1.0f;

    if (selectedGame == GAME_SNAKE) {
        fadeFake = 1.0f - snakeMenuEatAlpha;
    }

    DrawFakeMenuForTransition(fadeFake);

    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(WHITE, 0.42f));

    if (selectedGame == GAME_CHESS) DrawChessTransition();
    else if (selectedGame == GAME_WORDSEARCH) DrawWordSearchTransition();
    else if (selectedGame == GAME_SNAKE) DrawSnakeTransition();
    else if (selectedGame == GAME_TICTACTOE) DrawTicTacToeTransition();
    else if (selectedGame == GAME_SLIDE) DrawPuzzleTransition();
    else if (selectedGame == GAME_MEMORY) DrawMemoryTransition();
    else if (selectedGame == GAME_PINGPONG) DrawPingPongTransition();
    else if (selectedGame == GAME_SUDOKU) DrawSudokuTransition();
    else if (selectedGame == GAME_MINESWEEPER) DrawMinesweeperTransition();
    else DrawDefaultTransition();

    float fadeOut = 0.0f;

    if (transitionTimer > 2.1f) {
        fadeOut = (transitionTimer - 2.1f) / 0.7f;
        if (selectedGame == GAME_SNAKE) fadeOut = (transitionTimer - 2.7f) / 0.6f;
        if (selectedGame == GAME_WORDSEARCH) fadeOut = (transitionTimer - 2.45f) / 0.7f;
        if (fadeOut < 0.0f) fadeOut = 0.0f;
        if (fadeOut > 1.0f) fadeOut = 1.0f;
    }

    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(WHITE, fadeOut));

    const char* title = GetTransitionTitle(selectedGame);
    int tw = MeasureText(title, 34);

    DrawText(
        title,
        SCREEN_WIDTH / 2 - tw / 2,
        640,
        34,
        Fade(GetTransitionColor(selectedGame), 1.0f - fadeOut * 0.4f)
    );
}

void GameHub::DrawFakeMenuForTransition(float alpha) {
    if (alpha <= 0.01f) return;

    Rectangle top = {60, 25, 880, 95};
    DrawRectangleRounded(top, 0.10f, 16, Fade(panelColor, alpha));
    DrawRectangleRoundedLinesEx(top, 0.10f, 16, 2, Fade(primaryColor, 0.35f * alpha));

    DrawText("STRESS RELAXANT GAMES", 90, 43, 34, Fade(textColor, alpha));
    DrawText("Choose a relaxing game from the collection", 92, 80, 17, Fade(mutedText, alpha));

    for (int i = 0; i < (int)cards.size(); i++) {
        Rectangle r = cards[i].rect;
        DrawRectangleRounded(r, 0.12f, 12, Fade(cards[i].mainColor, alpha));
        DrawRectangleRoundedLinesEx(r, 0.12f, 12, 2, Fade(BLACK, 0.25f * alpha));
        DrawText(cards[i].title.c_str(), (int)r.x + 14, (int)r.y + 82, 20, Fade(WHITE, alpha));
    }
}

void GameHub::DrawChessTransition() {
    DrawCircleGradient(500, 430, 260, Fade(warningColor, 0.18f), Fade(warningColor, 0.0f));

    if (symbolFontLoaded) {
        const char* queen = "♛";
        float fontSize = 145.0f;
        float spacing = 1.0f;

        Vector2 size = MeasureTextEx(symbolFont, queen, fontSize, spacing);

        Vector2 pos = {
            500.0f - size.x / 2.0f,
            dropY - size.y / 2.0f - 10.0f
        };

        DrawTextEx(symbolFont, queen, {pos.x + 5, pos.y + 6}, fontSize, spacing, Fade(BLACK, 0.24f));

        DrawTextEx(symbolFont, queen, {pos.x - 2, pos.y}, fontSize, spacing, Fade(WHITE, 0.50f));
        DrawTextEx(symbolFont, queen, {pos.x + 2, pos.y}, fontSize, spacing, Fade(WHITE, 0.50f));
        DrawTextEx(symbolFont, queen, {pos.x, pos.y - 2}, fontSize, spacing, Fade(WHITE, 0.50f));
        DrawTextEx(symbolFont, queen, {pos.x, pos.y + 2}, fontSize, spacing, Fade(WHITE, 0.50f));

        DrawTextEx(symbolFont, queen, pos, fontSize, spacing, textColor);
    }
    else {
        DrawText("Q", 455, (int)dropY - 80, 145, textColor);
    }

    if (impactDone) {
        DrawCircleGradient(500, 500, 230, Fade(warningColor, 0.28f), Fade(warningColor, 0.0f));
        DrawText("QUEEN LANDED", 365, 520, 34, primaryColor);
    }
}

void GameHub::DrawTicTacToeTransition() {
    DrawCircleGradient(500, 430, 260, Fade(dangerColor, 0.15f), Fade(dangerColor, 0.0f));

    DrawText("O", 365, (int)dropY - 25, 92, primaryColor);
    DrawText("X", 465, (int)dropY - 65, 140, dangerColor);
    DrawText("O", 610, (int)dropY - 25, 92, primaryColor);

    if (impactDone) {
        DrawText("OXO READY", 390, 520, 34, textColor);
    }
}

void GameHub::DrawSnakeTransition() {
    Rectangle box = {120, 210, 760, 300};

    DrawRectangleRounded(box, 0.12f, 18, Fade(successColor, 0.08f));
    DrawRectangleRoundedLinesEx(box, 0.12f, 18, 4, successColor);

    float headY = 360.0f + sinf(animationTimer * 5.0f) * 18.0f;

    for (int i = 26; i >= 0; i--) {
        float x = snakeHeadX - i * 22.0f;
        float y = headY + sinf(animationTimer * 4.0f + i * 0.45f) * 28.0f;

        if (x > box.x + 22 && x < box.x + box.width - 22) {
            DrawCircle((int)x, (int)y, 16, successColor);
            DrawCircle((int)x, (int)y - 5, 6, Fade(WHITE, 0.16f));
        }
    }

    if (snakeHeadX > box.x + 30 && snakeHeadX < box.x + box.width - 30) {
        DrawCircle((int)snakeHeadX, (int)headY, 27, successColor);

        DrawCircle((int)snakeHeadX + 10, (int)headY - 10, 4, WHITE);
        DrawCircle((int)snakeHeadX + 10, (int)headY + 10, 4, WHITE);

        if (snakeMouthOpen > 0.1f) {
            DrawTriangle(
                {snakeHeadX + 15, headY},
                {snakeHeadX + 45, headY - 22 * snakeMouthOpen},
                {snakeHeadX + 45, headY + 22 * snakeMouthOpen},
                bgBottom
            );
        }
    }

    DrawText("SNAKE EATING MENU", 330, 550, 34, textColor);
}

void GameHub::DrawPingPongTransition() {
    DrawRectangleRounded({140, 190, 720, 380}, 0.06f, 14, Fade(primaryColor, 0.08f));
    DrawRectangleRoundedLinesEx({140, 190, 720, 380}, 0.06f, 14, 3, primaryColor);

    DrawLine(500, 190, 500, 570, Fade(primaryColor, 0.35f));

    DrawRectangleRounded({170, leftPaddleY, 18, 120}, 0.45f, 12, primaryColor);
    DrawRectangleRounded({812, rightPaddleY, 18, 120}, 0.45f, 12, primaryColor);

    DrawCircle((int)ballX, (int)ballY, 22, warningColor);
    DrawCircle((int)ballX - 6, (int)ballY - 6, 7, Fade(WHITE, 0.35f));

    DrawText("PING PONG STARTING", 315, 610, 34, textColor);
}

void GameHub::DrawWordSearchTransition() {
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(WHITE, 0.80f));

    for (int i = 0; i < (int)fallingLetters.size(); i++) {
        char str[2];
        str[0] = fallingLetters[i].letter;
        str[1] = '\0';

        Color c = i % 3 == 0 ? primaryColor : (i % 3 == 1 ? secondaryColor : successColor);

        DrawTextPro(
            GetFontDefault(),
            str,
            fallingLetters[i].position,
            {12, 12},
            fallingLetters[i].rotation,
            30,
            2,
            Fade(c, 0.88f)
        );
    }

    DrawText("ALPHABETS FALLING", 325, 80, 34, textColor);
}

void GameHub::DrawPuzzleTransition() {
    if (!impactDone) {
        DrawRectangleRounded({250, 170, 500, 370}, 0.08f, 16, primaryColor);

        for (int x = 0; x < 5; x++) {
            DrawLine(250 + x * 100, 170, 250 + x * 100, 540, WHITE);
        }

        for (int y = 0; y < 4; y++) {
            DrawLine(250, 170 + y * 92, 750, 170 + y * 92, WHITE);
        }

        DrawText("MENU CUTTING INTO PUZZLE", 285, 585, 34, textColor);
    }
    else {
        for (int i = 0; i < (int)puzzlePieces.size(); i++) {
            PuzzlePiece& p = puzzlePieces[i];

            Rectangle dest = {
                p.position.x,
                p.position.y,
                p.rect.width,
                p.rect.height
            };

            DrawRectanglePro(
                dest,
                {p.rect.width / 2.0f, p.rect.height / 2.0f},
                p.rotation,
                Fade(primaryColor, 0.75f)
            );

            DrawRectangleLinesEx(dest, 2, WHITE);
        }

        DrawText("PUZZLE BROKEN", 365, 585, 34, dangerColor);
    }
}

void GameHub::DrawMemoryTransition() {
    for (int i = 0; i < 8; i++) {
        float x = 160.0f + i * 90.0f;
        float y = 320.0f + sinf(animationTimer * 4.0f + i) * 35.0f;
        float w = 58.0f;
        float h = 78.0f;

        float flip = fabsf(sinf(animationTimer * 4.0f + i));
        float drawW = w * (0.25f + flip * 0.75f);

        DrawRectangleRounded({x + (w - drawW) / 2, y, drawW, h}, 0.18f, 10, primaryColor);
        DrawRectangleRoundedLinesEx({x + (w - drawW) / 2, y, drawW, h}, 0.18f, 10, 2, WHITE);
        DrawText("?", (int)x + 20, (int)y + 20, 34, WHITE);
    }

    DrawText("CARDS FLIPPING", 365, 530, 34, textColor);
}

void GameHub::DrawSudokuTransition() {
    Rectangle grid = {350, 175, 300, 300};

    DrawRectangleRounded(grid, 0.04f, 10, Fade(WHITE, 0.92f));
    DrawRectangleRoundedLinesEx(grid, 0.04f, 10, 4, primaryColor);

    for (int i = 0; i <= 9; i++) {
        int thick = i % 3 == 0 ? 4 : 1;

        DrawRectangle(
            (int)(grid.x + i * grid.width / 9.0f),
            (int)grid.y,
            thick,
            (int)grid.height,
            i % 3 == 0 ? textColor : Fade(primaryColor, 0.38f)
        );

        DrawRectangle(
            (int)grid.x,
            (int)(grid.y + i * grid.height / 9.0f),
            (int)grid.width,
            thick,
            i % 3 == 0 ? textColor : Fade(primaryColor, 0.38f)
        );
    }

    for (int i = 0; i < 18; i++) {
        int n = (i % 9) + 1;
        int col = (i * 2 + (int)(transitionTimer * 5)) % 9;
        int row = (i * 3 + (int)(transitionTimer * 4)) % 9;

        DrawText(
            TextFormat("%d", n),
            (int)(grid.x + col * grid.width / 9.0f + 11),
            (int)(grid.y + row * grid.height / 9.0f + 5),
            24,
            Fade(primaryColor, 0.85f)
        );
    }

    DrawText("SUDOKU GRID LOADING", 310, 535, 34, textColor);
}

void GameHub::DrawMinesweeperTransition() {
    Rectangle area = {270, 170, 460, 340};

    DrawRectangleRounded(area, 0.08f, 12, Fade(WHITE, 0.90f));
    DrawRectangleRoundedLinesEx(area, 0.08f, 12, 4, warningColor);

    for (int r = 0; r < 5; r++) {
        for (int c = 0; c < 7; c++) {
            Rectangle cell = {
                area.x + 30 + c * 58.0f,
                area.y + 30 + r * 54.0f,
                48,
                44
            };

            bool mine = ((r + c) % 5 == 0);
            bool reveal = transitionTimer > 0.45f + (r + c) * 0.05f;

            Color fill = reveal ? Fade(WHITE, 0.95f) : primaryColor;

            if (reveal && mine) {
                fill = dangerColor;
            }

            DrawRectangleRounded(cell, 0.16f, 8, fill);
            DrawRectangleRoundedLinesEx(cell, 0.16f, 8, 2, Fade(textColor, 0.30f));

            if (reveal && mine) {
                DrawText("*", (int)cell.x + 16, (int)cell.y + 8, 30, WHITE);
            }
            else if (reveal) {
                DrawText(TextFormat("%d", ((r + c) % 3) + 1), (int)cell.x + 17, (int)cell.y + 9, 24, primaryColor);
            }
        }
    }

    DrawText("MINES REVEALING", 350, 555, 34, textColor);
}

void GameHub::DrawDefaultTransition() {
    Color c = GetTransitionColor(selectedGame);

    DrawCircleGradient(500, 430, 260, Fade(c, 0.18f), Fade(c, 0.0f));
    DrawCircle(500, (int)dropY, 70, c);
    DrawText(GetTransitionTitle(selectedGame), 360, 520, 34, textColor);
}

const char* GameHub::GetTransitionTitle(GameId id) const {
    if (id == GAME_CHESS) return "OPENING CHESS";
    if (id == GAME_MEMORY) return "OPENING MEMORY";
    if (id == GAME_PINGPONG) return "OPENING PING PONG";
    if (id == GAME_SLIDE) return "OPENING SLIDE PUZZLE";
    if (id == GAME_SNAKE) return "OPENING SNAKE";
    if (id == GAME_TICTACTOE) return "OPENING TIC TAC TOE";
    if (id == GAME_WORDSEARCH) return "OPENING WORD SEARCH";
    if (id == GAME_SUDOKU) return "OPENING SUDOKU";
    if (id == GAME_MINESWEEPER) return "OPENING MINESWEEPER";
    return "OPENING GAME";
}

Color GameHub::GetTransitionColor(GameId id) const {
    for (int i = 0; i < (int)cards.size(); i++) {
        if (cards[i].id == id) {
            return cards[i].mainColor;
        }
    }

    return primaryColor;
}

bool GameHub::WantsToExit() const {
    return wantsExit;
}