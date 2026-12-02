/* stackguard: what the Pico SDK's stack guard does on a PicoCalc (Pico 2 W).
 *
 * Built with PICO_USE_STACK_GUARDS=1 the SDK sets the Cortex-M33's MSPLIM to
 * the bottom of core 0's stack, so a push past it is a fault instead of
 * silently writing over the heap and everything below it. Here a small
 * HardFault handler turns that fault into a message, then goes back to the
 * shell. Run it from the shell. */
#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "hardware/exception.h"
#include "drivers/picocalc.h"
#include "drivers/keyboard.h"
#include "picocalc_shell.h"

extern char __StackTop, __StackBottom;
static volatile unsigned deepest;
volatile bool user_interrupt = false;   /* the keyboard driver sets it on Brk */

static unsigned dig(unsigned depth) {
    volatile char buf[256];                 /* 256 bytes of stack per call */
    memset((char *)buf, (int)depth, sizeof buf);
    deepest = depth;
    printf("\r%u calls deep", depth);
    return buf[depth & 255] + dig(depth + 1);
}

/* The fault arrives with the stack pointer at its limit: start the handler
 * on a fresh stack (nothing will return to the old one) and lift the limit. */
static void __attribute__((naked)) overflow_fault(void) {
    __asm volatile (
        "ldr r0, =__StackTop\n"
        "msr msp, r0\n"
        "movs r0, #0\n"
        "msr msplim, r0\n"
        "b overflow_report\n");
}

void __attribute__((used, noreturn)) overflow_report(void) {
    printf("\n\n\033[1;31mSTACK OVERFLOW\033[0m after %u calls.\n"
           "The stack guard stopped it at its limit,\n"
           "before it wrote over anything else.\n\n"
           "Back to the shell in 10 seconds.\n", deepest);
    busy_wait_ms(10000);
    picocalc_shell_exit();
    for (;;) tight_loop_contents();
}

int main(void) {
    picocalc_init();
    exception_set_exclusive_handler(HARDFAULT_EXCEPTION, overflow_fault);
    printf("\033[2Jstackguard\n\n"
           "The stack is %u bytes here (%p to %p).\n"
           "Any key: use it up, 256 bytes a call.\n"
           "Ctrl+Esc: back to the shell.\n\n",
           (unsigned)(&__StackTop - &__StackBottom), (void *)&__StackBottom, (void *)&__StackTop);
    for (;;) {
        if (keyboard_key_available()) {
            char k = keyboard_get_key();
            if ((unsigned char)k == KEY_ESC) picocalc_shell_exit();
            break;
        }
        sleep_ms(10);
    }
    dig(1);
    printf("never reached\n");
}
