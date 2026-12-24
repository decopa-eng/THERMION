## THERMION USB Firmware Flasher (Windows x64)

Standalone Qt GUI for ESP32-C3 USB/UART flashing.

- COM port scan and refresh.
- Explicit ESP32-C3 target and baud selector.
- One or more BIN images with manually supplied offsets.
- SHA-256, size, alignment and overlap validation.
- esptool subprocess with progress/log capture.
- Does not issue a whole-chip erase command.
- Requires confirmation before overwriting selected ranges.

### Download
Open the latest successful [USB Flasher — Windows workflow](../../actions/workflows/usb-flasher-windows.yml) and download `THERMION_USB_Flasher_Windows_x64`.

### Use
Extract the artifact, run `THERMION_USB_Flasher.exe`, choose the COM port, add firmware BIN files and enter exact offsets from that build's partition table. `0x0` and `0x10000` are examples only; addresses are never guessed.

Do not flash product firmware until board mapping and hardware safety acceptance are complete.
