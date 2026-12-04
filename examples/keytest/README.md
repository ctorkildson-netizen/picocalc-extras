# keytest

Every key event exactly as it arrives, from the PicoCalc's own keyboard
(**PC**) and a paired Bluetooth keyboard (**BT**), side by side: press, hold
or release, the code, and its name. For settling what a keyboard really
sends, rather than what you think it sends.

```
PC press   0xA2 Shift L
PC press   0x41 'A'
BT press   0x41 'A'
```

## Using it

Copy `keytest.uf2` to the card's `pico2-apps` folder and run it from the
shell. Press **Esc twice** in a row to go back.

For the BT lines, pair the keyboard first with `btpair`
([`bluetooth/`](../../bluetooth/)). Without one, keytest shows the
PicoCalc's keyboard only.

The Bluetooth keys come through [`btkbd`](../../bluetooth/) with merging
off (`btkbd_merge(false)`), so the two keyboards stay apart; in a program
of your own they normally arrive together, through `sb_read_keyboard()`.

## Building

```
git submodule update --init --recursive
cmake -S . -B build -DPICO_SDK_PATH=/path/to/pico-sdk
cmake --build build          # -> build/keytest.uf2
```

Needs a Pico 2 W. Built on Blair Leduc's
[picocalc-text-starter](https://github.com/BlairLeduc/picocalc-text-starter)
v0.17 and [picocalc-shell](https://github.com/BlairLeduc/picocalc-shell)
v1.3, both submodules pinned to those releases.
