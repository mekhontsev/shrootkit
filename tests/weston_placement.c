/* Run under Weston's desktop shell with the default top panel. */
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <assert.h>
#include <stdio.h>

enum { WIDTH = 240, PANEL = 32 };

static XPoint map_at(Display *display, int x, int y, int height)
{
    Window root = DefaultRootWindow(display), child;
    Window window = XCreateSimpleWindow(display, root, x, y, WIDTH, height, 0, 0, 0);
    XSizeHints hints = { .flags = USPosition, .x = x, .y = y };
    XSetWMNormalHints(display, window, &hints);
    XStoreName(display, window, "X11 placement");
    XSelectInput(display, window, StructureNotifyMask);
    XMapWindow(display, window);

    /* EVENT_WAIT: XWM sends the final position after mapping, even without
     * an input seat. The runner bounds the entire test. */
    XEvent event;
    int mapped = 0;
    do {
        XWindowEvent(display, window, StructureNotifyMask, &event);
        if (event.type == MapNotify) mapped = 1;
    } while (!mapped || event.type != ConfigureNotify || !event.xconfigure.send_event);

    int actual_x, actual_y;
    assert(XTranslateCoordinates(display, window, root, 0, 0, &actual_x, &actual_y, &child));
    fprintf(stderr, "requested %d,%d h=%d: client %d,%d\n", x, y, height, actual_x, actual_y);
    XDestroyWindow(display, window);
    return (XPoint){actual_x, actual_y};
}

int main(void)
{
    Display *display = XOpenDisplay(NULL);
    assert(display);
    int width = DisplayWidth(display, DefaultScreen(display));
    int height = DisplayHeight(display, DefaultScreen(display));
    /* Measure the decoration offset rather than assuming a theme. */
    XPoint first = map_at(display, 50, 100, 100);
    XPoint next = map_at(display, 150, 150, 100);
    assert(next.x == first.x + 100 && next.y == first.y + 50);
    int top = PANEL + first.y - 100;
    assert(top > PANEL);
    assert(map_at(display, 50, 1, 100).y == top);
    assert(map_at(display, 50, PANEL, 100).y == top);
    assert(map_at(display, 50, 1, height).y == top);
    XPoint right = map_at(display, width - 1, 100, 100);
    assert(right.x > next.x && right.x + WIDTH <= width && right.y == first.y);
    XCloseDisplay(display);
    puts("X11 placement: passed");
    return 0;
}
