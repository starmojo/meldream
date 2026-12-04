# Maintaining Meldream identity

Meldream is a standalone firmware. Its current build and installation instructions are in the
[README](../README.md); package and storage contracts are in the [storage specification](../specs/storage.md).

## Updating the project

`tools/build.py` produces the app, shared platform update loader and model-specific packages.
`tools/publish_web.py` checks the package identities and generates the browser installer's manifest.
Keep build defaults, platform defaults, installer checks, workflows and package tests consistent.
Release version text is separate from the fixed product identity.

`APP_NAME` in `firmware/src/mel.c` sets the USB rescue and crash-screen name.
The loader's name and color are `SCREEN_NAME` and `SCREEN_COLOUR` in `tools/build.py`.
Do not change factory recovery identities, flash maps or calibration to rename the product.

## Making a different firmware

Choose your own name, repository links, numeric product identity, `STORE_MAGIC` and SMK-37 `DATA_FAMILY`.
An owner change can reset user data: document it before installation. Check the Firmware Hub for identity
collisions before publishing. Replace artwork only when you have permission to distribute the replacement.

Preserve copyright notices, source availability and the terms in [LICENSING.md](../LICENSING.md).
The code licence does not grant commercial rights to the tape recordings or inherited drawings.
