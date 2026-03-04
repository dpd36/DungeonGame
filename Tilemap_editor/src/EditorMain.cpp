#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#include <iostream>

#include "imgui.h"
#include "backends/imgui_impl_sdl2.h"
#include "backends/imgui_impl_opengl3.h"

#include "TileRegistry.h"

/*
    EditorMain.cpp
    --------------
    This is the minimal functional entry point for the Tilemap Editor.

    SCRUM‑92 Requirements:
      - Initialize SDL + OpenGL context.
      - Initialize ImGui with SDL2 + OpenGL3 backends.
      - Display a simple ImGui window showing TileRegistry contents.
      - Prove that tile metadata flows correctly into the editor UI.

    This file intentionally avoids any higher‑level editor architecture
    (EditorApp, TilePalette, TilemapViewport). Those will be introduced
    in later stories.
*/

int main(int argc, char** argv)
{
    std::cout << "Tilemap Editor starting...\n";

    // ---------------------------------------------------------------------
    // SDL Initialization
    // ---------------------------------------------------------------------
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::cerr << "SDL_Init Error: " << SDL_GetError() << "\n";
        return 1;
    }

    // Create an OpenGL-enabled window
    SDL_Window* window = SDL_CreateWindow(
        "Tilemap Editor",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        1280, 720,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE
    );

    if (!window) {
        std::cerr << "SDL_CreateWindow Error: " << SDL_GetError() << "\n";
        SDL_Quit();
        return 1;
    }

    // Create OpenGL context
    SDL_GLContext gl_context = SDL_GL_CreateContext(window);
    SDL_GL_MakeCurrent(window, gl_context);
    SDL_GL_SetSwapInterval(1); // Enable vsync

    // ---------------------------------------------------------------------
    // ImGui Initialization
    // ---------------------------------------------------------------------
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();

    // Initialize ImGui backends
    ImGui_ImplSDL2_InitForOpenGL(window, gl_context);
    ImGui_ImplOpenGL3_Init("#version 150");

    // ---------------------------------------------------------------------
    // Main Loop
    // ---------------------------------------------------------------------
    bool running = true;
    SDL_Event event;

    while (running) {
        // Poll SDL events
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL2_ProcessEvent(&event);

            if (event.type == SDL_QUIT) {
                running = false;
            }
        }

        // Start new ImGui frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();

        // -----------------------------------------------------------------
        // SCRUM‑92: Minimal TileRegistry viewer
        // -----------------------------------------------------------------
        ImGui::Begin("Tile Registry");

        for (const auto& t : TileRegistry::all()) {
            ImGui::Text("ID %d | %s | sprite=%d | collision=%d | animated=%s",
                t.id,
                t.name.c_str(),
                t.spriteIndex,
                static_cast<int>(t.collision),
                t.isAnimated ? "true" : "false"
            );
        }

        ImGui::End();

        // -----------------------------------------------------------------
        // Rendering
        // -----------------------------------------------------------------
        ImGui::Render();
        glViewport(0, 0, (int)io.DisplaySize.x, (int)io.DisplaySize.y);
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        SDL_GL_SwapWindow(window);
    }

    // ---------------------------------------------------------------------
    // Shutdown
    // ---------------------------------------------------------------------
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();

    SDL_GL_DeleteContext(gl_context);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}