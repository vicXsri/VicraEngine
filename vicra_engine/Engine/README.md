# VICRA console runtime

The console owns boot, Home, the SD catalog, settings, rendering, audio, input and the Bluetooth bridge. No game sources belong in this CubeIDE project.

Put each VPK1 binary under Games with a .vicra extension. The Library is populated during shell startup. It opens each package once, reads the header, manifest and code, then checks the format, sizes and entry points before retaining the initialized image. The header is 128 bytes. The first 32 bytes contain the magic, ABI, kind and sizes. Bytes 32 through 127 are ignored and should be zero. Older signed packages kept a digest and signature there and still load. The JSON follows, then the image. A malformed package is omitted. The icon is a separate 40 by 40 BGRA file.

The manifest uses strings for format (vicra-2), id, title, type (story or arcade), runtime (vicra-m7-v1), icon and logic (embedded). Both game types use the same start, step and close interface. Play uses the cached image without a second package read. Reboot to rediscover new or replaced packages.

Cached images share a 960 KiB pool and unused high SDRAM above the largest game's memory footprint. Admission fails if an image would overlap a game or another cached image. The catalog has 24 slots.

Packages are not signed, so anyone can build and share games. A game is native code with the privileges of the firmware. Only install games from sources you trust. The checks catch malformed files, not altered or corrupted code.

The first 2 MiB of SDRAM belong to the console. At 0xc0200000 the host writes a 1 KiB service table reservation. The module starts at 0xc0200400 and ends before 0xc2000000. ABI 1 uses Thumb, Cortex-M7, hard float, the exact LVGL and FatFs layouts from this SDK, and the service order in vicra_exports.c. Preserve service indices. Bump the ABI if layouts or signatures change. The game must close files, delete its own objects, animations and callbacks and stop using its buffers before giving control back. Only one module runs at a time.
