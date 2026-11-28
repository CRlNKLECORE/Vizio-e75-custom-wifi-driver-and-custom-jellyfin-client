#define _GNU_SOURCE

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>
#include <dlfcn.h>
#include <stdatomic.h>
#include <inttypes.h>

typedef void (*method_fn)(void *);
typedef void (*typed_method_fn)(void *, uint32_t);
typedef uint32_t (*state_fn)(void *);
typedef uint32_t (*query_fn)(void);
typedef uint32_t (*window_query_fn)(void *, uint32_t);

typedef int (*register_fn)(
    void *, void *,
    void (*)(uint32_t, uint32_t, uint32_t)
);

typedef int (*tmp_init_fn)(int, char **);
typedef int (*tmp_exit_fn)(void);
typedef int (*tmp_open_fn)(uint32_t, const char *);
typedef int (*tmp_command_fn)(uint32_t);
typedef int (*tmp_schemes_fn)(uint32_t, uint32_t *);
typedef int (*tmp_position_fn)(uint32_t, uint64_t *);

static atomic_int video_available;
static atomic_int playback_armed;
static atomic_int revoked;

static void callback(
    uint32_t event,
    uint32_t first,
    uint32_t second
) {
    printf("SDK_EVENT=%u FIRST=%u SECOND=%u\n",
           event, first, second);

    if (event == 1 && first == 1)
        atomic_store(&video_available, 1);

    if (event == 2 && first == 1)
        atomic_store(&video_available, 0);

    if (atomic_load(&playback_armed) &&
        (((event == 2 || event == 3) && first == 1) ||
         (event == 4 && first == 2 && second == 1))) {

        atomic_store(&revoked, 1);
        puts("VIDEO_RESOURCE_REVOKED");
    }
}

static void *symbol(void *lib, const char *name)
{
    void *p = dlsym(lib, name);

    if (!p) {
        fprintf(stderr, "MISSING_SYMBOL=%s\n", name);
        exit(2);
    }

    return p;
}

static void *load(const char *path, int flags)
{
    void *p = dlopen(path, flags);

    if (!p) {
        fprintf(stderr, "LOAD_FAILED=%s\n", dlerror());
        exit(2);
    }

    return p;
}

static int admitted(
    void *app,
    state_fn state,
    query_fn focus,
    query_fn resource
) {
    return state(app) == 2 &&
           focus() &&
           resource() &&
           !atomic_load(&revoked);
}

static int test_media(
    int argc, char **argv,
    void *app, void *display,
    state_fn state,
    query_fn focus,
    query_fn resource,
    window_query_fn availability
) {
    const char *uri =
        "file:///data/jf-switchfin-213/"
        "fixtures/h264-aac-1080p.mp4";

    if (access(
        "/data/jf-switchfin-213/"
        "fixtures/h264-aac-1080p.mp4", R_OK
    )) {
        puts("FAIL: Media fixture not readable");
        return 1;
    }

    if (!admitted(app, state, focus, resource))
        return 1;

    if (!atomic_load(&video_available) ||
        !availability(display, 1)) {

        puts("STOP: No confirmed SDK video resource");
        return 1;
    }

    void *lib = load(
        "/system/lib/libtplftmplayerClient.so",
        RTLD_NOW | RTLD_LOCAL
    );

    tmp_init_fn init =
        symbol(lib, "Tplf_TMP_Init");

    tmp_exit_fn deinit =
        symbol(lib, "Tplf_TMP_Exit");

    tmp_open_fn open_media =
        symbol(lib, "Tplf_TMP_Open");

    tmp_command_fn play =
        symbol(lib, "Tplf_TMP_Play");

    tmp_command_fn stop =
        symbol(lib, "Tplf_TMP_Stop");

    tmp_command_fn close_media =
        symbol(lib, "Tplf_TMP_Close");

    tmp_schemes_fn schemes =
        symbol(lib, "Tplf_TMP_GetSuppSchemes");

    tmp_position_fn position =
        symbol(lib, "Tplf_TMP_GetCurPosMS");

    uintptr_t base = (uintptr_t)init - 0x10dd0;

    if ((uintptr_t)deinit != base + 0x12880 ||
        (uintptr_t)open_media != base + 0x2d88 ||
        (uintptr_t)play != base + 0x3230 ||
        (uintptr_t)stop != base + 0x3550 ||
        (uintptr_t)close_media != base + 0x3a00 ||
        (uintptr_t)schemes != base + 0x24e4 ||
        (uintptr_t)position != base + 0x5ffc) {

        puts("STOP: Unexpected native media ABI");
        return 1;
    }

    puts("PASS: Native media ABI offsets");

    int result = 1;
    int opened = 0;
    int started = 0;

    int rc = init(argc, argv);

    printf("TMP_INIT=%d\n", rc);

    if (rc)
        return 1;

    /*
     * Context zero worked for the earlier scheme query.
     * Its suitability for playback is being tested,
     * not assumed.
     */
    const uint32_t context = 0;

    struct {
        uint32_t before;
        uint32_t value;
        uint32_t after;
    } scheme_result = {
        0x11223344, 0, 0x55667788
    };

    rc = schemes(context, &scheme_result.value);

    printf("TMP_SCHEMES_RC=%d MASK=0x%08x\n",
           rc, scheme_result.value);

    if (rc ||
        scheme_result.before != 0x11223344 ||
        scheme_result.after != 0x55667788)
        goto cleanup;

    atomic_store(&playback_armed, 1);

    if (!admitted(app, state, focus, resource) ||
        !atomic_load(&video_available))
        goto cleanup;

    puts("=== OPEN CONTROLLED MEDIA FIXTURE ===");

    rc = open_media(context, uri);

    printf("TMP_OPEN=%d\n", rc);

    if (rc)
        goto cleanup;

    opened = 1;

    if (!admitted(app, state, focus, resource))
        goto cleanup;

    puts("=== BEGIN NATIVE PLAYBACK ===");

    rc = play(context);

    printf("TMP_PLAY=%d\n", rc);

    if (rc)
        goto cleanup;

    started = 1;

    uint64_t previous = 0;
    unsigned advances = 0;

    for (unsigned i = 0; i < 20; ++i) {

        if (!admitted(app, state, focus, resource) ||
            !atomic_load(&video_available)) {

            puts("STOP: Playback admission lost");
            break;
        }

        struct {
            uint64_t before;
            uint64_t value;
            uint64_t after;
        } sample = {
            UINT64_C(0x1122334455667788),
            0,
            UINT64_C(0x8877665544332211)
        };

        rc = position(context, &sample.value);

        printf(
            "PLAYBACK_SAMPLE=%u RC=%d "
            "POSITION_MS=%" PRIu64 "\n",
            i, rc, sample.value
        );

        if (sample.before !=
                UINT64_C(0x1122334455667788) ||
            sample.after !=
                UINT64_C(0x8877665544332211)) {

            puts("FAIL: Playback position ABI guard");
            goto cleanup;
        }

        if (!rc && sample.value > previous) {
            ++advances;
            previous = sample.value;
        }

        sleep(1);
    }

    printf("POSITION_ADVANCES=%u\n", advances);

    if (advances && !atomic_load(&revoked))
        result = 0;

cleanup:

    puts("=== RELEASE MEDIA SESSION ===");

    if (started) {
        rc = stop(context);
        printf("TMP_STOP=%d\n", rc);
        if (rc)
            result = 1;
    }

    if (opened) {
        rc = close_media(context);
        printf("TMP_CLOSE=%d\n", rc);
        if (rc)
            result = 1;
    }

    rc = deinit();

    printf("TMP_EXIT=%d\n", rc);

    if (rc)
        result = 1;

    atomic_store(&playback_armed, 0);

    printf("MEDIA_RESULT=%d\n", result);

    return result;
}

int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IONBF, 0);

    alarm(90);

    puts("=== MANAGED MEDIA PROBE ===");

    void *shim = load(
        "/system/bin/viziondk/libshim_lib.so",
        RTLD_NOW | RTLD_GLOBAL
    );

    void *adapter = load(
        "/data/jf-media-215/"
        "libmanaged-sdk-callbacks-164.so",
        RTLD_NOW | RTLD_LOCAL
    );

    register_fn register_callbacks =
        symbol(adapter, "vizio_sdk_register_callbacks");

    method_fn construct =
        symbol(shim, "_ZN11ApplicationC1Ev");

    method_fn destroy =
        symbol(shim, "_ZN11ApplicationD1Ev");

    method_fn run =
        symbol(shim, "_ZN11Application3runEv");

    method_fn terminate =
        symbol(shim, "_ZN11Application9terminateEv");

    state_fn state =
        symbol(shim,
               "_ZN11Application15getCurrentStateEv");

    typed_method_fn threading_model =
        symbol(shim,
            "_ZN11Application17setThreadingModel"
            "ENS_14ThreadingModelE");

    method_fn display_construct =
        symbol(shim, "_ZN7DisplayC1Ev");

    method_fn display_destroy =
        symbol(shim, "_ZN7DisplayD1Ev");

    query_fn focus =
        symbol(shim, "AMClient_HasFocus");

    query_fn resource =
        symbol(shim, "AMClient_HasResource");

    window_query_fn availability =
        symbol(shim,
            "_ZN7Display29getWindowResourceAvailability"
            "EN6Window4TypeE");

    window_query_fn visibility =
        symbol(shim,
            "_ZN7Display24getWindowVisibilityState"
            "EN6Window4TypeE");

    uint64_t application[8] = {0};
    uint64_t display[8] = {0};

    construct(application);
    display_construct(display);

    int result = 1;

    int rc = register_callbacks(
        application, display, callback
    );

    printf("CALLBACK_REGISTRATION=%d\n", rc);

    if (rc)
        goto cleanup;

    threading_model(application, 0);
    run(application);

    for (unsigned i = 0; i < 10; ++i) {

        printf(
            "SDK_STATE=%u FOCUS=%u RESOURCE=%u "
            "GRAPHICS_AVAIL=%u VIDEO_AVAIL=%u "
            "VIDEO_VISIBILITY=%u\n",
            state(application),
            focus(),
            resource(),
            availability(display, 0),
            availability(display, 1),
            visibility(display, 1)
        );

        if (admitted(
                application, state, focus, resource
            ) &&
            atomic_load(&video_available) &&
            availability(display, 1)) {

            result = test_media(
                argc, argv,
                application, display,
                state, focus, resource,
                availability
            );

            break;
        }

        sleep(1);
    }

cleanup:

    printf("FINAL_MEDIA_TEST_RESULT=%d\n", result);

    if (state(application) != 0)
        terminate(application);

    printf("FINAL_SDK_STATE=%u\n",
           state(application));

    puts("=== DESTROY DISPLAY ===");
    display_destroy(display);

    puts("=== DESTROY APPLICATION ===");
    destroy(application);

    puts("MEDIA_PROBE_COMPLETE");

    return result;
}
