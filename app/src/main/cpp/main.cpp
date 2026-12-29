#include <android_native_app_glue.h>
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <cmath>
#include "imgui.h"
#include "imgui_impl_android.h"
#include "imgui_impl_opengl3.h"

struct Engine {
    EGLDisplay display = EGL_NO_DISPLAY;
    EGLSurface surface = EGL_NO_SURFACE;
    EGLContext context = EGL_NO_CONTEXT;
    bool active = false;
    float time = 0.0f;

    // MIRAJ 511 Client Modules
    bool show_gui = true;
    bool show_fps = true;
    bool show_keystrokes = true;
    bool toggle_sprint = true;
    bool freelook = false;
    bool zoom_mod = false;
    bool dynamic_bg = true;
    float fov = 90.0f;
};

static void apply_miraj_theme() {
    ImGui::StyleColorsDark();
    ImGuiStyle& s = ImGui::GetStyle();
    s.WindowRounding = 12.0f;
    s.FrameRounding = 8.0f;
    s.GrabRounding = 8.0f;
    s.WindowBorderSize = 1.5f;
    s.Colors[ImGuiCol_WindowBg] = ImVec4(0.06f, 0.07f, 0.11f, 0.90f);
    s.Colors[ImGuiCol_TitleBg] = ImVec4(0.05f, 0.12f, 0.20f, 1.00f);
    s.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.00f, 0.55f, 0.72f, 1.00f);
    s.Colors[ImGuiCol_Border] = ImVec4(0.00f, 0.80f, 0.95f, 0.65f);
    s.Colors[ImGuiCol_CheckMark] = ImVec4(0.00f, 0.95f, 1.00f, 1.00f);
    s.Colors[ImGuiCol_SliderGrab] = ImVec4(0.00f, 0.80f, 0.95f, 1.00f);
    s.Colors[ImGuiCol_Button] = ImVec4(0.00f, 0.45f, 0.62f, 0.85f);
    s.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.00f, 0.65f, 0.85f, 1.00f);
    s.Colors[ImGuiCol_ButtonActive] = ImVec4(0.00f, 0.80f, 1.00f, 1.00f);
    s.ScaleAllSizes(2.5f);
}

static void init_display(Engine* e, ANativeWindow* window) {
    if (e->active) return;
    const EGLint attribs[] = {
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
        EGL_BLUE_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_RED_SIZE, 8,
        EGL_NONE
    };
    const EGLint ctx_attribs[] = { EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE };
    e->display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    eglInitialize(e->display, nullptr, nullptr);
    EGLConfig config;
    EGLint numConfigs;
    eglChooseConfig(e->display, attribs, &config, 1, &numConfigs);
    e->surface = eglCreateWindowSurface(e->display, config, window, nullptr);
    e->context = eglCreateContext(e->display, config, EGL_NO_CONTEXT, ctx_attribs);

    if (eglMakeCurrent(e->display, e->surface, e->surface, e->context) == EGL_TRUE) {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.IniFilename = nullptr;

        ImFontConfig font_cfg;
        font_cfg.SizePixels = 26.0f;
        io.Fonts->AddFontDefault(&font_cfg);

        apply_miraj_theme();
        ImGui_ImplAndroid_Init(window);
        ImGui_ImplOpenGL3_Init("#version 300 es");
        e->active = true;
    }
}

static void term_display(Engine* e) {
    if (e->active) {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplAndroid_Shutdown();
        ImGui::DestroyContext();
        e->active = false;
    }
    if (e->display != EGL_NO_DISPLAY) {
        eglMakeCurrent(e->display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        if (e->context != EGL_NO_CONTEXT) eglDestroyContext(e->display, e->context);
        if (e->surface != EGL_NO_SURFACE) eglDestroySurface(e->display, e->surface);
        eglTerminate(e->display);
    }
    e->display = EGL_NO_DISPLAY;
    e->context = EGL_NO_CONTEXT;
    e->surface = EGL_NO_SURFACE;
}

static void handle_cmd(android_app* app, int32_t cmd) {
    auto* e = (Engine*)app->userData;
    if (cmd == APP_CMD_INIT_WINDOW && app->window != nullptr) init_display(e, app->window);
    else if (cmd == APP_CMD_TERM_WINDOW) term_display(e);
}

static int32_t handle_input(android_app* app, AInputEvent* event) {
    auto* e = (Engine*)app->userData;
    if (!e->active) return 0;
    return ImGui_ImplAndroid_HandleInputEvent(event);
}

static void render_ui(Engine* e) {
    ImGuiIO& io = ImGui::GetIO();

    // Top-Left HUD & ClickGUI Toggle Button
    ImGui::SetNextWindowPos(ImVec2(24, 24), ImGuiCond_FirstUseEver);
    ImGui::Begin("##HUD", nullptr,
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse);
    ImGui::TextColored(ImVec4(0.0f, 0.95f, 1.0f, 1.0f), "MIRAJ 511");
    if (e->show_fps) {
        ImGui::SameLine();
        ImGui::Text("| %.0f FPS", io.Framerate);
    }
    ImGui::SameLine();
    if (ImGui::Button(e->show_gui ? "Hide Menu" : "ClickGUI")) {
        e->show_gui = !e->show_gui;
    }
    ImGui::End();

    // Main Draggable ClickGUI
    if (e->show_gui) {
        ImGui::SetNextWindowPos(ImVec2(24, 130), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(540, 0), ImGuiCond_FirstUseEver);
        ImGui::Begin("MIRAJ 511 CLIENT v0.2", &e->show_gui, ImGuiWindowFlags_NoCollapse);
        ImGui::TextDisabled("Native C++ | OpenGL ES 3.0 | ARM64-v8a");
        ImGui::Separator();
        ImGui::Checkbox("FPS Counter HUD", &e->show_fps);
        ImGui::Checkbox("Keystrokes HUD", &e->show_keystrokes);
        ImGui::Checkbox("Toggle Sprint", &e->toggle_sprint);
        ImGui::Checkbox("Freelook", &e->freelook);
        ImGui::Checkbox("Zoom Module", &e->zoom_mod);
        ImGui::Checkbox("Animated Background", &e->dynamic_bg);
        ImGui::Spacing();
        ImGui::SliderFloat("FOV", &e->fov, 60.0f, 110.0f, "%.0f");
        ImGui::End();
    }

    // Draggable Keystrokes HUD
    if (e->show_keystrokes) {
        ImGui::SetNextWindowPos(ImVec2(620, 130), ImGuiCond_FirstUseEver);
        ImGui::Begin("##Keys", nullptr,
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse);
        ImGui::Text("      [ W ]      ");
        ImGui::Text("[ A ] [ S ] [ D ]");
        ImGui::Separator();
        ImGui::TextColored(
            e->toggle_sprint ? ImVec4(0.2f, 1.0f, 0.4f, 1.0f) : ImVec4(1.0f, 0.4f, 0.4f, 1.0f),
            "Sprint: %s", e->toggle_sprint ? "ON" : "OFF");
        ImGui::End();
    }
}

void android_main(android_app* app) {
    Engine engine{};
    app->userData = &engine;
    app->onAppCmd = handle_cmd;
    app->onInputEvent = handle_input;

    while (true) {
        int events;
        android_poll_source* source;
        while (ALooper_pollOnce(engine.active ? 0 : -1, nullptr, &events, (void**)&source) >= 0) {
            if (source != nullptr) source->process(app, source);
            if (app->destroyRequested) { term_display(&engine); return; }
        }
        if (engine.active) {
            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplAndroid_NewFrame();
            ImGui::NewFrame();

            render_ui(&engine);
            ImGui::Render();

            EGLint w = 0, h = 0;
            eglQuerySurface(engine.display, engine.surface, EGL_WIDTH, &w);
            eglQuerySurface(engine.display, engine.surface, EGL_HEIGHT, &h);
            glViewport(0, 0, w, h);

            if (engine.dynamic_bg) {
                engine.time += 0.02f;
                float p = (std::sin(engine.time) + 1.0f) * 0.5f;
                glClearColor(0.04f + p * 0.06f, 0.05f + p * 0.05f, 0.12f + p * 0.10f, 1.0f);
            } else {
                glClearColor(0.05f, 0.06f, 0.09f, 1.0f);
            }
            glClear(GL_COLOR_BUFFER_BIT);
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
            eglSwapBuffers(engine.display, engine.surface);
        }
    }
}
