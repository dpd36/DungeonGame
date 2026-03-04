/*
    EditorMain.cpp
    --------------
    Entry point for the Tilemap Editor application.

    Responsibilities:
      - Initialize SDL2 (windowing, input, OpenGL context)
      - Initialize OpenGL
      - Initialize Dear ImGui + SDL/OpenGL backends
      - Create and run the EditorApp (core editor logic)
      - Drive the main event/render loop
      - Cleanly shut down all subsystems

    Notes:
      - All editor logic (panels, tools, grid rendering, settings, etc.)
        lives inside EditorApp.
      - Layout persistence is now handled entirely by LayoutManager.
*/

#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#include <iostream>
#include "TileRegistry.h"
#include <filesystem>

#include "imgui.h"
#include "imgui_internal.h"
#include "backends/imgui_impl_sdl2.h"
#include "backends/imgui_impl_opengl3.h"

#include "Editor/EditorApp.h"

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

    const Uint32 windowFlags =
        SDL_WINDOW_OPENGL |
        SDL_WINDOW_RESIZABLE |
        SDL_WINDOW_ALLOW_HIGHDPI;

    SDL_Window* window = SDL_CreateWindow(
        "Tilemap Editor",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        1600, 900,
        windowFlags
    );

    if (!window) {
        std::cerr << "SDL_CreateWindow Error: " << SDL_GetError() << "\n";
        SDL_Quit();
        return 1;
    }

    // ---------------------------------------------------------------------
    // OpenGL Context Setup
    // ---------------------------------------------------------------------
    SDL_GLContext gl_context = SDL_GL_CreateContext(window);
    SDL_GL_MakeCurrent(window, gl_context);
    SDL_GL_SetSwapInterval(1); // vsync

    // ---------------------------------------------------------------------
    // ImGui Initialization
    // ---------------------------------------------------------------------
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();

    // Docking always enabled (layout editing is handled by LayoutManagerPanel)
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

    // Multi-viewport disabled for now
    io.ConfigViewportsNoAutoMerge = false;
    io.ConfigViewportsNoTaskBarIcon = false;

    ImGui_ImplSDL2_InitForOpenGL(window, gl_context);
    ImGui_ImplOpenGL3_Init("#version 120");

    // ---------------------------------------------------------------------
    // Create and initialize the Editor Application
    // ---------------------------------------------------------------------
    EditorApp app;
    app.initialize();

    // ---------------------------------------------------------------------
    // Main Loop
    // ---------------------------------------------------------------------
    bool running = true;
    SDL_Event event;

    while (running) {

        // -------------------------------------------------------------
        // SDL Event Pump
        // -------------------------------------------------------------
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL2_ProcessEvent(&event);

            if (event.type == SDL_QUIT)
                running = false;
        }

        // -------------------------------------------------------------
        // Begin ImGui Frame
        // -------------------------------------------------------------
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();

        // -------------------------------------------------------------
        // Dockspace (full-window docking root)
        // -------------------------------------------------------------
        ImGuiID dockspaceID = 0;
        {
            ImGuiViewport* viewport = ImGui::GetMainViewport();
            ImGui::SetNextWindowPos(viewport->Pos);
            ImGui::SetNextWindowSize(viewport->Size);
            ImGui::SetNextWindowViewport(viewport->ID);

            ImGuiWindowFlags dockspaceFlags =
                ImGuiWindowFlags_NoDocking |
                ImGuiWindowFlags_NoTitleBar |
                ImGuiWindowFlags_NoCollapse |
                ImGuiWindowFlags_NoResize |
                ImGuiWindowFlags_NoMove |
                ImGuiWindowFlags_NoBringToFrontOnFocus |
                ImGuiWindowFlags_NoNavFocus |
                ImGuiWindowFlags_NoBackground;

            ImGui::Begin("MainDockspaceWindow", nullptr, dockspaceFlags);

            dockspaceID = ImGui::GetID("MainDockSpace");
            ImGui::DockSpace(dockspaceID, ImVec2(0, 0));

            ImGui::End();
        }

        // -------------------------------------------------------------
        // EditorApp: draw all panels
        // -------------------------------------------------------------
        app.update();

        // -------------------------------------------------------------
        // Rendering
        // -------------------------------------------------------------
        ImGui::Render();
        glViewport(0, 0, (int)io.DisplaySize.x, (int)io.DisplaySize.y);
        glClearColor(0.10f, 0.10f, 0.10f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
            SDL_Window* backupWindow = SDL_GL_GetCurrentWindow();
            SDL_GLContext backupContext = SDL_GL_GetCurrentContext();
            ImGui::UpdatePlatformWindows();
            ImGui::RenderPlatformWindowsDefault();
            SDL_GL_MakeCurrent(backupWindow, backupContext);
        }

        SDL_GL_SwapWindow(window);
    }

    // ---------------------------------------------------------------------
    // Shutdown
    // ---------------------------------------------------------------------
    app.shutdown();

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();

    SDL_GL_DeleteContext(gl_context);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}




