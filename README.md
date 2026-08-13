# LEDBlink__IFUSI — External Camera Trigger

Firmware for an ESP32 that generates a **camera trigger pulse** and a synchronized
**phase-reference LED** for lab testing at the SCSU Astro Lab (IFUSI project). It is
controlled over a UART serial console and can optionally synchronize a second ESP32
over ESP-NOW so that a remote "phase LED" board tracks the timing of the "trigger"
board without any wired connection between them.

Built with [PlatformIO](https://platformio.org/) on top of Espressif's ESP-IDF
(`framework = espidf`), targeting the `upesy_wroom` ESP32 dev board.

## What it does

At its core, the firmware drives a single GPIO pin (`CAMERA_TRIGGER_PIN`) that is
wired out to external camera hardware as a trigger signal. That pin can be:

- Pulsed once, on demand, from a UART command (`trigger`) — pulls the line low,
  waits 100 ms, drives it high, waits 100 ms, then drives it low again.
- Held high or low indefinitely (`ON` / `OFF`) for manual control or continuity
  testing of the trigger circuit.

Alongside the trigger line, a second GPIO (`PHASE_LED_PIN`, only compiled in for the
`PhaseDebug` build) is toggled by a 1 kHz hardware timer at a configurable interval
(`blink_modulus`, default 500 ms). This produces a periodic reference blink that can
be used to correlate captured frames with a known phase/timing signal during camera
characterization.

An optional wireless build (`ReleaseWireless`) lets one ESP32 broadcast its current
blink interval to a second ESP32 over ESP-NOW, so a remote phase LED can be kept in
sync with the trigger board without a wired link between the two boards.

## Hardware / pin mapping

| Signal              | GPIO            | Direction | Build            | Purpose                                                        |
|---------------------|-----------------|-----------|------------------|------------------------------------------------------------------|
| `CAMERA_TRIGGER_PIN`| `GPIO_NUM_26`   | Output    | all              | Drives the external camera trigger line                        |
| `PHASE_LED_PIN`     | `GPIO_NUM_27`   | Output    | `IFUSI_PHASE_DEBUG` | Periodic blink used as a phase/timing reference LED          |
| `DEBUG_LED_PIN`     | `GPIO_NUM_2`    | Output    | `IFUSI_DEBUG`    | Toggled at 2 Hz by `debugLedTask` — heartbeat that RTOS is alive |

All pins are configured with pull-up/pull-down disabled and interrupts disabled
(`gpio_config_t` in `lib/IFUSI_GPIO/ifusi_gpio.c`).

## Build configurations

The project defines four PlatformIO environments in `platformio.ini`, selected via
compile-time macros that gate which modules are compiled in:

| Environment       | `build_type` | Macro defined        | Enables                                                        |
|--------------------|--------------|-----------------------|-----------------------------------------------------------------|
| `Debug` *(default)*| debug        | `IFUSI_DEBUG`         | Verbose logging (`ESP_LOGD`/`ESP_LOGW`) + 2 Hz debug LED task    |
| `PhaseDebug`        | debug        | `IFUSI_PHASE_DEBUG`   | Phase-reference LED + esp_timer-driven blink loop                |
| `Release`           | release      | *(none)*               | Trigger-only build with no debug LED, phase LED, or wireless     |
| `ReleaseWireless`   | release      | `IFUSI_WIRELESS`      | ESP-NOW peer sync between a trigger board and a phase-LED board  |

Build/flash a given environment with PlatformIO:

```sh
pio run -e Debug            # or PhaseDebug / Release / ReleaseWireless
pio run -e Debug -t upload
pio device monitor -b 115200
```

`upload_port` / `monitor_port` are wildcarded to `/dev/ttyUSB*` in `platformio.ini`.

## Serial (UART) control interface

Control happens over `UART_NUM_0` at **115200 baud, 8N1**, the same port used for
flashing/monitoring. Commands are plain-text lines terminated with `\r`
(carriage return) — the firmware uses ESP-IDF's UART pattern-detection interrupt to
look for `\r` specifically, so line endings from both Windows (`\r\n`) and Linux
(`\n`, if your terminal sends `\r` on Enter) terminals are handled the same way.
Each complete line is handed to `process_serial_line()` in
`lib/IFUSI_UART/ifusi_commands.c`, which dispatches on substring matches:

| Command                     | Effect                                                                 |
|------------------------------|-------------------------------------------------------------------------|
| `<number>` (e.g. `50.5`)     | Sets the phase LED blink interval (`blink_modulus`) in ms, via `strtof` |
| `on` / `ON`                  | Drives the camera trigger pin high and holds it                        |
| `off` / `OFF`                | Drives the camera trigger pin low and holds it                         |
| `trigger`                    | Pulses the trigger pin low→high→low (100 ms / 100 ms)                  |
| `curr_rate`                  | Prints the current blink rate back over UART                           |
| `retry esp_now`              | Re-runs MAC-address peer discovery/registration (wireless builds only) |
| `help`                       | Prints the help menu (also printed automatically at boot)              |
| anything unrecognized        | Falls through to the numeric parser; prints a UART error if no number is found |

Command matching is a set of `strstr()` checks evaluated in the order above, so a
line only needs to *contain* the keyword (e.g. `set trigger` or `TRIGGER now` would
both fire the `trigger` command). Note `on`/`off` are checked before `trigger`, and
`ON`/`OFF` will also match inside longer strings — send short, literal commands to
avoid surprises.

The help menu (also shown at every boot) documents an ON-time range of 1–1000 ms for
the blink interval, though this is not currently clamped in code — values are taken
as entered.

## Phase-reference LED timing

When built with `IFUSI_PHASE_DEBUG`, `configure_ifusi_timer()`
(`lib/IFUSI_TIMER/ifusi_timer.c`) starts a periodic `esp_timer` running at 1 kHz
(1 ms tick). Every tick increments a free-running counter; whenever that counter is
an exact multiple of `blink_modulus` (default 500), `PHASE_LED_PIN` is toggled. This
callback runs in IRAM (`IRAM_ATTR`) for consistent timing. `blink_modulus` can be
changed live at any time via the UART numeric command, or remotely over ESP-NOW (see
below) — the running timer picks up the new interval on the next tick without needing
a restart.

## Wireless synchronization (ESP-NOW)

The `ReleaseWireless` build (`lib/IFUSI_WIRELESS/ifusi_wireless.c`) lets two ESP32
boards keep their blink timing in sync without a wired connection, using
[ESP-NOW](https://www.espressif.com/en/solutions/low-power-solutions/esp-now)
peer-to-peer Wi-Fi packets:

1. On boot, each board reads its own Wi-Fi station MAC address and compares it
   against two hardcoded addresses — `COMPUTER_ESP32` and `CAMERA_LED_BLINK_ESP32`
   (`lib/IFUSI_WIRELESS/ifusi_wireless.c`) — to determine its role and register the
   other board as its ESP-NOW peer. Boards with an unrecognized MAC log a warning and
   register no peer.
2. Whenever a value lands in `message_queue` (a `QueueHandle_t` sized for 10
   `uint16_t` entries), the `sendButtonPress` task transmits it to the peer as a
   `data_packet_t { uint16_t period }` via `transmit_esp_now_data()`.
3. On receipt, `on_data_recv()` writes the received period straight into
   `blink_modulus`, updating the remote board's phase LED timing in real time —
   this path is only active in `IFUSI_PHASE_DEBUG` builds.
4. Peer registration can be re-run at any time over UART with `retry esp_now`,
   useful if the peer wasn't powered on yet at boot.

> **Note:** `message_queue` is created at boot in every build, but nothing in the
> current firmware pushes to it (`xQueueSend` is not called anywhere) — it's wired
> up for a future input source (e.g. a physical button) that triggers an outbound
> ESP-NOW update. Today, changing `blink_modulus` via the UART `curr_rate`/numeric
> commands only affects the *local* board's blink timing; it is not automatically
> broadcast to the peer.

The two board MAC addresses are hardcoded in `ifusi_wireless.c` and will need to be
updated to match your physical boards:

```c
uint8_t CAMERA_LED_BLINK_ESP32[] = {0xE4, 0x65, 0xB8, 0x82, 0x57, 0x9C};
uint8_t COMPUTER_ESP32[]         = {0xE4, 0x65, 0xB8, 0x83, 0xC8, 0x44};
```

ESP-NOW is configured with encryption disabled and a single peer per board.

## Firmware architecture

```
src/main.c                      RTOS task setup (app_main), debug LED task,
                                 ESP-NOW button-press forwarding task
include/main.h                  Top-level includes, message queue sizing

lib/IFUSI_GPIO/                 Pin definitions and gpio_config_t setup for
                                 trigger, phase LED, and debug LED pins
lib/IFUSI_TIMER/                1 kHz esp_timer driving the phase LED blink
lib/IFUSI_UART/
    ifusi_uart.c/.h              UART driver init, pattern (\r) detection,
                                 event task that reads full lines
    ifusi_commands.c/.h          Command parsing/dispatch, camera trigger
                                 control, help menu, error messages
lib/IFUSI_WIRELESS/             ESP-NOW init, peer discovery by MAC address,
                                 packet send/receive for remote blink sync
lib/IFUSI_ERROR/                Shared error/log includes (currently just
                                 pulls in esp_log.h / esp_err.h for other modules)
```

Everything is driven by two always-on FreeRTOS tasks (`uart_event_task`, plus
`debugLedTask` and/or `sendButtonPress` depending on build flags); `app_main()`
otherwise just yields in an idle loop.

## Getting started

1. Install [PlatformIO](https://platformio.org/install) (CLI or VS Code extension).
2. Connect the ESP32 dev board over USB.
3. Build and flash the environment you need:
   ```sh
   pio run -e Debug -t upload
   ```
4. Open a serial monitor at 115200 baud (`pio device monitor -b 115200`, or any
   terminal emulator such as PuTTY/minicom) and send commands terminated with
   Enter/CR. The help menu prints automatically on boot.
5. For `ReleaseWireless`, flash both boards, update the hardcoded MAC addresses in
   `ifusi_wireless.c` to match your hardware, and rebuild.
