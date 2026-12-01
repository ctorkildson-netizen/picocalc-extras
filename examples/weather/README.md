# weather

The weather now and for the next three days, anywhere, on a PicoCalc with a
Pico 2 W. It's the worked example of [http/](../../http/), and of how a
program takes the PicoCalc shell's arguments (shell 1.3 or later).

```
/home> weather                 home, from /weather/weather.cfg
/home> weather paris           anywhere else, by name...
/home> weather 95814           ...or by postcode
/home> weather -m san diego    -m for metric
```

`/weather/weather.cfg` on the card holds home and your units:

```
place = Sacramento
units = imperial        # or metric
```

Wi-Fi comes from `/ntp/ntp.cfg`, as for everything in [net/](../../net/).
Esc quits, back to the shell.

The forecast is from [Open-Meteo](https://open-meteo.com/): free, no key
needed, over plain HTTP. Its place search takes names and postcodes; when a
name is ambiguous it takes the best-known match (`weather portland` is
Oregon's), so add a region if you need another (`weather portland maine`).

## Arguments, step by step

A program says it takes arguments with one line beside `main`:

```c
PICOCALC_SHELL_TAKES_ARGS("weather");
```

The shell then writes `/.shell/args` before starting it. The program reads
it, deletes it, and splits it with `picocalc_shell_args_parse()` from the
shell's `picocalc_shell.h`. `read_args()` in [main.c](main.c) is the whole of
it: `-m` (or `/M` in the shell's DOS flavour) is an option, and the other
words are the place. Started from the loader's menu instead, there is no
file, and the program uses its settings.

## Building

```
git submodule update --init --recursive
cmake -S . -B build -DPICO_SDK_PATH=/path/to/pico-sdk
cmake --build build          ->  build/weather.uf2
```

Copy `weather.uf2` to `/pico2-apps/` on the card. Its submodules are Blair
Leduc's picocalc-text-starter (v0.17) and picocalc-shell (v1.3), and
Serge Zaitsev's [jsmn](https://github.com/zserge/jsmn) (v1.1.0, MIT) for
the JSON.
