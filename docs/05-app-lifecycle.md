# 05. Why I stopped trying to draw over SmartCast

I didn't need Apple TV, so why not use its existing application slot? It was already a registered native app, which meant the TV knew how to allocate resources to it and deal with its lifecycle.

The package is mounted as a read-only squashfs under `/system/bin/appletv`. The normal entry is `/system/bin/appletv/appletv/appletv.sh`, which in turn runs the partner launcher. I verified file-level bind mounts and a temporary launch witness. Pressing Home let the factory manager shut the app down. Unmounting while the launcher was still open failed with `EBUSY`, as expected.

The first experiments replacing only the partner launcher were a waste of time. SDK initialization appeared to work, but every state sample was idle, focus=0 and resource=0. Manually requesting the application transition didn't fix it either. A nonzero app ID didn't mean the manager admitted the program. The registration helper was checking the actual registered launch path.

Step 155 was the breakthrough: the registered **outer** launcher was the route that actually worked. I did not need to edit app-manager shared memory, force resource grants, restart core services or replace the factory app registry. The factory process chain and normal admission were what I needed.

## Native SDK and graphics

The host loads `/system/bin/viziondk/libshim_lib.so` with `RTLD_NOW | RTLD_GLOBAL`, uses the factory application lifecycle, and checks actual focus and resource admission. Only then does the UI module run. The vendor C++ ABI and the port's libc++ aren't interchangeable. I kept the vendor callback adapter isolated and used a C boundary between it and the modern C++ code.

A lot of the graphics problems came down to the ordering and geometry:

1. Obtain the SDK-owned native graphics window using the preferred graphics resolution (1920x1080).
2. Initialize EGL and create the window surface using the real native wrapper.
3. Place and ready the window using the *native* panel dimensions (3840x2160), not the preferred graphics dimensions.
4. Create the context, make it current and render while the application is permitted to do so.
5. On visibility/resource loss, coordinate renderer shutdown before the SDK destroys its window.

The placement and context-order corrections were made together; I can't claim which alone was enough. The result was physically verified full-screen in Steps 196 and 198. Step 199 preserved the working host and renderer sources.

The SDK callback bridge uses the observed vendor `std::function` ABI instead of passing a modern C++ `std::function` across a binary boundary. Event 1 is resource available, event 2 lost, event 3 visibility, event 4 transition. Graphics type 0 and video type 1 are distinct. The public allocator is for graphics; video gets admitted through the SDK's resource lifecycle. Don't synthesize a graphics window or call an unverified private function to get a video plane.

There is still a shutdown issue: some sessions returned SDK idle and then aborted with exit 134 during teardown. A later session left a stubborn old host, which I recovered from with a physical power cycle. Normal Home/stop behavior was much better than trying to kill the TV's core services.
