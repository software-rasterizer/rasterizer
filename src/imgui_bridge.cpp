#include "imgui_bridge.h"
#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"

extern "C" void imgui_init(void* window) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui_ImplGlfw_InitForOpenGL((GLFWwindow*)window, true);
    ImGui_ImplOpenGL3_Init("#version 130");
}

extern "C" void imgui_new_frame(void) {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

extern "C" void imgui_render(void) {
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

extern "C" void imgui_shutdown(void) {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}

/* --- Stats window --- */

extern "C" void imgui_stats_begin(const char* title) {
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
