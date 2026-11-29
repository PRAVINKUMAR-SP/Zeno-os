#ifndef ZENO_DESKTOP_H
#define ZENO_DESKTOP_H

#include <stdint.h>
#include "../graphics/framebuffer.h"
#include "../drivers/mouse.h"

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

typedef struct Window Window;

typedef void (*WindowRenderFunc)(Window* win);
typedef void (*WindowClickFunc)(Window* win, int rel_x, int rel_y);
typedef void (*WindowKeyFunc)(Window* win, char c);

struct Window {
    int id;
    const char* title;
    int x, y, width, height;
    int is_active;
    int is_minimized;
    const uint32_t (*icon)[24];
    WindowRenderFunc render;
    WindowClickFunc on_click;
    WindowKeyFunc on_key;
    void* user_data;
};

void desktop_init(void);
void desktop_update_mouse(MouseState mouse);
void desktop_handle_key(char c);
void desktop_render(void);
void desktop_open_window(int id);

OSState desktop_get_os_state(void);
void desktop_set_os_state(OSState state);

#endif
