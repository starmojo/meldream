# Meldream specification

- [Setup, controls, installation and emulator](README.md).
- [Release history](CHANGELOG.md).
- [Instruments: local sample banks and regeneration](specs/instruments.md).
- [Effects: FX pages, performance controls, processing, indicators and planned additions](specs/effects.md).
- [FM-1 scales: controls, modes and key lighting](specs/scales.md).
- [Storage, package identities and compatibility](specs/storage.md).
- [CPU, memory and audio-thread constraints](docs/RULES.md).
- [Platform API](docs/API.md).
- [SMK-37 controls](SMK37.md).

Main sources: `firmware/src/mel.c` implements the instrument and controls;
`firmware/src/mel_fx.c` processes effects; `firmware/src/mel_ui.c` draws the device screen.
The shared device/emulator tunnels and their indicators are in `firmware/src/mel_tunnel.h`.
