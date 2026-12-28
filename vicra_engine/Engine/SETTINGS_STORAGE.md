# Persistent console preferences

The W25Q64JV reserves only its last 8 KiB: offsets 0x7FE000 through 0x7FFFFF
(mapped at 0x907FE000). These bytes were read, backed up, and verified erased
before introducing the journal. Keep future QSPI assets below 0x7FE000.
No chip erase is used. Unknown existing records disable saving rather than erase
unrecognized data. Firmware flashing touches internal MCU flash, not this journal.

Two 4 KiB sectors hold sixteen 256-byte records each. Records include a format
version, sequence, payload length, CRC32 integrity check and a separately written
commit marker. The newest valid committed record loads at boot. Saves append;
sector rollover erases the inactive sector while preserving the latest record.
The W25Q64JV page/sector/write-enable protocol follows its datasheet:
https://media.digikey.com/pdf/Data%20Sheets/Winbond%20PDFs/W25Q64JV_RevK_3-10-21.pdf

Saving starts after 1.2 seconds without another preference change. Flash busy
polling is asynchronous so page programming/sector erasing does not block audio
for the entire operation. The settings footer shows SAVING, SAVED TO FLASH,
DEFAULT SETTINGS or FLASH SAVE UNAVAILABLE. Wait for SAVED TO FLASH before
powering off after changing a preference.

Persisted fields: brightness, master volume, preferred audio output, Bluetooth
radio preference, paired-demo-device mask/preferred demo device and last selected
game. Hardware connection state is not restored as if a device were connected.
The existing Bluetooth screen is simulated; real radio bonding keys and real
reconnection need a Bluetooth backend and are not implemented by this journal.

The portable journal is in console_settings.c with storage callbacks. STM32 QSPI
operations live in the W25Qxx driver and vicra_stm32.c backend. Future mapped-asset
reads must be coordinated with the journal's indirect flash transaction ownership.

The custom green intro counter is removed. Intro frames are again presented
through the normal LVGL path, retaining its FPS/CPU monitor and vblank buffer
handoff. LVGL's CPU metric measures its timer workload, not total MCU utilization.
The loading screen now waits at 100% and loops its music until its focused START
button is clicked (touch) or activated via LVGL Enter/Start input. No unspecified
physical GPIO button mapping is invented.
