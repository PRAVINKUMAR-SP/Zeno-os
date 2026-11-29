#ifndef ZENO_CAMERA_H
#define ZENO_CAMERA_H

#include <stdint.h>

typedef struct {
    int         usb_controller_count;
    int         uvc_camera_detected;
    int         privacy_shutter;
    const char* status_text;
} CameraHardwareState;

void camera_hw_init(void);
const CameraHardwareState* camera_get_state(void);
void camera_set_privacy(int enabled);

#endif
