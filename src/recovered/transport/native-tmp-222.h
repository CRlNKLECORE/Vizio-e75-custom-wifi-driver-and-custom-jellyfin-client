#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct vizio_tmp_player vizio_tmp_player;

enum vizio_tmp_state {
    VIZIO_TMP_IDLE = 0,
    VIZIO_TMP_OPENING,
    VIZIO_TMP_PLAYING,
    VIZIO_TMP_PAUSED,
    VIZIO_TMP_FAILED
};

struct vizio_tmp_snapshot {
    uint32_t state;
    uint32_t duration_seconds;
    uint64_t position_ms;
    uint32_t duration_valid;
    uint32_t position_valid;
};

typedef int (*vizio_tmp_admission_fn)(void *opaque);

/*
 * All functions must be serialized by the caller.
 * The eventual Switchfin playback worker owns this object.
 *
 * No vendor C++ objects cross this boundary.
 * No URLs or credentials are logged by this component.
 */

vizio_tmp_player *vizio_tmp_create(
    vizio_tmp_admission_fn admitted,
    void *opaque
);

int vizio_tmp_open(
    vizio_tmp_player *player,
    const char *uri,
    int argc,
    char **argv
);

int vizio_tmp_pause(vizio_tmp_player *player);

int vizio_tmp_resume(vizio_tmp_player *player);

int vizio_tmp_seek(
    vizio_tmp_player *player,
    uint32_t seconds
);

int vizio_tmp_sample(
    vizio_tmp_player *player,
    struct vizio_tmp_snapshot *snapshot
);

int vizio_tmp_close(vizio_tmp_player *player);

int vizio_tmp_destroy(vizio_tmp_player *player);

#ifdef __cplusplus
}
#endif
