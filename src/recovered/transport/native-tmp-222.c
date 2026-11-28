#define _GNU_SOURCE

#include "native-tmp-222.h"

#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef int (*init_fn)(int, char **);
typedef int (*exit_fn)(void);
typedef int (*open_fn)(uint32_t, const char *);
typedef int (*command_fn)(uint32_t);
typedef int (*seek_fn)(uint32_t, uint32_t);
typedef int (*duration_fn)(uint32_t, uint32_t *);
typedef int (*position_fn)(uint32_t, uint64_t *);

struct vizio_tmp_player {
    void *library;

    init_fn init;
    exit_fn deinit;
    open_fn open;
    command_fn play;
    command_fn pause;
    command_fn stop;
    command_fn close;
    seek_fn seek;
    duration_fn duration;
    position_fn position;

    vizio_tmp_admission_fn admitted;
    void *opaque;

    enum vizio_tmp_state state;

    int initialized;
    int opened;
    int started;
    int poisoned;

    uint32_t duration_seconds;
    uint64_t position_ms;
};

static const uint32_t context = 0;

static int permitted(vizio_tmp_player *p)
{
    return p &&
           !p->poisoned &&
           p->admitted &&
           p->admitted(p->opaque);
}

static int status(const char *operation, int rc)
{
    printf("NATIVE_TMP_%s=%d\n", operation, rc);
    return rc;
}

static int load_api(vizio_tmp_player *p)
{
    if (p->library)
        return 0;

    p->library = dlopen(
        "/system/lib/libtplftmplayerClient.so",
        RTLD_NOW | RTLD_LOCAL
    );

    if (!p->library)
        return status("LOAD_FAILED", 1);

#define RESOLVE(member, symbol)                         \
    do {                                                \
        p->member = dlsym(p->library, symbol);           \
        if (!p->member)                                 \
            goto invalid;                               \
    } while (0)

    RESOLVE(init, "Tplf_TMP_Init");
    RESOLVE(deinit, "Tplf_TMP_Exit");
    RESOLVE(open, "Tplf_TMP_Open");
    RESOLVE(play, "Tplf_TMP_Play");
    RESOLVE(pause, "Tplf_TMP_Pause");
    RESOLVE(stop, "Tplf_TMP_Stop");
    RESOLVE(close, "Tplf_TMP_Close");
    RESOLVE(seek, "Tplf_TMP_Seek");
    RESOLVE(duration, "Tplf_TMP_GetDuration");
    RESOLVE(position, "Tplf_TMP_GetCurPosMS");

#undef RESOLVE

    uintptr_t base = (uintptr_t)p->init - 0x10dd0;

    if ((uintptr_t)p->deinit   != base + 0x12880 ||
        (uintptr_t)p->open     != base + 0x2d88 ||
        (uintptr_t)p->play     != base + 0x3230 ||
        (uintptr_t)p->pause    != base + 0x528c ||
        (uintptr_t)p->stop     != base + 0x3550 ||
        (uintptr_t)p->close    != base + 0x3a00 ||
        (uintptr_t)p->seek     != base + 0x55b4 ||
        (uintptr_t)p->duration != base + 0x4360 ||
        (uintptr_t)p->position != base + 0x5ffc)
        goto invalid;

    return status("ABI_VERIFIED", 0);

invalid:

    dlclose(p->library);
    p->library = NULL;
    p->poisoned = 1;

    return status("ABI_MISMATCH", 1);
}

vizio_tmp_player *vizio_tmp_create(
    vizio_tmp_admission_fn admitted,
    void *opaque
)
{
    if (!admitted)
        return NULL;

    vizio_tmp_player *p = calloc(1, sizeof(*p));

    if (!p)
        return NULL;

    p->admitted = admitted;
    p->opaque = opaque;
    p->state = VIZIO_TMP_IDLE;

    return p;
}

int vizio_tmp_close(vizio_tmp_player *p)
{
    if (!p)
        return 1;

    int failed = 0;

    /*
     * Cleanup is permitted even after resource revocation.
     * These calls only release our own media session.
     */

    if (p->started) {
        if (status("STOP", p->stop(context)))
            failed = 1;

        p->started = 0;
    }

    if (p->opened) {
        if (status("CLOSE", p->close(context)))
            failed = 1;

        p->opened = 0;
    }

    if (p->initialized) {
        if (status("EXIT", p->deinit()))
            failed = 1;

        p->initialized = 0;
    }

    p->duration_seconds = 0;
    p->position_ms = 0;

    if (failed)
        p->poisoned = 1;

    p->state = p->poisoned ?
        VIZIO_TMP_FAILED : VIZIO_TMP_IDLE;

    return failed || p->poisoned;
}

int vizio_tmp_open(
    vizio_tmp_player *p,
    const char *uri,
    int argc,
    char **argv
)
{
    if (!permitted(p) || !uri || !*uri)
        return 1;

    /*
     * Restrict this initial implementation to the URI
     * schemes already demonstrated on the physical TV.
     * HTTPS needs its own certificate-validation test.
     */
    if (strncmp(uri, "http://", 7) &&
        strncmp(uri, "file:///", 8))
        return status("UNVALIDATED_SCHEME", 1);

    if (vizio_tmp_close(p))
        return 1;

    if (load_api(p))
        return 1;

    if (!permitted(p))
        return 1;

    p->state = VIZIO_TMP_OPENING;

    if (status("INIT", p->init(argc, argv))) {
        p->poisoned = 1;
        p->state = VIZIO_TMP_FAILED;
        return 1;
    }

    p->initialized = 1;

    if (!permitted(p))
        goto failed;

    if (status("OPEN", p->open(context, uri)))
        goto failed;

    p->opened = 1;

    if (!permitted(p))
        goto failed;

    if (status("PLAY", p->play(context)))
        goto failed;

    p->started = 1;
    p->state = VIZIO_TMP_PLAYING;

    return 0;

failed:

    vizio_tmp_close(p);
    p->state = VIZIO_TMP_FAILED;

    return 1;
}

int vizio_tmp_pause(vizio_tmp_player *p)
{
    if (!permitted(p) ||
        p->state != VIZIO_TMP_PLAYING)
        return 1;

    int rc = status("PAUSE", p->pause(context));

    if (!rc)
        p->state = VIZIO_TMP_PAUSED;

    return rc;
}

int vizio_tmp_resume(vizio_tmp_player *p)
{
    if (!permitted(p) ||
        p->state != VIZIO_TMP_PAUSED)
        return 1;

    int rc = status("RESUME", p->play(context));

    if (!rc)
        p->state = VIZIO_TMP_PLAYING;

    return rc;
}

int vizio_tmp_seek(
    vizio_tmp_player *p,
    uint32_t seconds
)
{
    if (!permitted(p) || !p->started)
        return 1;

    if (p->duration_seconds &&
        seconds >= p->duration_seconds)
        seconds = p->duration_seconds - 1;

    /*
     * Verified seconds-based seek API.
     * Never pretend the decoder reached the requested
     * timestamp until GetCurPosMS reports it.
     */

    return status("SEEK", p->seek(context, seconds));
}

int vizio_tmp_sample(
    vizio_tmp_player *p,
    struct vizio_tmp_snapshot *snapshot
)
{
    if (!p || !snapshot)
        return 1;

    memset(snapshot, 0, sizeof(*snapshot));

    snapshot->state = p->state;
    snapshot->duration_seconds = p->duration_seconds;
    snapshot->position_ms = p->position_ms;

    if (!p->started)
        return 0;

    if (!permitted(p)) {
        vizio_tmp_close(p);
        snapshot->state = p->state;
        return 1;
    }

    struct {
        uint32_t before;
        uint32_t value;
        uint32_t after;
    } duration = {
        0x11223344, 0, 0x55667788
    };

    struct {
        uint64_t before;
        uint64_t value;
        uint64_t after;
    } position = {
        UINT64_C(0x1122334455667788),
        0,
        UINT64_C(0x8877665544332211)
    };

    int drc = p->duration(context, &duration.value);
    int prc = p->position(context, &position.value);

    if (duration.before != 0x11223344 ||
        duration.after != 0x55667788 ||
        position.before !=
            UINT64_C(0x1122334455667788) ||
        position.after !=
            UINT64_C(0x8877665544332211)) {

        p->poisoned = 1;

        vizio_tmp_close(p);

        snapshot->state = VIZIO_TMP_FAILED;

        return status("ABI_GUARD_FAILED", 1);
    }

    if (!drc && duration.value > 0) {
        p->duration_seconds = duration.value;
        snapshot->duration_valid = 1;
    }

    if (!prc) {
        p->position_ms = position.value;
        snapshot->position_valid = 1;
    }

    snapshot->duration_seconds = p->duration_seconds;
    snapshot->position_ms = p->position_ms;

    /*
     * Position can continue beyond the actual duration
     * on this firmware. EOF must use a validated event,
     * not an assumed clock comparison.
     */

    return 0;
}

int vizio_tmp_destroy(vizio_tmp_player *p)
{
    if (!p)
        return 0;

    int rc = vizio_tmp_close(p);

    /*
     * Retain the vendor library mapping until process
     * exit. Runtime unloading has not been validated.
     */

    free(p);

    return rc;
}
