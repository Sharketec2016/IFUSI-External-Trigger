# IFUSI-External-Trigger

ESP32 firmware for the **external trigger module** of the IFUSI instrument (SCSU
Astro Lab). The module sends one shared hardware trigger signal to **four Andor iXon
Ultra 888 EMCCD cameras** at once, so all four start their **kinetic series**
acquisition at the same moment.

A host PC controls the module over a USB serial (UART) console. A `trigger` command
sends a single TTL-style pulse on one GPIO line. That line is fanned out to the
external trigger input of every camera, so the four detectors start in lockstep. You
don't have to arm and start each camera separately in software.

The firmware is built with [PlatformIO](https://platformio.org/) on Espressif's
ESP-IDF (`framework = espidf`), targeting the `upesy_wroom` ESP32 board.

---

## How it fits into the acquisition

```
 Host PC ──USB/UART (115200 8N1)──▶ ESP32 trigger module
                                        │
                                   GPIO 26 (CAMERA_TRIGGER_PIN)
                                        │
                 ┌──────────────┬───────┴──────┬──────────────┐
                 ▼              ▼              ▼              ▼
           iXon Ultra 888  iXon Ultra 888  iXon Ultra 888  iXon Ultra 888
             EXT TRIG        EXT TRIG        EXT TRIG        EXT TRIG
```

Typical sequence:

1. In Andor Solis / SDK, set up each of the four cameras for a **Kinetic Series**
   acquisition (exposure, kinetic cycle time, number of frames, EM gain, and so on)
   and set the trigger mode to an **external** mode.
   - **External Start**: the first rising edge starts the whole kinetic series, and
     the camera's internal kinetic cycle timing sets the rest of the frames. One
     `trigger` command then captures the full series on all four cameras. This is
     the intended use of this module.
   - **External**: each rising edge acquires one frame of the series. You need one
     pulse per frame, so you would send `trigger` (or toggle `on`/`off`) once per
     frame.
2. Start (arm) the acquisition on all four cameras. They wait for the trigger.
3. Send `trigger` over the serial console. The module drives GPIO 26
   **low → high → low** (100 ms low, 100 ms high, then back low). The rising edge
   triggers every camera at the same time.

### Electrical notes

- The trigger output is a **3.3 V ESP32 GPIO**, push-pull, with internal pull-up and
  pull-down disabled. Check that a 3.3 V high level meets the iXon's TTL external
  trigger input threshold in your setup.
- One GPIO is driving four camera inputs plus the cable capacitance. If the cameras'
  trigger inputs are low-impedance (for example 50 Ω terminated), or the cable runs
  are long, put a **line driver / fan-out buffer** between GPIO 26 and the four SMA
  or BNC trigger cables. That keeps edges sharp and avoids overloading the pin.
- Keep the four trigger cables about the same length so the trigger edge reaches
  every camera with the same delay.
- Tie the ESP32 ground to the camera trigger ground.

---

## Hardware / pin mapping

Pins are defined in [`lib/IFUSI_GPIO/ifusi_gpio.c`](lib/IFUSI_GPIO/ifusi_gpio.c).

| Signal               | GPIO          | Built in            | Purpose                                                    |
|----------------------|---------------|---------------------|------------------------------------------------------------|
| `CAMERA_TRIGGER_PIN` | `GPIO_NUM_26` | all builds          | Shared external trigger line to the four iXon cameras      |
| `PHASE_LED_PIN`      | `GPIO_NUM_27` | `IFUSI_PHASE_DEBUG` | Periodic reference LED for timing/phase checks             |
| `DEBUG_LED_PIN`      | `GPIO_NUM_2`  | `IFUSI_DEBUG`       | On-board LED heartbeat (shows FreeRTOS is running)         |

All pins are plain outputs: no pull-ups or pull-downs, no interrupts.

---

## Serial control interface

- Port: `UART_NUM_0` (the same USB serial port used for flashing)
- **115200 baud, 8 data bits, no parity, 1 stop bit, no flow control**
- Each command ends with a carriage return (`\r`, the Enter key in most terminals).
  The firmware uses ESP-IDF UART pattern detection on `\r` to find complete lines,
  so a trailing `\n` (as in CRLF) does no harm.

The help menu prints automatically at boot.

| Command                  | Effect                                                                                     |
|--------------------------|--------------------------------------------------------------------------------------------|
| `trigger`                | Sends one trigger pulse to all cameras: low (100 ms) → high (100 ms) → low                 |
| `on` / `ON`              | Drives the trigger line **high** and holds it there                                        |
| `off` / `OFF`            | Drives the trigger line **low** and holds it there                                         |
| `<number>` (e.g. `250`)  | Sets the phase-LED toggle interval (`blink_modulus`) in ms (only used in `PhaseDebug` builds) |
| `curr_rate`              | Prints the current `blink_modulus` value                                                   |
| `help`                   | Prints the help menu                                                                       |

How commands are parsed (in
[`lib/IFUSI_UART/ifusi_commands.c`](lib/IFUSI_UART/ifusi_commands.c),
`process_serial_line()`):

- Matching is by **substring** (`strstr`), checked in this order: `retry esp_now`,
  `curr_rate`, `help`, `ON`/`on`, `OFF`/`off`, `trigger`. Anything else goes to the
  numeric parser. Because of this, any line that *contains* `on` (for example
  `button`) counts as the `on` command. Send short, exact commands.
- In the numeric parser, the value is read with `strtof` and then truncated to a
  `uint16_t`, so `50.5` becomes `50`. Range is not checked. The help menu says
  1–1000 ms, but the code does not enforce it. A value of `0` stops the phase LED.
- `on` / `off` are useful for checking continuity of the trigger wiring, or for
  sending manual edges when the cameras are in the per-frame **External** trigger
  mode.

Example session:

```
help
trigger          <- all four cameras start their kinetic series
```

---

## Build configurations

Defined in [`platformio.ini`](platformio.ini). Compile-time macros choose which
features are built in. The `IFUSI_WIRELESS` library is excluded (`lib_ignore`) from
the normal builds, so you have to pick a wireless environment on purpose.

| Environment          | `build_type` | Macro                 | What you get                                                        |
|----------------------|--------------|-----------------------|---------------------------------------------------------------------|
| `Debug` *(default)*  | debug        | `IFUSI_DEBUG`         | Trigger control + verbose logs + on-board heartbeat LED (GPIO 2)    |
| `PhaseDebug`         | debug        | `IFUSI_PHASE_DEBUG`   | Trigger control + 1 kHz timer driving the phase reference LED (GPIO 27) |
| `Release`            | release      | *(none)*              | Trigger control only (the configuration for normal lab use)         |
| `WirelessRelease`    | release      | `IFUSI_WIRELESS`      | Trigger control + legacy ESP-NOW module (see below)                 |
| `WirelessDebug`      | debug        | `IFUSI_WIRELESS`      | Same as above, debug build                                          |

Matching ESP-IDF configs are kept as `sdkconfig.<Environment>` files.

### Build, flash, monitor

```sh
pio run -e Release                 # build
pio run -e Release -t upload       # flash
pio device monitor -b 115200       # open the serial console
```

`upload_port` and `monitor_port` in `platformio.ini` are set to `/dev/ttyUSB*`
(Linux). On Windows, change them to your COM port (for example `COM3`), or pass
`--upload-port` / `--port` on the command line.

---

## Phase reference LED (`PhaseDebug`)

[`lib/IFUSI_TIMER/ifusi_timer.c`](lib/IFUSI_TIMER/ifusi_timer.c) starts a periodic
`esp_timer` with a 1 ms period (1 kHz). The callback runs in IRAM and counts ticks.
Every `blink_modulus` ticks (default **500**), it toggles `PHASE_LED_PIN`. The LED
therefore changes state every `blink_modulus` ms, for a full on+off period of
`2 × blink_modulus` ms (1 Hz by default).

Point the cameras at this LED to get a known timing reference in the captured
frames, for example to check frame timing or the phase alignment between the four
cameras. You can change the interval at any time by sending a number over the
serial console. The new value takes effect from the next timer tick.

---

## Wireless module (`IFUSI_WIRELESS`, legacy)

[`lib/IFUSI_WIRELESS/`](lib/IFUSI_WIRELESS/) has an older ESP-NOW peer-to-peer link
between two ESP32 boards. It is **not part of normal builds** and is kept only as a
starting point. It needs work before anyone relies on it.

What it currently does:

- At boot, it initializes NVS, Wi-Fi (station mode) and ESP-NOW. It then compares the
  board's own MAC address against two hardcoded addresses, `COMPUTER_ESP32` and
  `CAMERA_LED_BLINK_ESP32`, and registers the other board as its unencrypted peer.
  Update these addresses to match your boards.
- When it receives a 2-byte `data_packet_t { uint16_t period }`, it logs the value.
  If the build also defines `IFUSI_PHASE_DEBUG`, it writes the value into
  `blink_modulus`. No current environment defines both macros.
- `retry esp_now` re-runs peer registration (useful if the peer powered up later).

Limitations: the transmit function (`transmit_esp_now_data`) exists, but nothing
calls it, so no data is sent today.

---

## Source layout

```
src/
  main.c               setup(): GPIO, optional timer / wireless, UART, help menu;
                       app_main(): starts the FreeRTOS tasks
  app_tasks.c/.h       uart_event_task (serial command loop), debugLedTask (IFUSI_DEBUG)
include/
  main.h               Top-level includes, chosen by build macros

lib/
  IFUSI_GPIO/          Pin definitions and helpers (trigger high/low, phase LED, debug LED)
  IFUSI_UART/
    ifusi_uart.c/.h    UART driver setup, '\r' pattern detection, line reader
    ifusi_commands.c/.h Command dispatch, trigger pulse, help/error text
  IFUSI_TIMER/         1 kHz esp_timer for the phase reference LED
  IFUSI_WIRELESS/      Legacy ESP-NOW peer link (opt-in builds only)
  IFUSI_ERROR/         Shared logging/error includes (esp_log.h, esp_err.h)

platformio.ini         Build environments
sdkconfig.*            Per-environment ESP-IDF configuration
```

At runtime, `uart_event_task` blocks on the UART event queue and handles one command
per received line. `debugLedTask` toggles the on-board LED once per second in
`Debug` builds. `app_main()` otherwise just idles.

---

## Getting started

1. Install [PlatformIO](https://platformio.org/install) (CLI or the VS Code extension).
2. Connect the ESP32 over USB. Set `upload_port` / `monitor_port` if you are not on
   Linux.
3. Flash the `Release` build: `pio run -e Release -t upload`.
4. Wire GPIO 26 (through a buffer if needed) and GND to the external trigger inputs
   of the four iXon Ultra 888 cameras.
5. Open a serial terminal at 115200 8N1 (`pio device monitor -b 115200`, PuTTY,
   minicom, …) and check that the help menu appears.
6. In Andor Solis or SDK, set up the kinetic series on all four cameras with
   **External Start** triggering and arm them.
7. Send `trigger`. All four cameras start acquiring together.
