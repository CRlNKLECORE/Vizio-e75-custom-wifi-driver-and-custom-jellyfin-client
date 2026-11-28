#!/bin/sh

export PATH=/system/bin:/system/xbin:/sbin:/bin:/usr/bin
export LD_LIBRARY_PATH=/system/lib:/system/vendor/lib:/vendor/lib:/lib:/usr/lib

umask 077

STATE=/data/vizio-jellyfin-boot
TARGET=/system/bin/appletv/appletv/appletv.sh
RUNTIME=/tmp/jf-sdk-233
BUNDLE=/data/jf-media-233/bundle
LOCK=/tmp/vizio-jellyfin-boot.lock

test ! -e "$STATE/disabled" || exit 0

mkdir "$LOCK" 2>/dev/null || exit 0

trap 'rmdir "$LOCK" 2>/dev/null' 0

# Logging handled by caller.

echo "=== JELLYFIN BOOT RESTORATION ==="
cat /proc/uptime

same() {
    test -s "$1" || return 1
    test -s "$2" || return 1

    left=$(cat "$1" && printf '.') || return 1
    right=$(cat "$2" && printf '.') || return 1

    test "$left" = "$right"
}

if ! same "$STATE/launcher.sh" "$STATE/launcher.sh"; then
    echo "STOP: Persistent launcher unreadable"
    exit 1
fi

for name in \
    vizio-managed-host-181 \
    libvizio-managed-ui-181.so \
    libmanaged-sdk-callbacks-164.so
do
    if ! test -s "$BUNDLE/$name"; then
        echo "STOP: Missing application component: $name"
        exit 1
    fi
done

manager_idle() {
    test -s /tmp/amapp_info || return 1

    info=$(cat /tmp/amapp_info 2>/dev/null) || return 1

    case "
$info
" in
        *'
Res:conjure
'*) ;;
        *) return 1 ;;
    esac

    case "
$info
" in
        *'
Focus:conjure
'*) ;;
        *) return 1 ;;
    esac

    return 0
}

idle() {
    manager_idle || return 1

    for p in /proc/[0-9]*; do
        exe=$(readlink "$p/exe" 2>/dev/null)

        case "$exe" in
            /data/jf-*/bundle/vizio-managed-host-181|\
            /system/bin/appletv/*)
                return 1
                ;;
        esac
    done

    return 0
}

i=0

while test "$i" -lt 450; do

    test ! -e "$STATE/disabled" || exit 0

    if ! manager_idle; then

        if test $((i % 15)) -eq 0; then
            echo "WAIT: Application manager not ready"
            cat /proc/uptime
        fi

        i=$((i + 1))
        sleep 2
        continue
    fi

    if test -f "$TARGET"; then

        if same "$TARGET" "$STATE/launcher.sh"; then
            echo "PASS: Jellyfin launcher already active"
            exit 0
        fi

        if same "$TARGET" "$STATE/factory-launcher.sh" &&
           idle
        then

            if grep -q " $TARGET " /proc/mounts; then
                echo "STOP: Unexpected existing overlay"
                exit 1
            fi

            mkdir -p "$RUNTIME" || exit 1

            if test -e "$RUNTIME/launcher.sh"; then
                same "$RUNTIME/launcher.sh" \
                    "$STATE/launcher.sh" || exit 1
            else
                cp "$STATE/launcher.sh" \
                    "$RUNTIME/launcher.sh" || exit 1
            fi

            chmod 700 "$RUNTIME/launcher.sh" || exit 1

            if ! idle; then
                echo "WAIT: Application state changed"
                i=$((i + 1))
                sleep 2
                continue
            fi

            if ! same "$TARGET" "$STATE/factory-launcher.sh"; then
                echo "WAIT: Factory launcher changed"
                i=$((i + 1))
                sleep 2
                continue
            fi

            /bin/mount -o bind \
                "$RUNTIME/launcher.sh" \
                "$TARGET" || exit 1

            same "$TARGET" "$STATE/launcher.sh" || {
                echo "FAIL: Launcher verification"
                exit 1
            }

            echo "PASS: Persistent Jellyfin launcher activated"
            cat /proc/uptime

            exit 0
        fi
    fi

    i=$((i + 1))
    sleep 2

done

echo "STOP: Factory launcher or application manager not ready"
exit 1
