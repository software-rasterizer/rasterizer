#include <unistd.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <SDL3/SDL.h>

#include "benchmark.h"
#include "display.h"
#include "line.h"
#include "logging.h"
#include "imgui_bridge.h"
#include "objloader.h"
#include "rasterizer.h"
#include "types.h"


volatile sig_atomic_t shutdown_requested = 0;
bool benchmarking = false;


// helper func
void show_commands() {
    printf("Available modes:\n\n");
    printf("line - Render a line\n");
    printf("Usage: rasterizer line x1 y1 x2 y2\n");
    printf("Example: rasterizer line 0 0 100 100\n\n");
    printf("triangle - Render a triangle\n");
    printf("Usage: rasterizer triangle x1 y1 x2 y2 x3 y3\n");
    printf("Example: rasterizer triangle 0 0 200 300 100 200\n\n");
    printf("model - Render a .obj model\n");
    printf("Usage: rasterizer model <path_to_model>\n");
    printf("Example: rasterizer model model.obj\n\n");
    printf("-j <threads> - Number of threads (default: 1 per core). must come before -m\n");
    printf("Example: rasterizer -j 4 -m model.obj\n\n");
    printf("help - Display this output.\n");
}

void handle_movement(const bool* keystate, Transform* transform) {
    // movement
    if (keystate[SDL_SCANCODE_W]) transform->pos.z += .03f;
    if (keystate[SDL_SCANCODE_S]) transform->pos.z -= .03f;
    if (keystate[SDL_SCANCODE_A]) transform->pos.x += .03f;
    if (keystate[SDL_SCANCODE_D]) transform->pos.x -= .03f;
    if (keystate[SDL_SCANCODE_E]) transform->pos.y += .03f;
    if (keystate[SDL_SCANCODE_Q]) transform->pos.y -= .03f;

    // rotation
    if (keystate[SDL_SCANCODE_UP]) transform->rot.x -= .03f;
    if (keystate[SDL_SCANCODE_DOWN]) transform->rot.x += .03f;
    if (keystate[SDL_SCANCODE_RIGHT]) transform->rot.y -= .03f;
    if (keystate[SDL_SCANCODE_LEFT]) transform->rot.y += .03f;
}

void print_if_not_benchmarking(const char* content, ...) {
    if (!benchmarking) {
        va_list args;
        va_start(args, content);
        vprintf(content, args);
        va_end(args);
    }
}

void handle_sigint(int sig) {
    shutdown_requested = 1;
}

int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0); // do not buffer stdout
    if (argc < 2) {
        fprintf(stderr, "Not enough arguments specified.");
        return 1;
    }

    // handle termination for clean up
    (void) signal(SIGTERM, handle_sigint);
    (void) signal(SIGINT, handle_sigint);
    (void) signal(SIGBREAK, handle_sigint); // used by py

    // initialize SDL
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "Error initializing SDL %s", SDL_GetError());
        return 1;
    };

    // create window to render to
    SDL_Window* win = SDL_CreateWindow("Rasterizer", RASTERIZER_WIDTH, RASTERIZER_HEIGHT, SDL_WINDOW_RESIZABLE);
    if (win == nullptr) {
        fprintf(stderr, "Error initializing window %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(win, nullptr); // create renderer for new window
    if (renderer == nullptr) {
        fprintf(stderr, "Error initializing renderer %s", SDL_GetError());
        SDL_DestroyWindow(win); // destroy window
        SDL_Quit();
        return 1;
    }

    SDL_GL_SetSwapInterval(0); // disable vsync, refresh rate should not be a limit
    if (!benchmarking) {
        imgui_init(win, renderer);
    }

    // screen & zbuffer
    SDL_Texture* screenTexture = SDL_CreateTexture(
        renderer,
        SDL_PIXELFORMAT_RGBA8888,
        SDL_TEXTUREACCESS_STREAMING,
        RASTERIZER_WIDTH,
        RASTERIZER_HEIGHT
    );
    Display* display = getDisplay();
    ZBuffer* zbuffer = getZBuffer();
    init_zbuffer(zbuffer);

    // model variables & identity transform
    Model models[argc - 2];
    int model_count = 0;
    BoundingBox max_bbox = { 0 };
    Transform transform = {
        { 0.0f, 0.0f, ADDITIONAL_Z },
        { 0.0f, 0.0f, 0.0f },
        { 1.0f, 1.0f, 1.0f }
    };

    int opt;
    char mode;

    while ((opt = getopt(argc, argv, "bj:l:t:mh:")) != -1) {
        int arg_count = argc-optind;
        switch (opt) {
            case 'l': {
                if (arg_count < 4) {
                    fprintf(stderr, "Not enough arguments specified for line. Check help for usage\n");
                    return 1;
                }

                mode = 'l';
                uint16_t line_coords[4];

                for (int i = 0; i < arg_count; i++) {
                    line_coords[i] =  strtol(argv[optind + i], nullptr, 10);
                }

                draw_line((Point2D){ line_coords[0], line_coords[1] }, (Point2D){ line_coords[2], line_coords[3] }, display, zbuffer);
            }
                break;
            case 't': {
                if (arg_count < 6) {
                    fprintf(stderr, "Not enough arguments specified for triangle. Check help for usage.\n");
                    return 1;
                }

                mode = 't';
                uint16_t triangle_coords[6];
                for (int i = 0; i < arg_count; i++) {
                    triangle_coords[optind + i] =  strtol(argv[optind], nullptr, 10);
                }

                optind += arg_count;

                render_triangle(
                    (RasterizerVertex){ triangle_coords[0], triangle_coords[1], 1 },
                    (RasterizerVertex){ triangle_coords[2], triangle_coords[3], 1 },
                    (RasterizerVertex){ triangle_coords[4], triangle_coords[5], 1 },
                    &(Texture){ 0 },
                    display,
                    zbuffer
                );
            }
                break;
            case 'm': {
                if (arg_count < 1) {
                    fprintf(stderr, "File name must be specified.\n");
                    return 1;
                }

                mode = 'm';
                print_if_not_benchmarking("Loading meshes...\n");

                for (int i = 0; i < arg_count; i++) {
                    models[model_count++] = parse_obj_file(argv[optind + i]);

                    print_if_not_benchmarking(
                        "Loaded model #%d\n%zu vertices %zu texture points %zu normals %zu faces\n",
                         i,
                         models[i].mesh.pos_count,
                         models[i].mesh.tex_count,
                         models[i].mesh.norm_count,
                         models[i].mesh.tri_count
                    );
                }

                optind += arg_count;

                for (int i = 0; i < model_count; i++) {
                    max_bbox = get_max_bounding_max(&models[i].mesh, max_bbox);
                }

                for (int i = 0; i < model_count; i++) {
                    render(&models[i], transform, display, zbuffer, max_bbox);
                    print_if_not_benchmarking("Rendered %d\n", i);
                }

                print_if_not_benchmarking("Mesh loaded\n");
            }
                break;
            case 'b':
                benchmarking = true;
                break;
            case 'j': {
                // must come before -m, since -m consumes every remaining argument
                const long threads = strtol(optarg, nullptr, 10);
                if (threads < 1) {
                    fprintf(stderr, "Thread count must be at least 1.\n");
                    return 1;
                }
                rasterizer_set_thread_count((int) threads);
            }
                break;
            case 'h':
                printf("Help");
                show_commands();
                return 0;
            default:
                fprintf(stderr, "Error when parsing arguments.");
                return 1;
        }
    }

    SDL_Event event;

    // counters
    const uint64_t freq = SDL_GetPerformanceFrequency();
    double total_time = 0.0;

    SampleLog log;
    if (benchmarking) {
        log_init(&log, SAMPLE_SIZE);
    }

    uint64_t hash;
    bool firstFrame = true;

    while (!shutdown_requested) {
        while (SDL_PollEvent(&event)) {
            imgui_process_event(&event);

            switch (event.type) {
                case SDL_EVENT_QUIT:
                    shutdown_requested = 1;
                    break;
                default:
                    break;
            }
        }


        // clear display
        SDL_RenderClear(renderer);
        clear_display(display);
        init_zbuffer(zbuffer);

        // only benchmark rendering part
        const uint64_t start = SDL_GetPerformanceCounter();

        // render model
        if (mode == 'm') {
            const bool* keystate = SDL_GetKeyboardState(nullptr);

            // handle movement whilst not benchmarking
            if (!benchmarking) {
                handle_movement(keystate, &transform);
            }

            for (int i = 0; i < model_count; i++) {
                render(&models[i], transform, display, zbuffer, max_bbox);
            }
        }

        const uint64_t end = SDL_GetPerformanceCounter();
        double ft = (double) (end - start) * 1000.f / freq;
        total_time += ft;

        // csv if benchmarking, otherwise UI
        if (!benchmarking) {
            record_frame_time(ft);
        } else {
            // skip first part
            if (total_time > SPINUP_TIME && !shutdown_requested) {
                log_push(&log, ft, hash);
            }
        }

        // pitch = number of bytes per row, 4 bytes per
        SDL_UpdateTexture(screenTexture, nullptr, display, RASTERIZER_WIDTH * 4);
        SDL_RenderTexture(renderer, screenTexture, nullptr, nullptr);

        // render stats on top of the framebuffer
        if (!benchmarking) {
            BenchmarkResults results = get_benchmarks();
            imgui_new_frame();

            imgui_stats_begin_at("Current (500ms)", 10, 10);
            imgui_stats_current(results.current_fps, results.current_ft, results.current_tps);
            imgui_stats_end();

            imgui_stats_begin_at("Overall Performance", 10, 130);
            imgui_stats_all(results.avg_fps, results.avg_ft, results.p95, results.p99, results.avg_tps);
            imgui_stats_end();

            imgui_render();
        }

        if (firstFrame) {
            hash = frame_hash(display->display, RASTERIZER_HEIGHT * RASTERIZER_WIDTH * sizeof(uint64_t));
            firstFrame = false;
        }

        // render current frame
        SDL_RenderPresent(renderer);
    }

    // stats
    if (!benchmarking) {
        BenchmarkResults results = get_benchmarks();
        printf("\n---- START BENCHMARKS -----\n");
        printf("Total Frames: %zu\n", results.frames);
        printf("Benchmarks based on %zu samples:\n", results.sample_count);
        printf("avg frame time (fps): %fms (%f fps)\n", results.avg_ft, results.avg_fps);
        printf("min frame time (fps): %fms (%f fps)\n", results.min_ft, results.max_fps);
        printf("max frame time (fps): %fms (%f fps)\n", results.max_ft, results.min_fps);
        printf("p95 frame time (fps): %fms (%f fps)\n", results.p95, 1000.f/results.p95);
        printf("p99 frame time (fps): %fms (%f fps)\n", results.p99, 1000.f/results.p99);
        printf("triangles (tps): %zu (%f tps)\n", results.tri_count, results.avg_tps);
        printf("---- END BENCHMARKS -----\n");
        fflush(stdout);
    } else {
        log_save(&log, "samples/frames.csv");
        free(log.ft);
        free(log.hash);
    }

    // cleanup window and renderer and quit SDL
    imgui_shutdown();
    SDL_DestroyTexture(screenTexture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(win);
    SDL_Quit();

    if (mode == 'm') {
        for (int i = 0; i < model_count; i++) {
            free_model(&models[i]);
        }
    }

    return 0;
}
