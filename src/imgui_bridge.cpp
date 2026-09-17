#include "imgui_bridge.h"
#include "imgui.h"
#include "backends/imgui_impl_sdl3.h"
#include "backends/imgui_impl_sdlrenderer3.h"

#include <SDL3/SDL.h>

/* The renderer the backend draws into, stashed at init so the C side does not
   have to pass it back on every call. */
static SDL_Renderer* g_renderer = nullptr;

extern "C" void imgui_init(void* window, void* renderer) {
    g_renderer = (SDL_Renderer*)renderer;

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();

    ImGui_ImplSDL3_InitForSDLRenderer((SDL_Window*)window, g_renderer);
    ImGui_ImplSDLRenderer3_Init(g_renderer);
}

extern "C" void imgui_process_event(const void* event) {
    ImGui_ImplSDL3_ProcessEvent((const SDL_Event*)event);
}

extern "C" void imgui_new_frame(void) {
    ImGui_ImplSDLRenderer3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
}

extern "C" void imgui_render(void) {
    ImGui::Render();
    ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), g_renderer);
}

extern "C" void imgui_shutdown(void) {
    ImGui_ImplSDLRenderer3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    g_renderer = nullptr;
}

/* --- Stats window --- */

extern "C" void imgui_stats_begin(const char* title) {
    ImGui::Begin(title);
}

extern "C" void imgui_stats_begin_at(const char* title, const float x, const float y) {
    ImGui::SetNextWindowPos(ImVec2(x, y), ImGuiCond_FirstUseEver);
    ImGui::Begin(title);
}

extern "C" void imgui_stats_end(void) {
    ImGui::End();
}

extern "C" void imgui_stats_fps(double avg_fps) {
    ImGui::Text("FPS: %.1f", avg_fps);
}

extern "C" void imgui_stats_frametime(double avg_ft_ms) {
    ImGui::Text("frame: %.2fms", avg_ft_ms);
}

extern "C" void imgui_stats_p95(double p95_ms) {
    ImGui::Text("p95: %.2fms", p95_ms);
}

extern "C" void imgui_stats_p99(double p99_ms) {
    ImGui::Text("p99: %.2fms", p99_ms);
}

extern "C" void imgui_stats_tris_per_sec(double avg_tps) {
    ImGui::Text("tri/s: %.2f", avg_tps);
}

extern "C" void imgui_stats_all(double avg_fps, double avg_ft_ms, double p95_ms, double p99_ms, double avg_tps) {
    imgui_stats_fps(avg_fps);
    imgui_stats_frametime(avg_ft_ms);
    imgui_stats_p95(p95_ms);
    imgui_stats_p99(p99_ms);
    imgui_stats_tris_per_sec(avg_tps);
}

extern "C" void imgui_stats_current(double current_fps, double current_ft, double current_tps) {
    imgui_stats_fps(current_fps);
    imgui_stats_frametime(current_ft);
    imgui_stats_tris_per_sec(current_tps);
}
