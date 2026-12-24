from __future__ import annotations

import contextlib
import importlib.metadata
import re
import sys
from dataclasses import dataclass
from pathlib import Path
from typing import Callable

from PySide6.QtCore import QSettings, QObject, QThread, QTimer, Qt, Signal
from PySide6.QtGui import QFont
from PySide6.QtWidgets import (
    QApplication, QComboBox, QFileDialog, QFrame, QGridLayout, QHBoxLayout,
    QHeaderView, QLabel, QMainWindow, QMessageBox, QProgressBar, QPushButton,
    QTableWidget, QTableWidgetItem, QVBoxLayout, QWidget, QPlainTextEdit,
)

APP_NAME = "THERMION USB Flasher"
APP_VERSION = "1.1.0"
MAX_FLASH_ADDRESS = 0x1000000
SECTOR_SIZE = 0x1000


def parse_address(value: str) -> int:
    raw = value.strip().replace("_", "")
    if not raw:
        raise ValueError("Flash address is required.")
    try:
        address = int(raw, 0)
    except ValueError as exc:
        raise ValueError(f"Invalid address: {value!r}. Use hexadecimal, e.g. 0x10000.") from exc
    if address < 0 or address >= MAX_FLASH_ADDRESS:
        raise ValueError("Address must be between 0x0 and 0xFFFFFF.")
    if address % SECTOR_SIZE:
        raise ValueError("Flash address must be 4 KiB aligned.")
    return address


@dataclass(frozen=True)
class FlashImage:
    address: int
    path: Path
    size: int

    @property
    def end(self) -> int:
        return self.address + self.size

    @property
    def erase_end(self) -> int:
        return (self.end + SECTOR_SIZE - 1) // SECTOR_SIZE * SECTOR_SIZE


def validate_images(rows: list[tuple[str, str]]) -> list[FlashImage]:
    if not rows:
        raise ValueError("Add at least one firmware .bin file.")
    images: list[FlashImage] = []
    for address_text, path_text in rows:
        address = parse_address(address_text)
        path = Path(path_text).expanduser()
        if not path.is_file():
            raise ValueError(f"Firmware file does not exist:\n{path}")
        if path.suffix.lower() != ".bin":
            raise ValueError(f"Only raw .bin images are accepted:\n{path.name}")
        size = path.stat().st_size
        if size <= 0:
            raise ValueError(f"Firmware file is empty:\n{path.name}")
        if address + size > MAX_FLASH_ADDRESS:
            raise ValueError(f"Image exceeds the supported 16 MiB address space:\n{path.name}")
        images.append(FlashImage(address, path.resolve(), size))

    ordered = sorted(images, key=lambda item: item.address)
    for previous, current in zip(ordered, ordered[1:]):
        if previous.erase_end > current.address:
            raise ValueError(
                f"Images overlap after 4 KiB flash-sector rounding:\n"
                f"{previous.path.name} ends near 0x{previous.erase_end:X}, "
                f"{current.path.name} starts at 0x{current.address:X}."
            )
    return sorted(images, key=lambda item: item.address)


class CaptureStream:
    def __init__(self, callback: Callable[[str], None]):
        self.callback = callback
        self._buffer = ""

    def write(self, value: str) -> int:
        self._buffer += value
        while "\n" in self._buffer:
            line, self._buffer = self._buffer.split("\n", 1)
            if line.strip():
                self.callback(line)
        return len(value)

    def flush(self) -> None:
        if self._buffer.strip():
            self.callback(self._buffer)
        self._buffer = ""


class FlashWorker(QObject):
    log = Signal(str)
    finished = Signal(bool, str)

    def __init__(self, args: list[str]):
        super().__init__()
        self.args = args

    def run(self) -> None:
        try:
            stream = CaptureStream(self.log.emit)
            self.log.emit("$ esptool " + " ".join(self.args))
            with contextlib.redirect_stdout(stream), contextlib.redirect_stderr(stream):
                import esptool
                esptool.main(self.args)
            stream.flush()
            self.finished.emit(True, "Operation completed successfully.")
        except SystemExit as exc:
            code = exc.code if isinstance(exc.code, int) else 1
            self.finished.emit(code == 0, "esptool exited with code " + str(code))
        except Exception as exc:
            self.finished.emit(False, f"{type(exc).__name__}: {exc}")


class FlasherWindow(QMainWindow):
    def __init__(self):
        super().__init__()
        self.settings = QSettings("THERMION", "USBFlasher")
        self.thread: QThread | None = None
        self.worker: FlashWorker | None = None
        self._build_ui()
        self._restore_settings()
        self.refresh_ports()
        self.port_timer = QTimer(self)
        self.port_timer.timeout.connect(self.refresh_ports)
        self.port_timer.start(2500)

    def _build_ui(self) -> None:
        self.setWindowTitle(f"{APP_NAME}  ·  {APP_VERSION}")
        self.setMinimumSize(980, 690)
        self.resize(1120, 780)
        root = QWidget()
        self.setCentralWidget(root)
        layout = QVBoxLayout(root)
        layout.setContentsMargins(26, 22, 26, 22)
        layout.setSpacing(16)

        header = QHBoxLayout()
        title_box = QVBoxLayout()
        title = QLabel("THERMION")
        title.setObjectName("brand")
        subtitle = QLabel("USB FIRMWARE FLASHER")
        subtitle.setObjectName("subtitle")
        title_box.addWidget(title)
        title_box.addWidget(subtitle)
        header.addLayout(title_box)
        header.addStretch(1)
        self.version_badge = QLabel("ESPTOOL ENGINE  ·  OFFLINE")
        self.version_badge.setObjectName("badge")
        header.addWidget(self.version_badge)
        layout.addLayout(header)

        intro = QLabel("Connect an ESP device, add one or more binary images, then flash.")
        intro.setObjectName("intro")
        layout.addWidget(intro)

        top = QHBoxLayout()
        top.setSpacing(14)
        port_card = self._card()
        port_layout = QVBoxLayout(port_card)
        port_layout.addWidget(self._section_title("01  DEVICE"))
        grid = QGridLayout()
        grid.setHorizontalSpacing(10)
        grid.setVerticalSpacing(9)
        grid.addWidget(QLabel("Serial port"), 0, 0)
        self.port_combo = QComboBox()
        self.port_combo.setMinimumWidth(210)
        grid.addWidget(self.port_combo, 0, 1)
        self.refresh_button = QPushButton("↻")
        self.refresh_button.setObjectName("smallButton")
        self.refresh_button.setToolTip("Refresh USB serial ports")
        self.refresh_button.clicked.connect(self.refresh_ports)
        grid.addWidget(self.refresh_button, 0, 2)
        grid.addWidget(QLabel("Chip target"), 1, 0)
        self.chip_combo = QComboBox()
        self.chip_combo.addItems(["ESP32-C3", "ESP32", "ESP32-S2", "ESP32-S3", "ESP32-C2", "ESP32-C6", "Auto detect"])
        grid.addWidget(self.chip_combo, 1, 1, 1, 2)
        grid.addWidget(QLabel("Baud rate"), 2, 0)
        self.baud_combo = QComboBox()
        self.baud_combo.addItems(["460800", "921600", "230400", "115200"])
        grid.addWidget(self.baud_combo, 2, 1, 1, 2)
        port_layout.addLayout(grid)
        self.port_hint = QLabel("No device check has been run.")
        self.port_hint.setObjectName("muted")
        self.port_hint.setWordWrap(True)
        port_layout.addWidget(self.port_hint)
        self.detect_button = QPushButton("DETECT DEVICE")
        self.detect_button.setObjectName("secondaryButton")
        self.detect_button.clicked.connect(self.detect_device)
        port_layout.addWidget(self.detect_button)
        top.addWidget(port_card, 3)

        safety_card = self._card()
        safety_layout = QVBoxLayout(safety_card)
        safety_layout.addWidget(self._section_title("02  FLASH SAFETY"))
        safety = QLabel("• No full-chip erase\n• Existing data outside selected ranges is preserved\n• Each image is checked for address overlap\n• Device is reset after a successful write")
        safety.setObjectName("safetyText")
        safety.setWordWrap(True)
        safety_layout.addWidget(safety)
        warning = QLabel("IMPORTANT  ·  Use offsets from the exact partition table for this firmware.")
        warning.setObjectName("warning")
        warning.setWordWrap(True)
        safety_layout.addStretch(1)
        safety_layout.addWidget(warning)
        top.addWidget(safety_card, 2)
        layout.addLayout(top)

        image_card = self._card()
        image_layout = QVBoxLayout(image_card)
        image_header = QHBoxLayout()
        image_header.addWidget(self._section_title("03  FIRMWARE IMAGES"))
        image_header.addStretch(1)
        self.add_button = QPushButton("+  ADD BIN")
        self.add_button.setObjectName("secondaryButton")
        self.add_button.clicked.connect(self.add_images)
        self.remove_button = QPushButton("REMOVE")
        self.remove_button.setObjectName("smallButton")
        self.remove_button.clicked.connect(self.remove_selected)
        self.clear_button = QPushButton("CLEAR")
        self.clear_button.setObjectName("smallButton")
        self.clear_button.clicked.connect(self.clear_images)
        image_header.addWidget(self.add_button)
        image_header.addWidget(self.remove_button)
        image_header.addWidget(self.clear_button)
        image_layout.addLayout(image_header)

        self.table = QTableWidget(0, 3)
        self.table.setHorizontalHeaderLabels(["FLASH ADDRESS", "FIRMWARE FILE", "SIZE"])
        self.table.horizontalHeader().setSectionResizeMode(0, QHeaderView.ResizeMode.ResizeToContents)
        self.table.horizontalHeader().setSectionResizeMode(1, QHeaderView.ResizeMode.Stretch)
        self.table.horizontalHeader().setSectionResizeMode(2, QHeaderView.ResizeMode.ResizeToContents)
        self.table.verticalHeader().setVisible(False)
        self.table.setSelectionBehavior(QTableWidget.SelectionBehavior.SelectRows)
        self.table.setAlternatingRowColors(True)
        self.table.setMinimumHeight(190)
        image_layout.addWidget(self.table)
        hint = QLabel("Common ESP-IDF offsets: bootloader 0x0 · partition table 0x8000 · OTA data 0xD000 · app slot 0x10000. Confirm against your build's partition table.")
        hint.setObjectName("muted")
        hint.setWordWrap(True)
        image_layout.addWidget(hint)
        layout.addWidget(image_card, 1)

        bottom = QHBoxLayout()
        options = QVBoxLayout()
        self.flash_mode = QComboBox()
        self.flash_mode.addItems(["Keep image setting", "DIO", "QIO", "DOUT", "QOUT"])
        options.addWidget(QLabel("Flash mode"))
        options.addWidget(self.flash_mode)
        bottom.addLayout(options)
        options2 = QVBoxLayout()
        self.flash_size = QComboBox()
        self.flash_size.addItems(["Detect / keep", "1 MB", "2 MB", "4 MB", "8 MB", "16 MB"])
        options2.addWidget(QLabel("Flash size"))
        options2.addWidget(self.flash_size)
        bottom.addLayout(options2)
        bottom.addStretch(1)
        self.flash_button = QPushButton("FLASH FIRMWARE  →")
        self.flash_button.setObjectName("primaryButton")
        self.flash_button.setMinimumHeight(48)
        self.flash_button.clicked.connect(self.flash_firmware)
        bottom.addWidget(self.flash_button, 2)
        layout.addLayout(bottom)

        progress_box = self._card()
        progress_layout = QVBoxLayout(progress_box)
        phead = QHBoxLayout()
        phead.addWidget(self._section_title("04  OPERATION"))
        phead.addStretch(1)
        self.status_label = QLabel("READY")
        self.status_label.setObjectName("status")
        phead.addWidget(self.status_label)
        progress_layout.addLayout(phead)
        self.progress = QProgressBar()
        self.progress.setRange(0, 100)
        self.progress.setValue(0)
        progress_layout.addWidget(self.progress)
        self.log = QPlainTextEdit()
        self.log.setObjectName("log")
        self.log.setReadOnly(True)
        self.log.setMaximumBlockCount(500)
        self.log.setMinimumHeight(78)
        self.log.setPlainText("Waiting for a device.")
        progress_layout.addWidget(self.log)
        layout.addWidget(progress_box)

        footer = QLabel("Independent flashing utility  ·  esptool 5.7.0  ·  USB serial only")
        footer.setObjectName("footer")
        layout.addWidget(footer)
        self.setStyleSheet(STYLES)

    def _card(self) -> QFrame:
        frame = QFrame()
        frame.setObjectName("card")
        frame.setFrameShape(QFrame.Shape.StyledPanel)
        return frame

    def _section_title(self, text: str) -> QLabel:
        label = QLabel(text)
        label.setObjectName("section")
        return label

    def _restore_settings(self) -> None:
        chip = self.settings.value("chip", "ESP32-C3")
        index = self.chip_combo.findText(chip)
        if index >= 0:
            self.chip_combo.setCurrentIndex(index)
        baud = self.settings.value("baud", "460800")
        index = self.baud_combo.findText(str(baud))
        if index >= 0:
            self.baud_combo.setCurrentIndex(index)
        self.last_dir = str(self.settings.value("last_dir", str(Path.home() / "Downloads")))

    def refresh_ports(self) -> None:
        try:
            from serial.tools import list_ports
            found = list_ports.comports()
            current = self.port_combo.currentData()
            self.port_combo.blockSignals(True)
            self.port_combo.clear()
            for port in found:
                self.port_combo.addItem(f"{port.device}  —  {port.description}", port.device)
            if current:
                index = self.port_combo.findData(current)
                if index >= 0:
                    self.port_combo.setCurrentIndex(index)
            if not found:
                self.port_combo.addItem("No USB serial device found", "")
            self.port_combo.blockSignals(False)
        except Exception as exc:
            self.port_hint.setText(f"Serial discovery error: {exc}")

    def _port(self) -> str:
        value = self.port_combo.currentData()
        if not value:
            raise ValueError("Connect the board and select its COM port.")
        return str(value)

    def _chip(self) -> str:
        text = self.chip_combo.currentText()
        return "auto" if text == "Auto detect" else text.lower().replace("-", "")

    def _start_operation(self, args: list[str], label: str) -> None:
        if self.thread and self.thread.isRunning():
            return
        self._set_busy(True, label)
        self.progress.setRange(0, 0)
        self.log.clear()
        self.log.appendPlainText("Connecting to device…")
        self.thread = QThread(self)
        self.worker = FlashWorker(args)
        self.worker.moveToThread(self.thread)
        self.thread.started.connect(self.worker.run)
        self.worker.log.connect(self._append_log)
        self.worker.finished.connect(self._operation_finished)
        self.worker.finished.connect(self.thread.quit)
        self.worker.finished.connect(self.worker.deleteLater)
        self.thread.finished.connect(self.thread.deleteLater)
        self.thread.start()

    def _append_log(self, text: str) -> None:
        self.log.appendPlainText(text)
        match = re.search(r"([0-9]{1,3})%", text)
        if match:
            self.progress.setRange(0, 100)
            self.progress.setValue(max(0, min(100, int(match.group(1)))))

    def _set_busy(self, busy: bool, label: str = "") -> None:
        for widget in (self.detect_button, self.add_button, self.remove_button, self.clear_button, self.flash_button, self.refresh_button):
            widget.setEnabled(not busy)
        self.port_combo.setEnabled(not busy)
        self.chip_combo.setEnabled(not busy)
        self.baud_combo.setEnabled(not busy)
        self.status_label.setText(label if busy else "READY")

    def _operation_finished(self, success: bool, message: str) -> None:
        self.progress.setRange(0, 100)
        self.progress.setValue(100 if success else 0)
        self._set_busy(False)
        self.status_label.setText("SUCCESS" if success else "FAILED")
        self.status_label.setStyleSheet("color:#55d6a5" if success else "color:#ff727e")
        self.log.appendPlainText(message)
        self.thread = None
        self.worker = None
        if success:
            self.port_hint.setText("Device operation completed.")
        else:
            QMessageBox.critical(self, "Operation failed", message)

    def detect_device(self) -> None:
        try:
            args = ["--chip", self._chip(), "--port", self._port(), "--baud", self.baud_combo.currentText(),
                    "--before", "default-reset", "--after", "no-reset", "chip-id"]
            self._start_operation(args, "DETECTING")
        except ValueError as exc:
            QMessageBox.warning(self, "Device required", str(exc))

    def add_images(self) -> None:
        files, _ = QFileDialog.getOpenFileNames(self, "Select firmware binary images", self.last_dir, "Firmware images (*.bin)")
        if not files:
            return
        for filename in files:
            row = self.table.rowCount()
            self.table.insertRow(row)
            address = QTableWidgetItem("")
            address.setToolTip("Required: enter the exact flash offset from this firmware's partition table or vendor flash manifest. No address is preselected.")
            self.table.setItem(row, 0, address)
            self.table.setItem(row, 1, QTableWidgetItem(filename))
            self.table.setItem(row, 2, QTableWidgetItem(f"{Path(filename).stat().st_size:,} bytes"))
        self.last_dir = str(Path(files[0]).parent)
        self.settings.setValue("last_dir", self.last_dir)

    def remove_selected(self) -> None:
        rows = sorted({item.row() for item in self.table.selectedItems()}, reverse=True)
        for row in rows:
            self.table.removeRow(row)

    def clear_images(self) -> None:
        self.table.setRowCount(0)

    def _image_rows(self) -> list[tuple[str, str]]:
        rows: list[tuple[str, str]] = []
        for row in range(self.table.rowCount()):
            filename = self.table.item(row, 1)
            if filename is None:
                continue
            address = self.table.item(row, 0)
            rows.append((address.text() if address is not None else "", filename.text()))
        return rows

    def flash_firmware(self) -> None:
        try:
            port = self._port()
            images = validate_images(self._image_rows())
            details = "\n".join(f"  0x{item.address:06X}  {item.path.name}  ({item.size:,} bytes)" for item in images)
        except ValueError as exc:
            QMessageBox.warning(self, "Check firmware selection", str(exc))
            return

        confirmation = QMessageBox(self)
        confirmation.setIcon(QMessageBox.Icon.Warning)
        confirmation.setWindowTitle("Confirm firmware write")
        confirmation.setText("Write these images to the selected device?")
        confirmation.setInformativeText(
            f"Port: {port}\nChip: {self.chip_combo.currentText()}\n\n{details}\n\n"
            "The application will not erase the entire flash. Selected sectors may be erased as required by esptool."
        )
        confirmation.setStandardButtons(QMessageBox.StandardButton.Cancel | QMessageBox.StandardButton.Yes)
        confirmation.setDefaultButton(QMessageBox.StandardButton.Cancel)
        if confirmation.exec() != QMessageBox.StandardButton.Yes:
            return

        mode_map = {"Keep image setting": "keep", "DIO": "dio", "QIO": "qio", "DOUT": "dout", "QOUT": "qout"}
        size_map = {"Detect / keep": "keep", "1 MB": "1MB", "2 MB": "2MB", "4 MB": "4MB", "8 MB": "8MB", "16 MB": "16MB"}
        args = [
            "--chip", self._chip(), "--port", port, "--baud", self.baud_combo.currentText(),
            "--before", "default-reset", "--after", "hard-reset", "write-flash",
            "--flash-mode", mode_map[self.flash_mode.currentText()],
            "--flash-size", size_map[self.flash_size.currentText()],
        ]
        for item in images:
            args.extend([f"0x{item.address:X}", str(item.path)])
        self.settings.setValue("chip", self.chip_combo.currentText())
        self.settings.setValue("baud", self.baud_combo.currentText())
        self._start_operation(args, "FLASHING")

    def closeEvent(self, event) -> None:
        if self.thread and self.thread.isRunning():
            QMessageBox.warning(self, "Operation in progress", "Wait until the device operation finishes before closing.")
            event.ignore()
            return
        super().closeEvent(event)


STYLES = """
QMainWindow, QWidget { background:#101820; color:#e9f0f5; font-family:"Segoe UI"; font-size:10pt; }
QLabel#brand { color:#eef5f8; font-size:26pt; font-weight:800; letter-spacing:3px; }
QLabel#subtitle { color:#43c9d8; font-size:9pt; font-weight:700; letter-spacing:2px; }
QLabel#intro { color:#a7b7c2; font-size:11pt; padding:2px 0 4px 0; }
QLabel#badge { color:#64d7c4; border:1px solid #245a5d; border-radius:9px; padding:8px 12px; font-size:8pt; font-weight:700; }
QFrame#card { background:#17232d; border:1px solid #293b49; border-radius:13px; }
QLabel#section { color:#55cbd7; font-size:9pt; font-weight:800; letter-spacing:1.2px; }
QLabel#muted, QLabel#footer { color:#8ea2af; font-size:8.5pt; }
QLabel#safetyText { color:#c8d4db; padding:8px 0; }
QLabel#warning { color:#ffbf72; background:#34291d; border:1px solid #6b4a28; border-radius:8px; padding:9px; font-weight:600; }
QLabel#status { color:#55d6a5; font-size:8pt; font-weight:800; letter-spacing:1px; }
QPlainTextEdit#log { color:#a8bbc7; background:#0c1319; border:1px solid #243744; border-radius:7px; padding:10px; font-family:Consolas; font-size:8.5pt; }
QComboBox { background:#0e171e; color:#edf5f8; border:1px solid #354957; border-radius:7px; padding:9px; min-height:20px; }
QComboBox QAbstractItemView { background:#17232d; color:#edf5f8; selection-background-color:#176d78; }
QPushButton { border:0; border-radius:8px; padding:10px 14px; font-weight:700; }
QPushButton#primaryButton { background:#e88d48; color:#161e24; font-size:10pt; }
QPushButton#primaryButton:hover { background:#f2a363; }
QPushButton#secondaryButton { background:#1a5964; color:#eaf8fb; }
QPushButton#secondaryButton:hover { background:#247786; }
QPushButton#smallButton { background:#273946; color:#cbd7de; padding:8px 12px; }
QPushButton:disabled { background:#26323b; color:#71818a; }
QTableWidget { background:#0e171e; alternate-background-color:#13212b; border:1px solid #304552; border-radius:8px; gridline-color:#243844; selection-background-color:#1a6672; }
QHeaderView::section { background:#21323e; color:#a9c4d0; border:0; padding:10px; font-size:8pt; font-weight:800; }
QTableWidget::item { padding:8px; }
QProgressBar { background:#0a1117; color:#eff8fa; border:1px solid #314550; border-radius:7px; min-height:14px; text-align:center; }
QProgressBar::chunk { background:#36b9b7; border-radius:6px; }
"""


def run_self_test() -> int:
    import esptool
    import serial
    from PySide6.QtWidgets import QApplication as QtApplication

    app = QtApplication.instance() or QtApplication(["THERMION_USB_Flasher", "--self-test"])
    assert parse_address("0x10000") == 0x10000
    assert parse_address("32768") == 32768
    assert app is not None
    assert hasattr(esptool, "main")
    assert hasattr(serial, "Serial")
    print(f"{APP_NAME} {APP_VERSION}")
    print(f"PySide6 / esptool {esptool.__version__} / pyserial {importlib.metadata.version('pyserial')}")
    window = FlasherWindow()
    window.show()
    app.processEvents()
    window.close()
    print("GUI WINDOW SELF-TEST: PASS")
    print("SELF-TEST: PASS")
    return 0


def main() -> int:
    if "--self-test" in sys.argv:
        return run_self_test()
    app = QApplication(sys.argv)
    app.setApplicationName(APP_NAME)
    app.setOrganizationName("THERMION")
    app.setFont(QFont("Segoe UI", 10))
    window = FlasherWindow()
    window.show()
    return app.exec()


if __name__ == "__main__":
    raise SystemExit(main())
