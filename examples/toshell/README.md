# toshell

The way out for a PicoCalc stuck in a program with no exit. `toshell` does
one thing: it hands straight back to the shell.

## Using it

1. Switch the PicoCalc off and take the Pico 2 W's USB lead to a PC.
2. Hold **BOOTSEL** on the Pico while you plug it in. The **RP2350** drive
   appears.
3. Copy `toshell.uf2` onto that drive.

With the loader installed, a program copied in BOOTSEL goes into the
program slot, not over the loader, so `toshell` takes the stuck program's
place. On the next start it hands over to the shell (`/BOOT2350.UF2` on the
card), and from then on the PicoCalc starts as usual.

It explains itself only when it can't do its job:

- **No loader:** there's no shell to go back to. Install the loader first.
- **No card:** it asks for one, waits, and goes on once the card is in.

It's also handy as a known-good program to keep in `pico2-apps`.

## Building

```
git submodule update --init --recursive
cmake -S . -B build -DPICO_SDK_PATH=/path/to/pico-sdk
cmake --build build          # -> build/toshell.uf2
```

Built on Blair Leduc's
[picocalc-text-starter](https://github.com/BlairLeduc/picocalc-text-starter)
v0.17 and [picocalc-shell](https://github.com/BlairLeduc/picocalc-shell)
v1.3 (`picocalc_shell_exit()`), both submodules pinned to those releases.
