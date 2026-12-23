# Smart Watch prototype — Arduino Uno

![Smart Watch concept illustration](docs/images/cover.jpg)

*Illustration from the original team project — not a screenshot from the simulator.*

A small wearable-style device simulated on an Arduino Uno: a 16×2 LCD clock, a
LM35 temperature readout, a step counter, button notifications and a real alarm
with dismiss and snooze.

This is the refactored version of a university embedded-systems project built by
team **RIMBERIO TECH**. The original was one long Arduino sketch that worked
only as long as you never pressed two buttons close together; this version
splits the firmware into modules, removes every blocking `delay()`, debounces
the buttons, persists state in EEPROM and ships with a host test suite.

The original team sketch was built and demonstrated in PICSimLab for the course.
This refactored firmware is verified by compiling it for `arduino:avr:uno` and by
the host test suite in `tests/host/`; it has not been re-run in the simulator
yet. No physical board was ever built — see [Known limitations](#known-limitations).

![The device screens](docs/images/lcd-screens.png)

---

## Table of contents

- [What it does](#what-it-does)
- [Hardware](#hardware)
- [Wiring](#wiring)
- [Button map](#button-map)
- [How the firmware is organised](#how-the-firmware-is-organised)
- [Engineering notes](#engineering-notes)
- [Build](#build)
- [Run it in PICSimLab](#run-it-in-picsimlab)
- [Tests](#tests)
- [What was actually verified](#what-was-actually-verified)
- [Known limitations](#known-limitations)
- [Team](#team)
- [Repository layout](#repository-layout)
- [License](#license)

---

## What it does

| Feature | Behaviour |
| --- | --- |
| Clock | 24-hour `HH:MM:SS`, driven by `millis()`, keeps time across a reset via EEPROM |
| Temperature | LM35 on A0, 16-sample rolling average, shown to 0.1 °C |
| Step counter | Each press of the STEP button counts a step, cleared with a long press |
| Notification | NOTIFY button chirps the buzzer and opens a notification screen |
| Alarm | Settable alarm time, pulsing tone, `RESET` dismisses, `STEP` snoozes 5 minutes |
| Screens | Clock, temperature, notification, steps — cycled with the SCREEN button |

### What changed from the original sketch

The first version was a single 200-line `.ino` file. These are the real defects
it had, and what replaced them:

| Original behaviour | Why it was a problem | Now |
| --- | --- | --- |
| `digitalWrite(BUZZER, HIGH)` for as long as `alarmRinging` | Alarm never stopped; only a hardware reset silenced it | Alarm state machine with `dismiss()` and 5-minute `snooze()` |
| `delay(200)` inside the button handling | Clock, temperature and everything else froze while a button was held | Every module is a `update(now_ms)` state machine, no `delay()` outside `setup()` |
| No debounce, `digitalRead` compared against `lastState` | One physical press could count 2–4 steps | 25 ms debounce window per button in `buttons.cpp` |
| `String lastMsg = "No msg"` | Heap allocation on a 2 KB AVR, fragments RAM over time | Fixed `char[17]` buffer |
| `tempC = (adc * 5.0 / 1023.0) * 100` from a single sample | ±1 LSB of ADC noise (~0.5 °C) shown as a jittering float; `1023` instead of `1024`; float `print()` on AVR | 16-sample average, integer millivolt maths, one decimal |
| Clock reset to 00:00:00 on every restart | Useless as a watch | Time, alarm and steps stored in EEPROM with magic, version and checksum |
| `lcd.print()` of both lines on every loop pass | Flicker, leftover characters, padded with spaces by hand | Dirty-line rendering: a line is written only when its content changed |
| `return` inside set-time mode | The clock stopped counting while you set it | Set modes are part of the state machine; the clock keeps running |
| Snooze could never be cancelled | Once snoozed, the only way out was to let it ring again | `Alarm::cancel()` runs on RESET in run mode and when the alarm time is edited |
| Leaving the set mode reset the seconds to 0 | The clock jumped backwards every time you opened and closed the set screen | The clock is only written when the value actually changed, and keeps its seconds |
| Splash screen compared `millis()` as a signed 32-bit value | After 24.85 days of uptime the comparison went negative and the screen froze on the splash | `splash_done_` flag with an unsigned elapsed-time comparison |
| Alarm tone was endless | A 5 V level held on the buzzer until a reset | Tone stops after `ALARM_MAX_RING_MS` (60 s); the state stays `RINGING` until RESET |

---

## Hardware

| Component | Notes |
| --- | --- |
| Arduino Uno (ATmega328P, 16 MHz) | 32 KB flash, 2 KB SRAM |
| LCD 16×2, HD44780-compatible | Wired in 4-bit mode, 6 signal lines |
| LM35 temperature sensor | 10 mV per °C, analogue output |
| 4 push buttons | SCREEN, RESET, NOTIFY, STEP |
| Buzzer | Active buzzer on D9 |

## Wiring

![Connection diagram](docs/images/wiring-diagram.png)

| Arduino pin | Connects to | Note |
| --- | --- | --- |
| D7 | LCD RS | register select |
| D6 | LCD E | enable |
| D5 | LCD D4 | data bit 4 |
| D4 | LCD D5 | data bit 5 |
| D3 | LCD D6 | data bit 6 |
| D2 | LCD D7 | data bit 7 |
| D9 | Buzzer + | buzzer − to GND |
| D8 | Button RESET | |
| D10 | Button NOTIFY | |
| D11 | Button STEP | |
| A5 | Button SCREEN | |
| A0 | LM35 OUT | sensor VCC to +5V, GND to GND |
| +5V | LCD VDD, LM35 VCC, one side of every button | |
| GND | LCD VSS and VO, LM35 GND, buzzer −, button pull-downs | |

All of it lives in [`firmware/smart_watch/config.h`](firmware/smart_watch/config.h);
no other file hard-codes a pin.

**Button polarity.** PICSimLab's push-button part pulls the pin **HIGH** while
pressed (it models an external pull-down), so the firmware reads `HIGH` as
pressed. On a real board you would wire each button to GND and flip one switch:

```c
#define BUTTONS_ACTIVE_LOW 1   // uses INPUT_PULLUP instead of INPUT
```

## Button map

| Button | Short press | Long press (1.5 s) |
| --- | --- | --- |
| SCREEN | next screen | set the clock |
| NOTIFY | show notification + chirp | set the alarm |
| STEP | count a step | clear the step counter |
| RESET | leave a set mode and save / dismiss a ringing alarm | — |

In the set-time and set-alarm screens, STEP adds an hour and NOTIFY adds a
minute; holding either one auto-repeats. RESET saves and leaves.

While the alarm rings, the screen shows:

```
ALARM 07:30 RING
RST:off STEP:snz
```

## How the firmware is organised

```
firmware/smart_watch/
├── smart_watch.ino   setup() and loop(), nothing else
├── config.h          every pin, timing constant and tunable
├── app.h/.cpp        the controller: modes, screens, what a press means
├── buttons.h/.cpp    debounce + short/long press events
├── clock.h/.cpp      millis()-driven 24 h clock
├── alarm.h/.cpp      idle / ringing / snoozed state machine
├── sensor.h/.cpp     LM35 sampling and averaging
├── display.h/.cpp    HD44780 wrapper that writes only what changed
├── buzzer.h/.cpp     non-blocking tone patterns
└── storage.h/.cpp    EEPROM record with magic, version and checksum
```

`App` owns every module and is the only place that interprets a button. Modes
are explicit:

```
                short SCREEN
   RUN  ─────────────────────▶  next screen (clock → temp → notify → steps)
    │
    │ long SCREEN / long NOTIFY
    ▼
  SET_TIME / SET_ALARM  ── STEP +1h, NOTIFY +1m ──▶ RESET or SCREEN saves

   RUN ──(alarm minute reached)──▶ RINGING ──RESET──▶ IDLE
                                    └────STEP────▶ SNOOZED ──(5 min)──▶ RINGING
```

## Engineering notes

**No blocking calls.** `loop()` calls `App::update(millis())`, which drains
button events, advances the clock, samples the sensor, updates the buzzer
pattern and redraws the display. Nothing waits, so a held button cannot stop the
clock — the host test suite asserts exactly that.

**Clock accuracy without an RTC.** `Clock::update()` adds the whole seconds that
have really elapsed (`elapsed / 1000`) and keeps the remainder, so a late call
does not lose ticks. The test suite covers a 7-second stall and midnight
rollover.

**Temperature maths.** LM35 output is 10 mV per °C, so temperature in tenths of
a degree equals the sensor voltage in millivolts:

```
millivolts = sum(samples) * 5000 / (count * 1024)
tenths     = millivolts * 10 / 10 + offset
```

`1024`, not `1023`: the ADC maps 0–5 V onto 1024 codes. Averaging 16 samples
also buys two extra bits of resolution, which is why one decimal is honest.
Everything is integer; `%f` does not exist on AVR `printf`.

**EEPROM budget.** `PersistedState` is seven `uint8_t` fields plus a `uint16_t`.
On AVR every type is byte aligned, so the payload is exactly 9 bytes with no
padding; with the checksum byte the record is 10 bytes at address 0. A
`static_assert(sizeof(PersistedState) == 9)` in `storage.h` is checked by the
real AVR build, not by the PC one (on a PC the same struct is 10 bytes, which is
why the host tests do not assert the size). Writes go through
`EEPROM.update()`, which skips any cell whose value is unchanged, and a save is
skipped entirely when nothing changed. The test suite pins the record size and
counts real cell writes.

Endurance is per cell, so the number that matters is how often the busiest cell
is written:

| Cell | Worst case writes/day | Time to 100 000 cycles |
| --- | --- | --- |
| minutes / seconds / checksum byte | 144 (one save every 10 min) | ~1.9 years |
| step counter low byte | 288 (saved at most every 5 min, and only when it changed) | ~11 months |

Saving the clock every minute instead would put the clock cells at 1440/day,
about 69 days, which is why the interval is 10 minutes. A product would move the
clock to an RTC with its own battery and stop writing time to EEPROM at all.

**Debounce.** A level change restarts a 25 ms window; only a level that stays
stable for the whole window is accepted. A long press fires once, while the
button is still held, and suppresses the short-press event on release.

---

## Build

Requires [`arduino-cli`](https://arduino.github.io/arduino-cli/) and the AVR
core plus the LiquidCrystal library:

```bash
arduino-cli core install arduino:avr
arduino-cli lib install LiquidCrystal

arduino-cli compile --fqbn arduino:avr:uno firmware/smart_watch
```

Or use the helper script:

```bash
./scripts/build.sh            # compile
./scripts/build.sh --export   # compile and write a .hex into build/
```

Measured output for this repository (arduino-cli 1.6.1, AVR core 1.8.8):

```
Sketch uses 8424 bytes (26%) of program storage space. Maximum is 32256 bytes.
Global variables use 555 bytes (27%) of dynamic memory, leaving 1493 bytes for local variables. Maximum is 2048 bytes.
```

The original single-file sketch compiled to 7614 bytes of flash and 420 bytes of
RAM. The refactor costs 810 bytes of flash and 135 bytes of RAM and buys the
state machines, the debouncing, the EEPROM record and the averaging window.

## Run it in PICSimLab

1. Open PICSimLab and pick the **Arduino Uno** board.
2. `File → Load Hex` and choose the `.hex` produced by
   `./scripts/build.sh --export` (`build/smart_watch.ino.hex`).
3. Place the parts and wire them as in the diagram above: `LCD hd44780`,
   `LM35 (Temperature)`, `Push Buttons`, `Buzzer`.
4. Start the simulation. The LCD shows `SMART WATCH / RIMBERIO TECH` for a
   moment, then the clock.

`simulation/picsimlab/smart_watch_original.pzw` is the team's original
PICSimLab workspace, kept for reference. It still contains the **old** firmware image inside it, so load
the new `.hex` after opening it. The pin map is unchanged from the original
build, so the existing wiring matches `config.h`.

## Tests

The firmware modules are compiled for the PC against a small Arduino shim
(`tests/host/shim`) and driven with a fake clock and fake pins. This is the real
logic, not a copy of it.

```bash
cd tests/host && ./run_host_tests.sh
```

```
clock ticks                                ok
clock catches up after a late update       ok
midnight rollover                          ok
button debounce                            ok
long press vs short press                  ok
screen cycle                               ok
notification chirp                         ok
set time persists                          ok
clock keeps running while setting          ok
alarm rings, dismiss, no repeat            ok
alarm snooze                               ok
temperature oversampling                   ok
temperature noise averaging                ok
display writes only on change              ok
steps count and clear                      ok
corrupt EEPROM defaults                    ok
EEPROM write budget                        ok
steps saved on throttle                    ok
splash expires after millis rollover       ok
leaving set time does not move the clock back ok
leaving set mode unchanged writes nothing  ok
snooze can be cancelled                    ok
alarm setTime cancels a pending ring       ok
hold between repeat and long counts once   ok
leaving set mode after time passes keeps current time ok
alarm tone stops, state stays ringing      ok

97 checks, 0 failures, 26 test cases
```

The suite drives the device through its own UI (long presses, auto-repeat,
display text) rather than poking at internals, so a change in behaviour shows up
as a failing test.

`tests/host/dump_screens.cpp` prints the LCD content of every screen; the image
at the top of this README is rendered from its output, not typed by hand.

## What was actually verified

Verified:

- Compiles for `arduino:avr:uno` with `-Wall` and no warnings from project code
  (the only warning comes from the AVR core's own `EEPROM.h`).
- `./scripts/build.sh --export` writes `build/smart_watch.ino.hex`; the hex in
  the delivered archive is that build.
- The 26 host tests above pass (97 assertions), against the same `.cpp` files
  the AVR build uses.
- The `static_assert` on the EEPROM record layout passed in the AVR build, so
  the documented 9 + 1 byte record is the one that ships.
- Every screen image in `docs/images/lcd-screens.png` was produced by running
  the firmware logic and capturing the display buffer.

What was **not** verified here:

- The original team sketch was built and demonstrated in PICSimLab for the course
  (per the team). This refactored firmware has been verified by compiling for
  `arduino:avr:uno` and by the host test suite only. It has not been re-run in
  PICSimLab yet; the workspace that ships here is the one the team used with the
  original firmware, and loading the new `.hex` into it is the first thing to try.
- Nothing here has ever run on a physical board.

## Known limitations

- **Simulator prototype, not a device.** The original sketch was demonstrated in
  PICSimLab; this rewrite has not been re-run there yet. No PCB, no enclosure, no
  battery, no real hardware run. Timing on a real board will differ.
- **No RTC.** The clock is `millis()` plus EEPROM restore. After a power cut the
  time is only as fresh as the last save (up to 10 minutes stale), and the
  ceramic resonator on an Uno drifts by minutes per day. A DS3231 over I²C is
  the obvious next step.
- **Simulated sensor behaviour.** PICSimLab's LM35 part does not model thermal
  inertia, self-heating or wiring noise, so the averaging window is exercised by
  the host tests rather than by the simulator.
- **Single alarm**, no weekday repeat, no multiple notifications.
- **The step counter is a button.** It is a UI placeholder for an
  accelerometer, not a pedometer.
- **Steps are saved at most every 5 minutes.** A power cut can lose up to five
  minutes of steps. That is a deliberate trade-off: saving on every press would
  write the same EEPROM cell thousands of times a day and wear it out in weeks.
- **Button wiring is simulator-first** (active-high, external pull-down). Real
  hardware should use `INPUT_PULLUP` and `BUTTONS_ACTIVE_LOW 1`.
- The 16×2 display limits every screen to two 16-character lines; longer
  messages are truncated, not scrolled.

## Team

RIMBERIO TECH — Embedded Systems course project.

| # | Name |
| --- | --- |
| 1 | Abdulmunem Medhat (**team leader**) |
| 2 | Mohamed Ghazawy |
| 3 | Ahmed Adel |
| 4 | Bavly Bassem |
| 5 | Ebram Mechail Fahmy |
| 6 | Kerlos Makram Saad |

The original prototype, its simulation workspace and the presentation were the
team's work. This repository is the refactored firmware.

## Repository layout

```
.
├── firmware/smart_watch/   Arduino sketch and modules
├── tests/host/             PC test harness, shim, screen dumper
├── docs/images/            generated diagrams and screen renders
├── simulation/             original PICSimLab workspace
├── scripts/build.sh        build helper
└── README.md
```

## License

MIT — see [LICENSE](LICENSE).
