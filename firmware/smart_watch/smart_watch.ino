/*
 * Smart Watch prototype - RIMBERIO TECH
 * Target: Arduino Uno (ATmega328P)
 *
 * The sketch is deliberately tiny: all behaviour lives in App and its
 * modules (buttons, clock, alarm, sensor, display, buzzer, storage), which
 * keeps the logic testable on a PC and this file free of globals.
 *
 * Build:  arduino-cli compile --fqbn arduino:avr:uno .
 * See README.md for wiring, simulation and the button map.
 */
#include "app.h"

App app;

void setup() { app.begin(millis()); }

void loop() { app.update(millis()); }
