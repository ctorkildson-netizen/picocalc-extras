/* keytest: shows each key event exactly as it arrives -- press, hold or
 * release, and the code -- from the PicoCalc's own keyboard (PC) and a paired
 * Bluetooth keyboard (BT), side by side. For settling what a keyboard
 * really sends. Run it from the shell; Esc twice in a row goes back. */
#include <stdio.h>
#include "pico/stdlib.h"
#include "drivers/picocalc.h"
#include "drivers/keyboard.h"
#include "drivers/southbridge.h"
#include "picocalc_shell.h"
#include "btkbd.h"

volatile bool user_interrupt = false;

static const char *name(uint8_t c) {
    static char b[8];
    switch (c) {
    case KEY_MOD_ALT: return "Alt";   case KEY_MOD_SHL: return "Shift L";
    case KEY_MOD_SHR: return "Shift R"; case KEY_MOD_SYM: return "Sym";
    case KEY_MOD_CTRL: return "Ctrl"; case KEY_ESC: return "Esc";
    case KEY_ENTER: return "Enter";   case KEY_BACKSPACE: return "Backspace";
    case KEY_CAPS_LOCK: return "Caps Lock";
    case KEY_UP: return "Up"; case KEY_DOWN: return "Down";
    case KEY_LEFT: return "Left"; case KEY_RIGHT: return "Right";
    }
    if (c >= 0x20 && c < 0x7F) { snprintf(b, sizeof b, "'%c'", c); return b; }
    return "";
}

static int escs;
static void show(const char *who, uint16_t e) {
    uint8_t st = e >> 8, c = e & 0xFF;
    static const char *what[] = { "?", "press  ", "hold   ", "release" };
    printf("%s %s 0x%02X %s\n", who, st <= 3 ? what[st] : "?", c, name(c));
    if (st == KEY_STATE_PRESSED) escs = c == KEY_ESC ? escs + 1 : 0;
}

int main(void) {
    picocalc_init();
    btkbd_init();
    btkbd_merge(false);     /* keep the Bluetooth keyboard's keys apart */
    printf("\033[2Jkeytest: every key event as it comes\n"
           "PC = the PicoCalc's keyboard, BT = Bluetooth\n"
           "Esc twice: back to the shell\n\n");
    for (;;) {
        uint16_t e;
        while ((e = sb_read_keyboard()) >> 8) show("PC", e);
        while ((e = btkbd_read()) >> 8) show("BT", e);
        if (escs >= 2) { picocalc_shell_exit(); escs = 0; }
        sleep_ms(10);
    }
}
