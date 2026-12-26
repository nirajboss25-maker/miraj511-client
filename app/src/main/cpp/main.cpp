#include <android_native_app_glue.h>
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <cmath>

struct Engine {
    EGLDisplay display = EGL_NO_DISPLAY;
    EGLSurface surface = EGL_NO_SURFACE;
    EGLContext context = EGL_NO_CONTEXT;
    bool active = false;
    float time = 0.0f;
    bool touching = false;
};

static void init_display(Engine* e, ANativeWindow* window) {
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
        e->active = true;
    }
}

static void term_display(Engine* e) {
    if (e->display != EGL_NO_DISPLAY) {
        eglMakeCurrent(e->display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        if (e->context != EGL_NO_CONTEXT) eglDestroyContext(e->display, e->context);
        if (e->surface != EGL_NO_SURFACE) eglDestroySurface(e->display, e->surface);
        eglTerminate(e->display);
    }
    e->display = EGL_NO_DISPLAY;
    e->context = EGL_NO_CONTEXT;
    e->surface = EGL_NO_SURFACE;
    e->active = false;
}

static void handle_cmd(android_app* app, int32_t cmd) {
    auto* e = (Engine*)app->userData;
    if (cmd == APP_CMD_INIT_WINDOW && app->window != nullptr) init_display(e, app->window);
    else if (cmd == APP_CMD_TERM_WINDOW) term_display(e);
}

static int32_t handle_input(android_app* app, AInputEvent* event) {
    auto* e = (Engine*)app->userData;
    if (AInputEvent_getType(event) == AINPUT_EVENT_TYPE_MOTION) {
        int32_t action = AMotionEvent_getAction(event) & AMOTION_EVENT_ACTION_MASK;
        if (action == AMOTION_EVENT_ACTION_DOWN || action == AMOTION_EVENT_ACTION_MOVE) e->touching = true;
        else if (action == AMOTION_EVENT_ACTION_UP || action == AMOTION_EVENT_ACTION_CANCEL) e->touching = false;
        return 1;
    }
    return 0;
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
            engine.time += 0.03f;
            float p = (std::sin(engine.time) + 1.0f) * 0.5f;
            if (engine.touching) glClearColor(0.0f, 0.75f, 0.9f, 1.0f);
            else glClearColor(0.08f + p * 0.25f, 0.04f, 0.22f + p * 0.35f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
            eglSwapBuffers(engine.display, engine.surface);
        }
    }
}
