#include "view/mpv_core.hpp"
#include "native-tmp-222.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <deque>
#include <mutex>
#include <string>
#include <thread>
#include <utility>

extern "C" int vizio_managed_media_admitted(void);

namespace {

using namespace std::chrono_literals;

enum class Command {
    Open,
    Close,
    Toggle,
    Seek
};

enum class Notice {
    Loaded,
    Sample,
    Paused,
    Resumed,
    Error
};

struct Job {
    Command command;
    unsigned generation;
    std::string uri;
    uint32_t seconds = 0;
};

struct Event {
    Notice notice;
    unsigned generation;
    vizio_tmp_snapshot snapshot{};
};

class PlaybackWorker {
public:
    void submit(Job job, bool replace = false)
    {
        std::lock_guard<std::mutex> lock(mutex);

        if (stopping)
            return;

        if (replace)
            commands.clear();

        if (!thread.joinable())
            thread = std::thread(
                &PlaybackWorker::run, this
            );

        commands.push_back(std::move(job));
        condition.notify_one();
    }

    std::deque<Event> drain()
    {
        std::lock_guard<std::mutex> lock(mutex);

        std::deque<Event> result;
        result.swap(events);

        return result;
    }

    void shutdown()
    {
        {
            std::lock_guard<std::mutex> lock(mutex);

            stopping = true;
            commands.clear();
            events.clear();
            condition.notify_all();
        }

        if (thread.joinable())
            thread.join();
    }

    ~PlaybackWorker()
    {
        shutdown();
    }

private:
    std::mutex mutex;
    std::condition_variable condition;

    std::deque<Job> commands;
    std::deque<Event> events;

    std::thread thread;
    bool stopping = false;

    static int admitted(void *)
    {
        return vizio_managed_media_admitted();
    }

    void publish(Event event)
    {
        std::lock_guard<std::mutex> lock(mutex);

        if (stopping)
            return;

        /*
         * Coalesce repetitive position updates.
         * Preserve transport and lifecycle events.
         */
        if (event.notice == Notice::Sample &&
            !events.empty() &&
            events.back().notice == Notice::Sample &&
            events.back().generation == event.generation) {

            events.back() = event;
            return;
        }

        events.push_back(event);
    }

    void run()
    {
        vizio_tmp_player *player =
            vizio_tmp_create(admitted, nullptr);

        bool opened = false;
        bool paused = false;
        bool loaded = false;

        unsigned generation = 0;

        auto started =
            std::chrono::steady_clock::now();

        char name[] = "vizio-switchfin";
        char *argv[] = {name, nullptr};

        auto close_session = [&]() {
            if (player)
                vizio_tmp_close(player);

            opened = false;
            paused = false;
            loaded = false;
        };

        auto fail = [&]() {
            close_session();

            publish({
                Notice::Error,
                generation,
                {}
            });
        };

        for (;;) {

            Job job{Command::Close, 0, {}, 0};
            bool have_job = false;

            {
                std::unique_lock<std::mutex> lock(mutex);

                condition.wait_for(
                    lock, 500ms,
                    [&]() {
                        return stopping ||
                               !commands.empty();
                    }
                );

                if (stopping)
                    break;

                if (!commands.empty()) {
                    job = std::move(commands.front());
                    commands.pop_front();
                    have_job = true;
                }
            }

            if (have_job) {

                if (job.command == Command::Close) {
                    close_session();
                    generation = job.generation;
                    continue;
                }

                if (job.command == Command::Open) {
                    close_session();
                    generation = job.generation;

                    if (!player ||
                        vizio_tmp_open(
                            player,
                            job.uri.c_str(),
                            1,
                            argv
                        )) {

                        fail();
                        continue;
                    }

                    opened = true;

                    started =
                        std::chrono::steady_clock::now();

                } else if (
                    opened &&
                    job.generation == generation
                ) {

                    if (job.command == Command::Toggle) {

                        const int rc = paused
                            ? vizio_tmp_resume(player)
                            : vizio_tmp_pause(player);

                        if (rc) {
                            fail();
                            continue;
                        }

                        paused = !paused;

                        publish({
                            paused
                                ? Notice::Paused
                                : Notice::Resumed,
                            generation,
                            {}
                        });
                    }

                    if (job.command == Command::Seek) {

                        if (vizio_tmp_seek(
                                player, job.seconds
                            )) {

                            std::puts(
                                "NATIVE_SEEK_REJECTED"
                            );
                        }
                    }
                }
            }

            if (!opened)
                continue;

            vizio_tmp_snapshot snapshot{};

            if (vizio_tmp_sample(player, &snapshot)) {
                fail();
                continue;
            }

            if (!loaded) {

                /*
                 * A successful Open/Play call alone
                 * does not establish actual playback.
                 */
                if (snapshot.duration_valid &&
                    snapshot.duration_seconds > 0 &&
                    snapshot.position_valid &&
                    snapshot.position_ms > 0) {

                    loaded = true;

                    publish({
                        Notice::Loaded,
                        generation,
                        snapshot
                    });

                } else if (
                    std::chrono::steady_clock::now()
                        - started > 20s
                ) {

                    std::puts(
                        "NATIVE_PLAYBACK_START_TIMEOUT"
                    );

                    fail();
                    continue;
                }
            }

            if (loaded)
                publish({
                    Notice::Sample,
                    generation,
                    snapshot
                });
        }

        close_session();

        if (player)
            vizio_tmp_destroy(player);

        std::puts("NATIVE_PLAYBACK_WORKER_EXITED");
    }
};

PlaybackWorker worker;

/*
 * These fields belong exclusively to the UI thread.
 * The worker communicates only through queued events.
 */
unsigned current_generation = 0;

bool active = false;
bool ready = false;
bool paused = false;

bool approved_fixture(const std::string &uri)
{
    return uri ==
        "http://127.0.0.1:18080/fixture.mp4" ||
        uri ==
        "file:///data/jf-switchfin-213/"
        "fixtures/h264-aac-1080p.mp4";
}

void update_snapshot(
    MPVCore &mpv,
    const vizio_tmp_snapshot &snapshot
)
{
    if (snapshot.duration_valid &&
        snapshot.duration_seconds > 0 &&
        mpv.duration != snapshot.duration_seconds) {

        mpv.duration = snapshot.duration_seconds;

        mpv.getEvent()->fire(
            MpvEventEnum::UPDATE_DURATION
        );
    }

    if (snapshot.position_valid &&
        mpv.duration > 0) {

        const double seconds = std::min(
            snapshot.position_ms / 1000.0,
            static_cast<double>(mpv.duration)
        );

        mpv.playback_time = seconds;

        const int64_t progress =
            static_cast<int64_t>(seconds);

        if (mpv.video_progress != progress) {
            mpv.video_progress = progress;

            mpv.getEvent()->fire(
                MpvEventEnum::UPDATE_PROGRESS
            );
        }
    }
}

} // namespace

extern "C" void vizio_native_player_pump(void)
{
    auto events = worker.drain();

    for (const auto &event : events) {

        if (event.generation != current_generation ||
            !active)
            continue;

        auto &mpv = MPVCore::instance();

        switch (event.notice) {

        case Notice::Loaded:

            ready = true;
            paused = false;

            update_snapshot(mpv, event.snapshot);

            mpv.getEvent()->fire(
                MpvEventEnum::MPV_LOADED
            );

            mpv.getEvent()->fire(
                MpvEventEnum::LOADING_END
            );

            mpv.getEvent()->fire(
                MpvEventEnum::MPV_RESUME
            );

            break;

        case Notice::Sample:
            update_snapshot(mpv, event.snapshot);
            break;

        case Notice::Paused:
            paused = true;

            mpv.getEvent()->fire(
                MpvEventEnum::MPV_PAUSE
            );
            break;

        case Notice::Resumed:
            paused = false;

            mpv.getEvent()->fire(
                MpvEventEnum::MPV_RESUME
            );
            break;

        case Notice::Error:

            active = false;
            ready = false;
            paused = false;

            mpv.getEvent()->fire(
                MpvEventEnum::LOADING_END
            );

            mpv.getEvent()->fire(
                MpvEventEnum::MPV_FILE_ERROR
            );

            break;
        }
    }
}

extern "C" void vizio_native_player_shutdown(void)
{
    ++current_generation;

    active = false;
    ready = false;
    paused = false;

    worker.shutdown();
}

MPVCore::MPVCore()
{
    init();
}

void MPVCore::init()
{
    duration = 0;
    video_progress = 0;
    playback_time = 0;
    video_speed = 1.0;
    volume = 100;

    std::puts("VIZIO_NATIVE_PLAYER_INITIALIZED");
}

void MPVCore::clean()
{
    stop();
}

void MPVCore::restart()
{
    stop();
    init();
}

bool MPVCore::isStopped() const
{
    return !active;
}

bool MPVCore::isPaused()
{
    return paused;
}

bool MPVCore::isValid()
{
    return active && ready && duration > 0;
}

double MPVCore::getSpeed() const
{
    return video_speed;
}

std::string MPVCore::getCacheSpeed() const
{
    return "N/A";
}

MPVMap MPVCore::supportCodecs()
{
    return {};
}

void MPVCore::setUrl(
    const std::string &url,
    const std::string &extra,
    const std::string &method,
    uint64_t userdata
)
{
    (void)extra;
    (void)userdata;

    stop();

    const auto generation = ++current_generation;

    /*
     * Real authenticated media URLs remain disabled
     * until header handling is validated.
     */
    if (method != "replace" ||
        !approved_fixture(url)) {

        std::puts("NATIVE_STREAM_NOT_YET_APPROVED");

        brls::sync([this, generation]() {

            if (generation == current_generation)
                mpvCoreEvent.fire(
                    MpvEventEnum::MPV_FILE_ERROR
                );
        });

        return;
    }

    active = true;
    ready = false;
    paused = false;

    worker.submit({
        Command::Open,
        generation,
        url,
        0
    }, true);

    mpvCoreEvent.fire(MpvEventEnum::START_FILE);
    mpvCoreEvent.fire(MpvEventEnum::LOADING_START);
}

void MPVCore::commandArgs(const char *const *args)
{
    if (!args || !args[0])
        return;

    if (!std::strcmp(args[0], "loadfile") && args[1])
        setUrl(args[1]);

    else if (!std::strcmp(args[0], "stop"))
        stop();
}

std::string MPVCore::getString(const std::string &key)
{
    (void)key;
    return {};
}

double MPVCore::getDouble(const std::string &key)
{
    if (key == "speed")
        return video_speed;

    if (key == "volume")
        return volume;

    if (key == "duration")
        return duration;

    if (key == "playback-time" || key == "time-pos")
        return playback_time;

    return 0.0;
}

void MPVCore::setDouble(
    const std::string &key,
    double value
)
{
    if (key == "time-pos")
        seek(value);
}

int64_t MPVCore::getInt(
    const std::string &key,
    int64_t default_value
)
{
    if (key == "volume")
        return volume;

    return default_value;
}

void MPVCore::setInt(
    const std::string &key,
    int64_t value
)
{
    (void)key;
    (void)value;
}

void MPVCore::togglePlay()
{
    if (!active || !ready)
        return;

    worker.submit({
        Command::Toggle,
        current_generation,
        {},
        0
    });
}

void MPVCore::stop()
{
    const bool was_active = active;

    active = false;
    ready = false;
    paused = false;

    const auto generation = ++current_generation;

    if (was_active) {

        worker.submit({
            Command::Close,
            generation,
            {},
            0
        }, true);

        /*
         * Preserve the last observed timestamp
         * while Switchfin reports playback stop.
         */
        mpvCoreEvent.fire(MpvEventEnum::MPV_STOP);
    }

    duration = 0;
    video_progress = 0;
    playback_time = 0;
}

void MPVCore::seek(
    double value,
    const std::string &flags
)
{
    if (!active || !ready ||
        duration <= 0 || !std::isfinite(value))
        return;

    double target = value;

    if (flags.find("relative") != std::string::npos)
        target += playback_time;

    target = std::max(
        0.0,
        std::min(
            target,
            static_cast<double>(duration - 1)
        )
    );

    worker.submit({
        Command::Seek,
        current_generation,
        {},
        static_cast<uint32_t>(target)
    });
}

void MPVCore::setSpeed(double value)
{
    (void)value;
}

void MPVCore::enableVO(bool value)
{
    (void)value;
}

void MPVCore::setAspect(const std::string &value)
{
    (void)value;
}

void MPVCore::setFrameSize(brls::Rect rect)
{
    (void)rect;
}

void MPVCore::draw(brls::Rect rect, float alpha)
{
    /*
     * Native video is composed by the factory service.
     * The EGL framebuffer only carries UI elements.
     *
     * Transparent playback rendering is integrated
     * separately from the transport worker.
     */
    (void)rect;
    (void)alpha;
}

void MPVCore::reset()
{
    stop();
    mpvCoreEvent.fire(MpvEventEnum::RESET);
}
