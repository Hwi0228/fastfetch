#include "displayserver.h"
#include "common/strutil.h"

#include <stdlib.h>

/*
 * Redox currently has no display-server backend in Fastfetch.
 * Report the session protocol when it is exposed through standard
 * environment variables, but do not attempt Linux-specific DRM,
 * Wayland, or X11 device discovery.
 */
void ffConnectDisplayServerImpl(FFDisplayServerResult* ds) {
    const char* env = getenv("XDG_SESSION_TYPE");
    if (env != nullptr && env[0] != '\0') {
        if (ffStrEqualsIgnCase(env, "wayland")) {
            ffStrbufSetStatic(&ds->wmProtocolName, FF_WM_PROTOCOL_WAYLAND);
        } else if (ffStrEqualsIgnCase(env, "x11") || ffStrEqualsIgnCase(env, "xorg")) {
            ffStrbufSetStatic(&ds->wmProtocolName, FF_WM_PROTOCOL_X11);
        } else if (ffStrEqualsIgnCase(env, "tty")) {
            ffStrbufSetStatic(&ds->wmProtocolName, FF_WM_PROTOCOL_TTY);
        } else {
            ffStrbufSetS(&ds->wmProtocolName, env);
        }
        return;
    }

    if (getenv("WAYLAND_DISPLAY") != nullptr || getenv("WAYLAND_SOCKET") != nullptr) {
        ffStrbufSetStatic(&ds->wmProtocolName, FF_WM_PROTOCOL_WAYLAND);
    } else if (getenv("DISPLAY") != nullptr) {
        ffStrbufSetStatic(&ds->wmProtocolName, FF_WM_PROTOCOL_X11);
    } else {
        env = getenv("TERM");
        if (env != nullptr && ffStrEqualsIgnCase(env, "linux")) {
            ffStrbufSetStatic(&ds->wmProtocolName, FF_WM_PROTOCOL_TTY);
        }
    }
}
