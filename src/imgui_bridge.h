#ifndef IMGUI_BRIDGE_H
#define IMGUI_BRIDGE_H

#ifdef __cplusplus
extern "C" {
#endif

void imgui_init(void* glfw_window);
void imgui_new_frame(void);
void imgui_render(void);
void imgui_shutdown(void);

/* Stats window */
void imgui_stats_begin(const char* title); /* opens a window, call before the fields below */
void imgui_stats_end(void);                /* closes the window */

void imgui_stats_fps(double avg_fps);
void imgui_stats_frametime(double avg_ft_ms);
void imgui_stats_p95(double p95_ms);
void imgui_stats_p99(double p99_ms);
void imgui_stats_tris_per_sec(double avg_tps);

/* Convenience: push all five in one call, same order as your snprintf */
void imgui_stats_all(double avg_fps, double avg_ft_ms, double p95_ms, double p99_ms, double avg_tps);

#ifdef __cplusplus
}
#endif

#endif