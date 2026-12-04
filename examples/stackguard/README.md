# stackguard

What happens when a PicoCalc program runs out of stack, and how to make it
say so. By default nothing watches the stack: it grows down past its 4 KB,
over the heap and everything else, and the program dies however the damage
falls out, usually as a black screen. (The forum thread that started this:
[Using malloc properly](https://forum.clockworkpi.com/t/using-malloc-properly/24063).)

Two build settings and a fault handler change that:

```cmake
target_compile_definitions(yourprog PRIVATE PICO_USE_STACK_GUARDS=1 PICO_STACK_SIZE=0x1000)
target_link_libraries(yourprog ... hardware_exception)
```

- `PICO_USE_STACK_GUARDS=1` makes the SDK set the Cortex-M33's stack limit
  register (MSPLIM) to the bottom of core 0's stack, so the first push past
  it is a fault, before anything else is overwritten.
- `PICO_STACK_SIZE=0x1000` puts that limit at the bottom of the 4 KB the
  stack really has (SCRATCH_Y). The SDK's default is 2 KB, so with the guard
  on and no size given, the stack is halved.

On its own the fault only freezes the PicoCalc. [`main.c`](main.c) adds a
HardFault handler that starts on a fresh stack (the fault arrives with the
stack pointer at its limit), lifts the limit, prints **STACK OVERFLOW** and
goes back to the shell.

## Running it

Copy `stackguard.uf2` to the card's `pico2-apps` folder and run it from the
shell. It shows the stack's size and place, then any key spends it 256 bytes
a call, printing each call; Esc (or Ctrl+Esc) goes back without running it.

On a PicoCalc it stops at **7 calls deep**, not the 15 that 4 KB / 256 bytes
suggests: `printf()` needs over a kilobyte of stack while it runs. Library
calls spend stack you never see in your own code.

PicoCalcEmu models MSPLIM from version 1.5.20 (and 2.11.0 in its PRO line,
with the Pico Plus 2 W too) and stops at 7 calls there as well;
before that (1.5.6, say) the program ran through all of RAM in the emulator.
