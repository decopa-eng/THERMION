# THERMION USB Flasher

Windows 10/11 GUI for flashing ESP-family boards over USB serial. The Windows release is built by the repository's free windows-latest GitHub-hosted runner and published as a workflow artifact.

## Features

- Qt-based desktop interface (no Tkinter dependency).
- COM-port discovery using pySerial.
- ESP32-C3 and other ESP targets supported by bundled esptool.
- Multiple .bin images in one operation.
- Address, file existence, size, 4 KiB alignment and overlap validation; no automatic flash address is prefilled.
- Uses esptool's normal image checks and post-write verification.
- No full-chip erase option; selected flash sectors are erased as needed.
- Explicit confirmation before writing and hard-reset after success.

## Flash address warning

Offsets are specific to the exact firmware build and partition table. Common ESP-IDF offsets are examples only. The address field starts empty and must be populated from the exact product firmware partition table or vendor flash manifest. Never guess an offset. Never flash a merged image and component images together.

## Build locally

    py -3.12 -m venv .venv
    .\.venv\Scripts\Activate.ps1
    python -m pip install --upgrade pip
    pip install -r requirements.txt
    python thermion_flasher.py
    pytest -q
    pyinstaller --noconfirm --clean --onefile --windowed --name THERMION_USB_Flasher --collect-all esptool --collect-all esp_pylib --collect-all serial --collect-all reedsolo --collect-all rich_click --collect-all rich --collect-all cryptography --hidden-import yaml --hidden-import intelhex thermion_flasher.py

## License

The combined distributable is GPL-2.0-or-later because it bundles esptool under that license. See LICENSE.
