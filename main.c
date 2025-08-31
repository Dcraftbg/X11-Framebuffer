#define die(fmt, ...) (fprintf(stderr, fmt "\n", ##__VA_ARGS__), exit(1))
#define W_RATIO 16
#define H_RATIO 9
#define FPS 60
#define SCALE 70
#define WIDTH (W_RATIO*SCALE)
#define HEIGHT (H_RATIO*SCALE)


#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <assert.h>

#include <X11/Xlib.h>
#include <unistd.h>
#include <time.h>

uint32_t* pixels = NULL;

uint64_t time_milis_unspec(void) {
    struct timespec timespec = { 0 };
    clock_gettime(CLOCK_MONOTONIC, &timespec);
    return (timespec.tv_sec * 1000) + timespec.tv_nsec / (1000*1000);
}
void sleep_milis(uint64_t milis) {
    usleep(milis * 1000);
}
int main(void) {
    Display* display = XOpenDisplay(NULL);
    if(display == NULL) die("No display");
    Window window = XCreateSimpleWindow(
            display, 
            XDefaultRootWindow(display),
            0, 0, WIDTH, HEIGHT,
            0, 0, 0
        );
    XWindowAttributes wa = { 0 };
    XGetWindowAttributes(display, window, &wa);

    pixels = calloc(WIDTH*HEIGHT, sizeof(*pixels));
    assert(pixels);
    XImage *image = XCreateImage(display, wa.visual, wa.depth, ZPixmap, 0, (char*)pixels, WIDTH, HEIGHT, 32, WIDTH*sizeof(pixels[0]));
    GC gc = XCreateGC(display, window, 0, NULL);
    Atom wm_delete_window = XInternAtom(display, "WM_DELETE_WINDOW", 0);
    XSetWMProtocols(display, window, &wm_delete_window, 1);
    XSelectInput(display, window, KeyPressMask /*| ...*/);
    XMapWindow(display, window);

    bool should_close = false;

    uint32_t delta = 0;

    uint64_t frame_time_now = time_milis_unspec();
    uint64_t frame_time_last = frame_time_now;
    uint64_t target_milis = (1*1000)/FPS;
    while(!should_close) {
        uint64_t delta_time_milis = frame_time_now - frame_time_last;
        for(size_t y = 0; y < HEIGHT; ++y) {
            size_t ry = (y + delta) % HEIGHT;
            for(size_t x = 0; x < WIDTH; ++x) {
                size_t rx = (x + delta * WIDTH / HEIGHT) % WIDTH;
                uint32_t r = (x * 255) / WIDTH;
                uint32_t g = (y * 255) / HEIGHT;
                pixels[ry * WIDTH + rx] = 0xFF000000 | (r << 16) | (g << 8) | 0;
            }
        }
        delta++;
        while(XPending(display) > 0) {
            XEvent event = { 0 };
            XNextEvent(display, &event);
            switch(event.type) {
            case KeyPress:
                /*
                Looking up keys
                switch(XLookupKeysym(&event.xkey, 0)) {
                }
                */
                break;
            case ClientMessage:
                if ((Atom) event.xclient.data.l[0] == wm_delete_window) {
                    should_close = true;
                }
                break;
            }
        }
        // Do drawing logic
        XPutImage(display, window, gc, image, 0, 0, 0, 0, WIDTH, HEIGHT);
        frame_time_last = frame_time_now;
        frame_time_now = time_milis_unspec();
        uint64_t time_diff = frame_time_now - frame_time_last;
        if(time_diff < target_milis) sleep_milis(target_milis - time_diff);
    }
    XCloseDisplay(display);
    return 0;
}
