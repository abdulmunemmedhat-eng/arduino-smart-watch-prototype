# Simulation workspace

`picsimlab/smart_watch_original.pzw` is the PICSimLab workspace the team used
for the original prototype, kept unchanged for reference. It contains:

- the part layout (Arduino Uno, LCD hd44780, LM35, Push Buttons, Buzzer),
- the pin aliases and the workspace configuration,
- the **original** compiled firmware image (`mdump_Arduino_Uno_atmega328p.hex`).

Because that image is the old build, open the workspace and then load the new
`.hex` from `../build/` (`File -> Load Hex`) to run this firmware.

The pin map is unchanged from the original project, so the existing wiring
matches `firmware/smart_watch/config.h`.
