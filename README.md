# SG90 servo sweep (Raspberry Pi Pico SDK)

This C program controls an SG90 using a digital input and USB serial, generating
50 Hz hardware PWM on GPIO 7. GPIO 6 high moves left; low moves right. You can
also send `L` to move left, `R` to move right, `C` to center, or `A` to
automatically alternate left and right every 2 seconds over USB serial. The
endpoint pulses are a conservative 1000 us and 2000 us; adjust them only if the
servo moves safely without straining at either end.

## Wiring

- SG90 orange signal wire -> Pico GPIO 7
- Digital control input -> Pico GPIO 6 (3.3 V = left, GND/low = right)
- SG90 red wire -> external regulated 5 V supply
- SG90 brown wire -> supply ground
- Connect the external supply ground to a Pico GND pin

GPIO 6 has an internal pull-down, so it reads low (and moves right) when left
unconnected. For example, connect a switch between GPIO 6 and 3.3 V to select
left; opening the switch returns it low and selects right. Do not apply 5 V to
GPIO 6.

Do not power the servo from a Pico GPIO or the 3.3 V pin. The servo can draw
more current than the Pico can safely supply. The Pico GPIO signal is 3.3 V;
the SG90 signal input accepts this logic level.

## Build

This project targets the Waveshare RP2040-Zero (`waveshare_rp2040_zero`).
Install the Raspberry Pi Pico SDK and set `PICO_SDK_PATH` to its directory.

```sh
cmake -S . -B build -DPICO_BOARD=waveshare_rp2040_zero
cmake --build build
```

If your board is the Waveshare RP2350-Zero, use
`-DPICO_BOARD=waveshare_rp2350_zero` instead. Flash `build/sg90_servo.uf2`
using the usual BOOTSEL workflow for your board.

## USB serial commands

After flashing, reconnect the board in normal mode (not BOOTSEL). Open the
serial port for the board at 115200 baud, then send `L`, `R`, `C`, or `A`
(Enter after each command is fine). Send `?` to print the full command list.
`A` starts by moving left, then switches direction every 2 seconds. Send `L`,
`R`, or `C` to stop automatic movement. A change on GPIO 6 also stops automatic
movement and selects the direction matching its new level. On Windows, find
the port under **Device Manager > Ports (COM & LPT)**. On Linux, it is typically
`/dev/ttyACM0`; for example:

```sh
screen /dev/ttyACM0 115200
```

The port is USB CDC serial; it is not available while the board is in BOOTSEL
mode.

If the servo hits its mechanical stops, disconnect power and reduce the
endpoint pulse range before trying again. The physical left/right direction
depends on how the servo horn is mounted.
