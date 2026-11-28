#include <stdio.h>
#include <stdint.h>
#include <dlfcn.h>

#include "managed-ui-219.h"

/*
 * Standard ARM32 EGL/GLES2 ABI.
 * No vendor C++ object crosses this interface.
 */
typedef void *Handle;
typedef int32_t EGLint;
typedef uint32_t EGLBoolean;

#define EGL_NONE 0x3038
#define EGL_OPENGL_ES_API 0x30a0
#define EGL_BUFFER_SIZE 0x3020
#define EGL_ALPHA_SIZE 0x3021
#define EGL_BLUE_SIZE 0x3022
#define EGL_GREEN_SIZE 0x3023
#define EGL_RED_SIZE 0x3024
#define EGL_DEPTH_SIZE 0x3025
#define EGL_STENCIL_SIZE 0x3026
#define EGL_RENDERABLE_TYPE 0x3040
#define EGL_SURFACE_TYPE 0x3033
#define EGL_CONTEXT_CLIENT_VERSION 0x3098
#define EGL_WINDOW_BIT 0x0004
#define EGL_OPENGL_ES2_BIT 0x0004
#define EGL_WIDTH 0x3057
#define EGL_HEIGHT 0x3056

#define GL_COLOR_BUFFER_BIT 0x4000
#define GL_SCISSOR_TEST 0x0c11

__attribute__((visibility("default")))
int vizio_managed_ui_run(
    const struct vizio_managed_ui_api *api
) {
    if (!api || api->version != 3 ||
        !api->native_window || !api->test_media)
        return 1;

    void *lib = dlopen(
        "libMali.so",
        RTLD_NOW | RTLD_LOCAL
    );

    if (!lib) {
        puts("FAIL: Mali library unavailable");
        return 1;
    }

#define LOAD(ret, name, args) \
    ret (*name) args = dlsym(lib, #name); \
    if (!name) { \
        puts("FAIL: Missing " #name); \
        return 1; \
    }

    LOAD(Handle, eglGetDisplay, (void *))
    LOAD(EGLBoolean, eglInitialize,
         (Handle, EGLint *, EGLint *))
    LOAD(EGLBoolean, eglBindAPI, (uint32_t))
    LOAD(EGLBoolean, eglChooseConfig,
         (Handle, const EGLint *, Handle *,
          EGLint, EGLint *))
    LOAD(EGLBoolean, eglGetConfigAttrib,
         (Handle, Handle, EGLint, EGLint *))
    LOAD(Handle, eglCreateWindowSurface,
         (Handle, Handle, void *, const EGLint *))
    LOAD(Handle, eglCreateContext,
         (Handle, Handle, Handle, const EGLint *))
    LOAD(EGLBoolean, eglQuerySurface,
         (Handle, Handle, EGLint, EGLint *))
    LOAD(EGLBoolean, eglMakeCurrent,
         (Handle, Handle, Handle, Handle))
    LOAD(EGLBoolean, eglSwapBuffers,
         (Handle, Handle))
    LOAD(EGLBoolean, eglDestroySurface,
         (Handle, Handle))
    LOAD(EGLBoolean, eglDestroyContext,
         (Handle, Handle))
    LOAD(EGLBoolean, eglTerminate, (Handle))
    LOAD(EGLBoolean, eglReleaseThread, (void))

    LOAD(void, glViewport, (int, int, int, int))
    LOAD(void, glClearColor,
         (float, float, float, float))
    LOAD(void, glClear, (uint32_t))
    LOAD(void, glEnable, (uint32_t))
    LOAD(void, glDisable, (uint32_t))
    LOAD(void, glScissor, (int, int, int, int))
    LOAD(void, glFinish, (void))
    LOAD(uint32_t, glGetError, (void))

#undef LOAD

    const EGLint attrs[] = {
        EGL_BUFFER_SIZE, 32,
        EGL_ALPHA_SIZE, 8,
        EGL_BLUE_SIZE, 8,
        EGL_GREEN_SIZE, 8,
        EGL_RED_SIZE, 8,
        EGL_DEPTH_SIZE, 16,
        EGL_STENCIL_SIZE, 0,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_NONE
    };

    const EGLint ctx_attrs[] = {
        EGL_CONTEXT_CLIENT_VERSION, 2,
        EGL_NONE
    };

    Handle display = eglGetDisplay(NULL);
    Handle config = NULL;
    Handle surface = NULL;
    Handle context = NULL;

    EGLint count = 0;
    EGLint width = 0, height = 0;
    EGLint major = 0, minor = 0;
    EGLint alpha = 0;

    int initialized = 0;
    int current = 0;
    int result = 1;

    if (!display ||
        !eglInitialize(display, &major, &minor))
        goto cleanup;

    initialized = 1;

    if (!eglBindAPI(EGL_OPENGL_ES_API) ||
        !eglChooseConfig(
            display, attrs, &config, 1, &count
        ) || count < 1)
        goto cleanup;

    if (!eglGetConfigAttrib(
            display, config, EGL_ALPHA_SIZE, &alpha
        ) || alpha < 8)
        goto cleanup;

    printf("OVERLAY_ALPHA_BITS=%d\n", alpha);

    surface = eglCreateWindowSurface(
        display, config, api->native_window, NULL
    );

    if (!surface)
        goto cleanup;

    /* Preserve the verified SDK placement order. */
    if (api->show_window())
        goto cleanup;

    if (!eglQuerySurface(
            display, surface, EGL_WIDTH, &width
        ) ||
        !eglQuerySurface(
            display, surface, EGL_HEIGHT, &height
        ))
        goto cleanup;

    printf("OVERLAY_SURFACE=%dx%d\n", width, height);

    if (width != 1920 || height != 1080)
        goto cleanup;

    context = eglCreateContext(
        display, config, NULL, ctx_attrs
    );

    if (!context ||
        !eglMakeCurrent(
            display, surface, surface, context
        ))
        goto cleanup;

    current = 1;

    glViewport(0, 0, width, height);

    /*
     * Transparent background, opaque green rectangle
     * in the upper-left corner.
     */
    glDisable(GL_SCISSOR_TEST);
    glClearColor(0, 0, 0, 0);
    glClear(GL_COLOR_BUFFER_BIT);

    glEnable(GL_SCISSOR_TEST);

    glScissor(
        40,
        height - 160,
        320,
        120
    );

    glClearColor(0, 1, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);

    glDisable(GL_SCISSOR_TEST);
    glFinish();

    if (glGetError() ||
        !eglSwapBuffers(display, surface))
        goto cleanup;

    puts("TRANSPARENT_OVERLAY_PRESENTED");

    if (api->should_stop())
        goto cleanup;

    /*
     * The proven Step 218 media test runs synchronously.
     * Leave the presented graphics buffer in place.
     */
    result = api->test_media();

    printf("OVERLAY_MEDIA_RESULT=%d\n", result);

cleanup:

    puts("=== RELEASE OVERLAY EGL RESOURCES ===");

    if (current &&
        !eglMakeCurrent(
            display, NULL, NULL, NULL
        ))
        result = 1;

    if (context &&
        !eglDestroyContext(display, context))
        result = 1;

    if (surface &&
        !eglDestroySurface(display, surface))
        result = 1;

    if (initialized && !eglTerminate(display))
        result = 1;

    if (!eglReleaseThread())
        result = 1;

    printf("OVERLAY_FINAL_RESULT=%d\n", result);

    return result;
}
