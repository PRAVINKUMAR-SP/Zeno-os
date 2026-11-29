#include "audio.h"
#include "../pci/pci.h"
#include "../timer/pit.h"
#include "../../kernel/drivers/io.h"

static AudioState g_audio;

void audio_init(void) {
    g_audio.hda_found       = 0;
    g_audio.vendor_id       = 0;
    g_audio.device_id       = 0;
    g_audio.controller_name = "PC Speaker Synth (Fallback)";
    g_audio.hda_ver_major   = 0;
    g_audio.hda_ver_minor   = 0;
    g_audio.volume          = 75;
    g_audio.muted           = 0;
    g_audio.speaker_active  = 1;

    /* Ensure PC speaker is muted during early boot */
    uint8_t spk_tmp = inb(0x61) & 0xFC;
    outb(0x61, spk_tmp);

    /* Scan PCI Class 0x04 Subclass 0x03 (Intel HDA) or 0x01 (AC97) */
    const PciDevice* hda = pci_find_class(0x04, 0x03);
    if (!hda) hda = pci_find_class(0x04, 0x01);

    if (hda != 0) {
        g_audio.hda_found       = 1;
        g_audio.vendor_id       = hda->vendor_id;
        g_audio.device_id       = hda->device_id;
        g_audio.controller_name = pci_class_name(hda->class_code, hda->subclass, hda->prog_if);
        pci_enable_bus_master(hda);

        /* If Intel HDA with valid MMIO BAR0, inspect hardware VMAJ/VMIN registers */
        if (hda->subclass == 0x03 && (hda->bar[0] & 0xFFFFFFF0U) != 0) {
            volatile uint8_t* mmio = (volatile uint8_t*)(uint64_t)(hda->bar[0] & 0xFFFFFFF0U);
            g_audio.hda_ver_minor = mmio[0x02];
            g_audio.hda_ver_major = mmio[0x03];
        }
    }
}

const AudioState* audio_get_state(void) {
    return &g_audio;
}

void audio_set_volume(int vol) {
    if (vol < 0) vol = 0;
    if (vol > 100) vol = 100;
    g_audio.volume = vol;
    if (vol == 0) g_audio.muted = 1;
    else if (g_audio.muted && vol > 0) g_audio.muted = 0;
}

int audio_get_volume(void) {
    return g_audio.muted ? 0 : g_audio.volume;
}

void audio_set_muted(int muted) {
    g_audio.muted = muted ? 1 : 0;
}

int audio_is_muted(void) {
    return g_audio.muted;
}

void audio_play_tone(uint32_t freq_hz, uint32_t duration_ms) {
    if (g_audio.muted || g_audio.volume <= 0 || freq_hz < 20 || duration_ms == 0) return;

    /* Check if CPU interrupts are enabled before attempting audio delay */
    uint64_t rflags;
    __asm__ volatile ("pushfq; popq %0" : "=r"(rflags));
    if ((rflags & (1ULL << 9)) == 0) {
        return; /* Skip tone while interrupts are disabled to prevent any boot hang */
    }

    uint32_t div = 1193182U / freq_hz;
    outb(0x43, 0xB6);
    outb(0x42, (uint8_t)(div & 0xFF));
    outb(0x42, (uint8_t)((div >> 8) & 0xFF));

    uint8_t tmp = inb(0x61);
    outb(0x61, tmp | 3);

    pit_sleep_ms(duration_ms);

    tmp = inb(0x61) & 0xFC;
    outb(0x61, tmp);
}

void audio_play_chime(void) {
    if (g_audio.muted || g_audio.volume <= 0) return;
    /* Short dual-note Cyber chime on hardware PIT ch2 PC speaker */
    audio_play_tone(587, 45);
    audio_play_tone(880, 75);
}
