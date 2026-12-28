# Vicra Engine

A lightweight game framework for microcontrollers, currently developed as an STM32H743 handheld console using LVGL. Work in progress.
Created by **vicXsri**. Firmware version **0.0.1**.

## Features

* Retro boot animation and home screen
* Game library with animated pixel placeholders
* Brightness and volume controls
* SD card audio playback using DMA
* Automatic headphone detection and speaker switching
* Battery percentage support through MAX17048

Games and Bluetooth support are still in development.

## Hardware

STM32H743, 480 × 272 display, external SDRAM, SD card,
TLV320DAC3100 audio codec and MAX17048 battery gauge.

## Build

1. Clone or download this repository.
2. In STM32CubeIDE, use **File > Import > General > Existing Projects into Workspace**.
3. Select this folder and import `vicra_console`.
4. Build the Debug configuration, then configure your ST-LINK connection to flash.

Keep `makefile.init` and `build-support`: they help prevent unnecessary rebuilds.

## Project folders

* `vicra_config.h`: build options such as audio, storage and external RAM
* `vicra_engine`: screens, game loader, navigation and audio player. Each module keeps headers in `inc` and code in `src`
* `library/gui`: STM32 display and LVGL integration
* `library/lvgl`: bundled LVGL source
* `library`: hardware drivers and supporting libraries
* `Src`, `Inc`, `Startup`: firmware startup and board code

Audio assets are not included. The player uses raw signed 16 bit little endian,
48 kHz stereo PCM files on the SD card. Check the audio player source for filenames.

## License

Original project code is licensed under MIT. Third party code retains its own
licenses and copyright notices, including LVGL and FatFs.
Audio and artwork require their own redistribution permission.
