# SMACKOS Tape Station for Renoise

This is a Renoise-native approximation of the Ableton rack in `resources/SMACKOS TAPE STATION.adg`.

The source rack contains two parallel Ableton chains. Renoise native track DSP chains are serial, so this port is delivered as a Renoise tool that inserts a practical serial approximation using available native effects where possible.

## Install

Double-click `SMACKOS_Tape_Station.xrnx`, or copy `com.smackos.tapestation.xrnx` into Renoise's scripting tools folder while developing.

In Renoise, use:

```text
Tools > SMACKOS Tape Station > Insert Tape Station Chain
```

The tool also adds a global keybinding named `Insert SMACKOS Tape Station Chain`, so you can bind it from Renoise preferences.

## Ableton Macro Reference

- `HOT`: current 25, default 38. Input heat: drive, compression, and limiter push.
- `HEAD ALLIGN`: current 93, default 93. Head alignment smear: flanger/phaser offset and feedback.
- `TAPE SPEED`: current 78, default 78. Tape speed color: ring/frequency shift and modulation speed.
- `BIAS`: current 54, default 54. Bias tone: filter cutoff/resonance and midrange focus.
- `TAPE NOISE`: current 64, default 98. Noise amount: vinyl crackle/hiss and lo-fi texture.
- `NOISE FILTER`: current 107, default 77. Noise tone: hiss band and low-pass filtering.
- `PITCH WOBL`: current 80, default 77. Pitch wobble: slow flanger/phaser movement.
- `TAPE PHAT`: current 127, default 127. Tape thickness: compression, EQ weight, and maximizer ceiling.

