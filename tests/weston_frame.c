/* Link with the recipe's Weston build. See nested-weston.md. */
#include <linux/input-event-codes.h>
#include <stdio.h>
#include <stdlib.h>
#include "shared/cairo-util.h"

static int failures;
static int recording;
static void *pending_button;

void *__real_malloc(size_t size);
void __real_free(void *ptr);

void *__wrap_malloc(size_t size)
{
    void *ptr = __real_malloc(size);
    if (recording)
        pending_button = ptr;
    return ptr;
}

void __wrap_free(void *ptr)
{
    if (ptr == pending_button)
        pending_button = NULL;
    __real_free(ptr);
}

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "line %d: %s\n", __LINE__, #expr); failures++; \
} } while (0)

static void crossing(struct theme *theme, unsigned button)
{
    struct frame *frame = frame_create(theme, 480, 320, FRAME_BUTTON_NONE, "Test", NULL);
    int title = theme->margin + theme->titlebar_height / 2;
    if (!frame) {
        CHECK(frame);
        return;
    }
    frame_interior(frame, NULL, NULL, NULL, NULL);
    CHECK(frame_pointer_enter(frame, NULL, 200, 160) == THEME_LOCATION_CLIENT_AREA);
    CHECK(frame_pointer_button(frame, NULL, button, WL_POINTER_BUTTON_STATE_PRESSED)
          == THEME_LOCATION_CLIENT_AREA);
    CHECK(frame_pointer_motion(frame, NULL, 200, title) == THEME_LOCATION_TITLEBAR);
    CHECK(frame_pointer_button(frame, NULL, button, WL_POINTER_BUTTON_STATE_RELEASED)
          == THEME_LOCATION_CLIENT_AREA);

    CHECK(frame_pointer_button(frame, NULL, button, WL_POINTER_BUTTON_STATE_PRESSED)
          == THEME_LOCATION_TITLEBAR);
    CHECK(frame_pointer_motion(frame, NULL, 200, 160) == THEME_LOCATION_CLIENT_AREA);
    CHECK(frame_pointer_button(frame, NULL, button, WL_POINTER_BUTTON_STATE_RELEASED)
          != THEME_LOCATION_CLIENT_AREA);
    CHECK(frame_pointer_button(frame, NULL, button, WL_POINTER_BUTTON_STATE_RELEASED)
          != THEME_LOCATION_CLIENT_AREA);
    frame_pointer_leave(frame, NULL);
    frame_destroy(frame);
}

static void close_button(struct theme *theme, int double_click)
{
    struct frame *frame = frame_create(theme, 480, 320, FRAME_BUTTON_CLOSE, "Test", NULL);
    int x, y, width;
    if (!frame) {
        CHECK(frame);
        return;
    }
    frame_interior(frame, &x, &y, &width, NULL);
    int close_x = x + width - 10, close_y = y - 12;
    if (double_click) {
        frame_pointer_enter(frame, NULL, 200, close_y);
        frame_double_click(frame, NULL, BTN_LEFT, WL_POINTER_BUTTON_STATE_PRESSED);
        CHECK(frame_status(frame) & FRAME_STATUS_MAXIMIZE);
        frame_pointer_motion(frame, NULL, close_x, close_y);
        frame_double_click(frame, NULL, BTN_LEFT, WL_POINTER_BUTTON_STATE_RELEASED);
    } else {
        frame_pointer_enter(frame, NULL, close_x, close_y);
        frame_pointer_button(frame, NULL, BTN_MIDDLE, WL_POINTER_BUTTON_STATE_PRESSED);
        frame_pointer_leave(frame, NULL);
    }
    CHECK(!(frame_status(frame) & FRAME_STATUS_CLOSE));
    frame_pointer_enter(frame, NULL, close_x, close_y);
    frame_pointer_button(frame, NULL, BTN_LEFT, WL_POINTER_BUTTON_STATE_PRESSED);
    frame_pointer_button(frame, NULL, BTN_LEFT, WL_POINTER_BUTTON_STATE_RELEASED);
    CHECK(frame_status(frame) & FRAME_STATUS_CLOSE);
    frame_destroy(frame);
}

static void destroy_pressed(struct theme *theme)
{
    struct frame *frame = frame_create(theme, 480, 320, FRAME_BUTTON_NONE, NULL, NULL);
    if (!frame) {
        CHECK(frame);
        return;
    }
    frame_pointer_enter(frame, NULL, 200, 160);
    /* Observe the press record, not the allocations owned by Cairo/Pango. */
    recording = 1;
    frame_pointer_button(frame, NULL, BTN_LEFT, WL_POINTER_BUTTON_STATE_PRESSED);
    recording = 0;
    CHECK(pending_button);
    frame_destroy(frame);
    CHECK(!pending_button);
    if (pending_button) {
        __real_free(pending_button);
        pending_button = NULL;
    }
}

int main(void)
{
    struct theme *theme = theme_create();
    if (!theme)
        return 1;
    crossing(theme, BTN_RIGHT);
    crossing(theme, BTN_LEFT);
    crossing(theme, BTN_MIDDLE);
    close_button(theme, 0);
    close_button(theme, 1);
    destroy_pressed(theme);
    theme_destroy(theme);
    if (!failures)
        puts("Weston frame input: passed");
    return failures != 0;
}
