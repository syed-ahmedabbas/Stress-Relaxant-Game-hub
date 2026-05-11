#include "raylib.h"
#include "GameHub.h"

int main() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);

    InitWindow(1000, 750, "Stress Relaxant Games");
    SetTargetFPS(60);

    const int VIRTUAL_WIDTH = 1000;
    const int VIRTUAL_HEIGHT = 750;

    RenderTexture2D target = LoadRenderTexture(VIRTUAL_WIDTH, VIRTUAL_HEIGHT);

    GameHub hub;

    while (!WindowShouldClose()) {
        int screenW = GetScreenWidth();
        int screenH = GetScreenHeight();

        float scale = (float)screenW / VIRTUAL_WIDTH;

        if ((float)screenH / VIRTUAL_HEIGHT < scale) {
            scale = (float)screenH / VIRTUAL_HEIGHT;
        }

        float drawW = VIRTUAL_WIDTH * scale;
        float drawH = VIRTUAL_HEIGHT * scale;

        float offsetX = (screenW - drawW) / 2.0f;
        float offsetY = (screenH - drawH) / 2.0f;

        SetMouseOffset((int)-offsetX, (int)-offsetY);
        SetMouseScale(1.0f / scale, 1.0f / scale);

        hub.Update();

        BeginTextureMode(target);
        ClearBackground(BLACK);
        hub.Draw();
        EndTextureMode();

        BeginDrawing();
        ClearBackground(BLACK);

        DrawTexturePro(
            target.texture,
            {0, 0, (float)VIRTUAL_WIDTH, -(float)VIRTUAL_HEIGHT},
            {offsetX, offsetY, drawW, drawH},
            {0, 0},
            0.0f,
            WHITE
        );

        EndDrawing();

        if (hub.WantsToExit()) {
            break;
        }
    }

    UnloadRenderTexture(target);
    CloseWindow();

    return 0;
}