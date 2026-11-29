#include "camera.h"
#include "../pci/pci.h"

static CameraHardwareState g_cam;

void camera_hw_init(void) {
    g_cam.usb_controller_count = 0;
    g_cam.uvc_camera_detected  = 0;
    g_cam.privacy_shutter      = 0;

    int count = pci_get_device_count();
    for (int i = 0; i < count; i++) {
        const PciDevice* p = pci_get_device(i);
        if (p && p->class_code == 0x0C && p->subclass == 0x03) {
            g_cam.usb_controller_count++;
        }
    }

    g_cam.status_text = g_cam.usb_controller_count > 0
        ? "USB Host detected; no UVC camera attached/active."
        : "No USB host controller / UVC camera detected.";
}

const CameraHardwareState* camera_get_state(void) {
    return &g_cam;
}

void camera_set_privacy(int enabled) {
    g_cam.privacy_shutter = enabled ? 1 : 0;
}
