# Meldream specification

- [Setup, controls, installation and emulator](README.md).
- [Instruments: local sample banks and regeneration](specs/instruments.md).
- [Effects: EDIT/LFO controls, performance processing, indicators and planned additions](specs/effects.md).
- [Storage, package identities and compatibility](specs/storage.md).
- [CPU, memory and audio-thread constraints](docs/RULES.md).
- [Platform API](docs/API.md).
- [SMK-37 controls](SMK37.md).

Main sources: `firmware/src/mel.c` implements the instrument and controls;
`firmware/src/mel_fx.c` processes effects; `firmware/src/mel_ui.c` draws the device screen.
The tunnel preview and its indicators are in `web/emu/tunnel.h`, enabled only in the browser emulator.
