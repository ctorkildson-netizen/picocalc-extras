/* toshell: straight back to the shell. For a PicoCalc stuck in a program
 * with no way out: copy toshell.uf2 onto the RP2350 drive in BOOTSEL, as
 * you would the loader. With the loader installed it lands in the program
 * slot, in place of the stuck program, and on the next start hands over
 * to the shell. It explains itself only when it can't: no loader, or no
 * card to load the shell from. */
#include <stdio.h>
#include "pico/stdlib.h"
#include "drivers/picocalc.h"
#include "picocalc_shell.h"

volatile bool user_interrupt = false;   /* the keyboard driver sets it on Brk */

int main(void) {
    picocalc_shell_exit();              /* the usual case: no return */

    picocalc_init();
    printf("\033[2Jtoshell\n\n");
    if (!picocalc_shell_loader_present()) {
        printf("The loader isn't installed, so there's\n"
               "no shell to go back to.\n\n"
               "Install the loader first: copy it onto\n"
               "the RP2350 drive in BOOTSEL, then copy\n"
               "the shell to the card as BOOT2350.UF2.\n");
        for (;;) tight_loop_contents();
    }
    printf("Put the SD card in. The shell is on it.\n");
    while (!picocalc_shell_card_present()) sleep_ms(250);
    printf("Card found. Starting the shell...\n");
    sleep_ms(500);
    picocalc_shell_exit();
    for (;;) tight_loop_contents();
}
