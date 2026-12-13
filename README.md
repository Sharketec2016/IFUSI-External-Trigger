# IFUSI-External-Trigger

ESP32 firmware for the **external trigger module** of the IFUSI instrument (SCSU
Astro Lab). The module sends one hardware trigger pulse to **four Andor iXon Ultra
888 EMCCD cameras** at the same time, so all four start their **kinetic series**
acquisition together.

The main program that controls the cameras for the IFUSI experiment is
[**IFUSI-Camera-Control**](https://github.com/Sharketec2016/IFUSI-Camera-Control).
This repository holds only the trigger module firmware, which makes sure all four
cameras start at the same instant.

You control the module from a host PC over a USB serial console. Typing `trigger`
makes the ESP32 pulse a single GPIO line. An **SN74LV125AN quad buffer** splits that
line into four separate trigger signals, one per camera, so the four detectors start
in lockstep.

The module can run in two ways:

- **Wired (single board):** the ESP32 is connected to the PC by USB and drives the
  buffer directly.
- **Wireless (two boards):** a *computer* board on the PC's USB port forwards the
  `trigger` command over ESP-NOW to a *trigger* board next to the cameras. Only the
  trigger board is wired to the cameras.

Built with [PlatformIO](https://platformio.org/) on ESP-IDF (`framework = espidf`)
for the `upesy_wroom` ESP32 board.

---

## How it works

```
Wired:
                                             SN74LV125AN
  Host PC ──USB serial──▶ ESP32 ──GPIO 26──▶ ┌─────────┐ ──1Y──▶ BNC ──▶ iXon #1  EXT TRIG
                                             │  quad   │ ──2Y──▶ BNC ──▶ iXon #2  EXT TRIG
                                             │ buffer  │ ──3Y──▶ BNC ──▶ iXon #3  EXT TRIG
                                             └─────────┘ ──4Y──▶ BNC ──▶ iXon #4  EXT TRIG

Wireless:
  Host PC ──USB serial──▶ ESP32 (COMPUTER) ~~ESP-NOW~~▶ ESP32 (TRIGGER) ──GPIO 26──▶ SN74LV125AN ──▶ 4 × iXon EXT TRIG
```

A trigger is one pulse on GPIO 26: **low 100 ms → high 100 ms → low**. The cameras
start on the rising edge.

### Camera setup (Andor Solis / SDK)

1. Set up each camera for a **Kinetic Series** acquisition: exposure, kinetic cycle
   time, number of frames, EM gain, and so on.
2. Set the trigger mode to **External Start**. The first rising edge starts the
   whole series, and each camera's own kinetic cycle time spaces out the remaining
   frames. One `trigger` command then captures the full series on all four cameras.
   - In **External** mode, each rising edge takes only one frame. You would need one
     `trigger` (or an `on`/`off` pair) per frame.
3. Start (arm) the acquisition on all four cameras, then send `trigger`.

### Trigger distribution hardware

GPIO 26 doesn't drive the cameras directly. It feeds a Texas Instruments
**SN74LV125AN**, a quad non-inverting buffer: four independent 1-bit buffers in one
DIP-14 package.

- All four buffer inputs are tied to GPIO 26. Each buffer output drives the trigger
  input of one camera.
- Each camera gets its own driven copy of the trigger edge. The ESP32 pin only has
  to drive the buffer inputs, not four cables and four camera inputs, so the edges
  stay clean and simultaneous.
- The buffer outputs run over **Dupont jumper wires to a BNC harness**, which
  connects to the external trigger (EXT TRIG) input of each iXon Ultra 888.
- The buffer is non-inverting, so the cameras see the same low → high → low pulse
  that the ESP32 produces.
- The ESP32, the buffer and the camera trigger inputs share a common ground.

> **Wiring details** for the quad buffer (supply voltage, output-enable pins, pinout
> and harness) will be added later.

---

## Pin mapping

Defined in [`lib/IFUSI_GPIO/ifusi_gpio.c`](lib/IFUSI_GPIO/ifusi_gpio.c).

| Signal               | GPIO | Direction        | Built in            | Purpose                                     |
|----------------------|------|------------------|---------------------|---------------------------------------------|
| `CAMERA_TRIGGER_PIN` | 26   | Output           | all builds          | Trigger line into the SN74LV125AN buffer    |
| `ROLE_SELECT_PIN`    | 4    | Input, pull-up   | `IFUSI_WIRELESS`    | Picks the wireless role (see below)         |
| `PHASE_LED_PIN`      | 27   | Output           | `IFUSI_PHASE_DEBUG` | Timing reference LED                        |
| `DEBUG_LED_PIN`      | 2    | Output           | `IFUSI_DEBUG`       | On-board heartbeat LED (blinks once per second) |

---

## Serial commands

The console runs on the USB serial port (`UART_NUM_0`) at **115200 baud, 8N1**.
End each command with Enter (carriage return, `\r`). The help menu prints at boot.

| Command               | Effect                                                                 |
|-----------------------|------------------------------------------------------------------------|
| `trigger`             | Sends one trigger pulse. On a wireless COMPUTER board, it sends the trigger to the TRIGGER board instead |
| `on` / `ON`           | Holds the trigger line high                                            |
| `off` / `OFF`         | Holds the trigger line low                                             |
| `<number>`, e.g. `250`| Sets the phase LED interval in ms (only has an effect in `PhaseDebug`) |
| `curr_rate`           | Prints the current phase LED interval                                  |
| `help`                | Shows the help menu                                                    |

Things to know about the parser:

- **Commands match on substrings.** They are checked in this order: `curr_rate`,
  `help`, `on`, `off`, `trigger`, then number. So any line that *contains* `on` (for
  example `button`) counts as `on`. Send the commands exactly as written.
- `on`, `off` and numbers always act on the board you typed them into. In wireless
  mode they are **not** forwarded to the TRIGGER board.
- Numbers are cut down to whole numbers (`50.5` becomes `50`) and are not range
  checked. `0` stops the phase LED.

---

## Build environments

Defined in [`platformio.ini`](platformio.ini). Each environment has a matching
`sdkconfig.<Environment>` file.

| Environment         | Flags               | Use                                                          |
|---------------------|---------------------|--------------------------------------------------------------|
| `Release`           | none                | **Normal lab use**, wired, trigger control only              |
| `Debug` *(default)* | `IFUSI_DEBUG`       | Wired, plus extra logging and the heartbeat LED              |
| `PhaseDebug`        | `IFUSI_PHASE_DEBUG` | Wired, plus the phase reference LED                          |
| `WirelessRelease`   | `IFUSI_WIRELESS`    | Wireless COMPUTER/TRIGGER pair                               |
| `WirelessDebug`     | `IFUSI_WIRELESS`    | Same, debug build with the exception decoder in the monitor  |

The wired environments exclude the `IFUSI_WIRELESS` library (`lib_ignore`), so the
radio is never built into them.

```sh
pio run -e Release              # build
pio run -e Release -t upload    # flash
pio device monitor -b 115200    # serial console
```

`upload_port` / `monitor_port` are commented out, so PlatformIO auto-detects the
board. Uncomment and set them (for example `COM3` or `/dev/ttyUSB0`) if more than one
board is connected.

---

## Wireless mode (`WirelessRelease` / `WirelessDebug`)

Flash the **same** firmware to both boards. **GPIO 4 at boot** decides each board's
role:

| GPIO 4 at boot                   | Role         | Connect it to                                   |
|----------------------------------|--------------|-------------------------------------------------|
| Left open (internal pull-up)     | **COMPUTER** | The host PC over USB. You type commands here    |
| Tied to GND                      | **TRIGGER**  | The SN74LV125AN buffer and the cameras (GPIO 26 and GND) |

How the boards pair (no MAC addresses need to be set up):

1. The COMPUTER board broadcasts a short ESP-NOW message once per second.
2. The TRIGGER board adds the sender as a peer and sends the message back.
3. The COMPUTER board adds the TRIGGER board as its peer and stops broadcasting.

After pairing, typing `trigger` on the COMPUTER board sends a trigger message
(opcode `0x10`) to the TRIGGER board, which fires the camera pulse. The TRIGGER board
replies with an echo of each message it receives. The send result (`Success` /
`Fail`) is printed in the COMPUTER board's log.

Power-up order doesn't matter, because the COMPUTER board keeps broadcasting until a
TRIGGER board answers. The radio link adds a few milliseconds of delay before the
pulse. It doesn't affect how well the four cameras are synchronized with each other,
because they all share the one wire from the TRIGGER board.

---

## Phase reference LED (`PhaseDebug`)

A 1 kHz `esp_timer` ([`lib/IFUSI_TIMER/ifusi_timer.c`](lib/IFUSI_TIMER/ifusi_timer.c))
toggles GPIO 27 every `blink_modulus` ms (default 500). That gives a full blink period
of `2 × blink_modulus` ms, so 1 Hz by default. Pointing the cameras at this LED puts a
known timing reference in the frames. Change the interval live by typing a number.

---

## Firmware structure

```
src/main.c              setup(): GPIO → (phase timer) → (wireless) → UART → RTOS tasks
include/main.h          Top-level includes

lib/
  IFUSI_TASKS/          All FreeRTOS tasks, and request_camera_trigger()
  IFUSI_UART/           UART driver, line reader ('\r' pattern detection), command parser, help text
  IFUSI_COMMANDS/       Trigger on/off and phase-interval setters
  IFUSI_GPIO/           Pin definitions and pin helpers
  IFUSI_TIMER/          1 kHz timer for the phase LED
  IFUSI_WIRELESS/       ESP-NOW setup, role selection, pairing, trigger forwarding
  IFUSI_ERROR/          Shared logging / error includes
```

### RTOS tasks

| Task                  | Priority | Built in          | Job                                                    |
|-----------------------|----------|-------------------|--------------------------------------------------------|
| `Camera Trigger Task` | idle + 3 | all               | Waits for a request, then sends the 100 ms / 100 ms pulse |
| `UART TASK`           | idle + 2 | all               | Reads serial lines and runs commands                   |
| `Broadcast Task`      | idle + 1 | wireless COMPUTER | Broadcasts once per second until paired, then exits    |
| `Debug LED`           | idle + 1 | `IFUSI_DEBUG`     | Heartbeat LED                                          |

Anything can start a pulse by calling `request_camera_trigger()`, whether it's the
UART command or a received ESP-NOW message. That call just sends a FreeRTOS task
notification to the trigger task, so neither the UART task nor the Wi-Fi callback
waits for the pulse to finish. A request that arrives **while a pulse is already
running is ignored**, so a burst of commands can't fire the cameras twice.

FreeRTOS runs at 100 Hz here (`CONFIG_FREERTOS_HZ=100`), so the 100 ms low and high
times are only accurate to about 10 ms.

---

## Quick start (wired)

1. Install [PlatformIO](https://platformio.org/install) (CLI or VS Code extension).
2. Flash the `Release` build: `pio run -e Release -t upload`.
3. Wire GPIO 26 and GND to the SN74LV125AN buffer, and the four buffer outputs
   through the BNC harness to the four cameras' external trigger inputs.
4. Open the serial console (`pio device monitor -b 115200`) and check that the help
   menu appears.
5. In Andor Solis or SDK, set up the kinetic series on all four cameras with
   **External Start** triggering, and arm them.
6. Type `trigger`. All four cameras start their kinetic series together.
