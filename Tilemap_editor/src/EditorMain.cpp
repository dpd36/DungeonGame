#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#include <iostream>

#include "imgui.h"
#include "backends/imgui_impl_sdl2.h"
#include "backends/imgui_impl_opengl3.h"

#include "EditorApp.h"

/*
    EditorMain.cpp
    --------------
    This file is responsible for:
      - Initializing SDL and creating the OpenGL window.
      - Creating and managing the OpenGL context.
      - Initializing ImGui and its SDL/OpenGL backends.
      - Running the main event + render loop.
      - Shutting everything down cleanly.

    All editor logic (panels, tools, shared state) lives in EditorApp.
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

    SDL_GLContext gl_context = SDL_GL_CreateContext(window);
    SDL_GL_MakeCurrent(window, gl_context);
    SDL_GL_SetSwapInterval(1); // vsync

    // ---------------------------------------------------------------------
    // ImGui Initialization
    // ---------------------------------------------------------------------
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();

    ImGui_ImplSDL2_InitForOpenGL(window, gl_context);
    ImGui_ImplOpenGL3_Init("#version 150");

    // ---------------------------------------------------------------------
    // Create the Editor Application
    // ---------------------------------------------------------------------
    EditorApp app;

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

        // Begin ImGui frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();

        // -----------------------------------------------------------------
        // EditorApp: draw all panels
        // -----------------------------------------------------------------
        app.update();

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
