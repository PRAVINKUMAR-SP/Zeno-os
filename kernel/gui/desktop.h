#ifndef ZENO_DESKTOP_H
#define ZENO_DESKTOP_H

#include <stdint.h>
#include "../graphics/framebuffer.h"
#include "../drivers/mouse.h"
#include "../drivers/event_queue.h"

#define MAX_WINDOWS 10

/* Desktop and OOBE States */
typedef enum {
    OOBE_STEP_WELCOME = 0,
    OOBE_STEP_ACCOUNT = 1,
    OOBE_STEP_WIFI = 2,
    OOBE_STEP_INSTALL = 3,
    OOBE_STEP_FINISH = 4,
    DESKTOP_ACTIVE = 5
} OSState;

typedef struct {
    int x;
    int y;
    int width;
    int height;
    int enabled;
    int focused;
    int hovered;
    int pressed;
    const char* label;
} ZenoButton;

int button_contains(const ZenoButton* btn, int mouse_x, int mouse_y);

typedef struct Window Window;

typedef void (*WindowRenderFunc)(Window* win);
typedef void (*WindowClickFunc)(Window* win, int rel_x, int rel_y);
typedef void (*WindowKeyFunc)(Window* win, uint16_t key);

struct Window {
    int id;
    const char* title;
    int x, y, width, height;
    int orig_x, orig_y, orig_width, orig_height;
    int is_active;
    int is_minimized;
    int is_maximized;
    const uint32_t (*icon)[24];
    WindowRenderFunc render;
    WindowClickFunc on_click;
    WindowKeyFunc on_key;
    void* user_data;
};

void desktop_init(void);
void desktop_dispatch_event(const InputEvent* ev);
void desktop_update_mouse(MouseState mouse);
void desktop_handle_key(uint16_t key);
void desktop_render(void);
void desktop_open_window(int id);
void desktop_close_window(int id);
void desktop_maximize_window(int id);

OSState desktop_get_os_state(void);
void desktop_set_os_state(OSState state);

#endif /* ZENO_DESKTOP_H */
