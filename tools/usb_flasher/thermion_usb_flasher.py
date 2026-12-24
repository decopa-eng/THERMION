from __future__ import annotations
import hashlib, re, runpy, subprocess, sys
from dataclasses import dataclass
from pathlib import Path
from PySide6.QtCore import QThread, Qt, Signal
from PySide6.QtGui import QFont
from PySide6.QtWidgets import *
if "--esptool-child" in sys.argv:
    i=sys.argv.index("--esptool-child"); sys.argv=["esptool",*sys.argv[i+1:]]
    runpy.run_module("esptool",run_name="__main__"); raise SystemExit(0)
CHIP="esp32c3"; MAX_ADDRESS=0x1000000
ADDR_RE=re.compile(r"^(?:0x)?[0-9a-fA-F]{1,8}$")
@dataclass(frozen=True)
class Image:
    path: Path; address: int; size: int; sha256: str
def parse_address(text):
    s=text.strip()
    if not ADDR_RE.fullmatch(s): raise ValueError("Use a hexadecimal address, e.g. 0x10000.")
    n=int(s,16)
    if n>=MAX_ADDRESS: raise ValueError("Address exceeds ESP32-C3 16 MiB range.")
    if n%0x1000: raise ValueError("Flash address must be 4 KiB aligned.")
    return n
def make_plan(rows):
    result=[]
    for filename,address in rows:
        p=Path(filename).expanduser()
        if not p.is_file() or p.suffix.lower()!=".bin": raise ValueError(f"Invalid BIN file: {p}")
        size=p.stat().st_size
        if size<=0: raise ValueError(f"Empty firmware file: {p.name}")
        start=parse_address(address)
        if start+size>MAX_ADDRESS: raise ValueError(f"{p.name} exceeds address space.")
        result.append(Image(p,start,size,hashlib.sha256(p.read_bytes()).hexdigest()))
    if not result: raise ValueError("Add at least one firmware BIN.")
    ordered=sorted(result,key=lambda x:x.address)
    for a,b in zip(ordered,ordered[1:]):
        if a.address+a.size>b.address: raise ValueError(f"Overlapping ranges: {a.path.name} / {b.path.name}")
    return result
class Writer(QThread):
    line=Signal(str); progress=Signal(int); done=Signal(bool,str)
    def __init__(self,port,baud,plan):
        super().__init__(); self.port=port; self.baud=baud; self.plan=plan; self.proc=None
    def cancel(self):
        if self.proc and self.proc.poll() is None: self.proc.terminate()
    def run(self):
        args=["--chip",CHIP,"--port",self.port,"--baud",str(self.baud),"write-flash",
              "--flash-mode","keep","--flash-freq","keep","--flash-size","keep"]
        for x in self.plan: args += [hex(x.address),str(x.path)]
        cmd=[sys.executable,"--esptool-child",*args] if getattr(sys,"frozen",False) else [sys.executable,"-m","esptool",*args]
        try:
            self.line.emit("Starting esptool…")
            self.proc=subprocess.Popen(cmd,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,
                text=True,encoding="utf-8",errors="replace",
                creationflags=getattr(subprocess,"CREATE_NO_WINDOW",0))
            assert self.proc.stdout
            for ln in self.proc.stdout:
                ln=ln.rstrip()
                if ln:
                    self.line.emit(ln)
                    m=re.search(r"(\d{1,3})%",ln)
                    if m: self.progress.emit(max(0,min(100,int(m.group(1)))))
            code=self.proc.wait()
            self.done.emit(code==0,"esptool completed." if code==0 else f"esptool exited with code {code}.")
        except Exception as e: self.done.emit(False,str(e))
        finally: self.proc=None
class MainWindow(QMainWindow):
    def __init__(self):
        super().__init__(); self.setWindowTitle("THERMION USB Firmware Studio")
        self.resize(1060,790); self.setMinimumSize(900,680); self.images=[]; self.worker=None
        base=QWidget(); root=QVBoxLayout(base); root.setContentsMargins(28,24,28,22); root.setSpacing(15)
        head=QHBoxLayout(); brand=QVBoxLayout()
        t=QLabel("THERMION"); t.setObjectName("brand")
        sub=QLabel("USB FIRMWARE STUDIO   /   ESP32-C3"); sub.setObjectName("eyebrow")
        brand.addWidget(t); brand.addWidget(sub); head.addLayout(brand); head.addStretch()
        self.badge=QLabel("●  NO DEVICE"); self.badge.setObjectName("badge"); head.addWidget(self.badge); root.addLayout(head)
        hero=self.card("DEVICE DEPLOYMENT")
        h=QLabel("Flash firmware with confidence."); h.setObjectName("hero")
        p=QLabel("Choose a serial port, add firmware images with exact offsets, review and write.")
        p.setObjectName("muted"); p.setWordWrap(True); hero.layout().addWidget(h); hero.layout().addWidget(p); root.addWidget(hero)
        dev=self.card("01  /  DEVICE CONNECTION"); grid=QGridLayout()
        self.port=QComboBox(); self.port.setMinimumWidth(280)
        self.refresh=QPushButton("↻  Refresh"); self.refresh.clicked.connect(self.refresh_ports)
        self.baud=QComboBox(); self.baud.addItems(["460800","921600","230400","115200"]); self.baud.setCurrentText("460800")
        grid.addWidget(self.field("SERIAL PORT"),0,0); grid.addWidget(self.field("UPLOAD BAUD"),0,1); grid.addWidget(self.field("TARGET"),0,2)
        grid.addWidget(self.port,1,0); grid.addWidget(self.refresh,1,1); grid.addWidget(self.baud,1,2)
        chip=QLabel("ESP32-C3  ·  fixed target"); chip.setObjectName("muted"); grid.addWidget(chip,2,0,1,3); dev.layout().addLayout(grid); root.addWidget(dev)
        plan=self.card("02  /  FLASH PLAN"); row=QHBoxLayout()
        desc=QLabel("Each BIN requires an explicit partition offset."); desc.setObjectName("muted"); row.addWidget(desc); row.addStretch()
        add=QPushButton("＋  Add BIN"); add.setObjectName("primarySmall"); add.clicked.connect(self.add_bin)
        rem=QPushButton("Remove selected"); rem.clicked.connect(self.remove_bin); row.addWidget(add); row.addWidget(rem); plan.layout().addLayout(row)
        self.table=QTableWidget(0,4); self.table.setHorizontalHeaderLabels(["FIRMWARE IMAGE","FLASH ADDRESS","SIZE","SHA-256"])
        self.table.horizontalHeader().setSectionResizeMode(0,QHeaderView.Stretch); self.table.horizontalHeader().setSectionResizeMode(3,QHeaderView.Stretch)
        self.table.verticalHeader().hide(); self.table.setSelectionBehavior(QAbstractItemView.SelectRows); self.table.setEditTriggers(QAbstractItemView.NoEditTriggers)
        plan.layout().addWidget(self.table)
        hint=QLabel("Offsets are never guessed. 0x0 and 0x10000 are examples only; use the exact partition table.")
        hint.setObjectName("hint"); hint.setWordWrap(True); plan.layout().addWidget(hint); root.addWidget(plan)
        write=self.card("03  /  WRITE")
        self.summary=QLabel("No images added."); self.summary.setObjectName("muted"); write.layout().addWidget(self.summary)
        self.bar=QProgressBar(); self.bar.setRange(0,100); self.bar.setValue(0); write.layout().addWidget(self.bar)
        actions=QHBoxLayout(); self.status=QLabel("Ready · device unchanged"); self.status.setObjectName("muted"); actions.addWidget(self.status,1)
        self.flash=QPushButton("FLASH ESP32-C3"); self.flash.setObjectName("primary"); self.flash.clicked.connect(self.start_flash); actions.addWidget(self.flash)
        self.cancel=QPushButton("Cancel"); self.cancel.clicked.connect(self.cancel_flash); self.cancel.setEnabled(False); actions.addWidget(self.cancel); write.layout().addLayout(actions); root.addWidget(write)
        logcard=self.card("ACTIVITY LOG"); self.log=QTextEdit(); self.log.setReadOnly(True); self.log.setMaximumHeight(130); logcard.layout().addWidget(self.log); root.addWidget(logcard)
        foot=QLabel("No full-chip erase  ·  Explicit address plan  ·  Hardware acceptance remains separate")
        foot.setObjectName("footer"); foot.setAlignment(Qt.AlignCenter); root.addWidget(foot); self.setCentralWidget(base); self.refresh_ports()
    @staticmethod
    def field(s):
        x=QLabel(s); x.setObjectName("field"); return x
    @staticmethod
    def card(title):
        f=QFrame(); f.setObjectName("card"); l=QVBoxLayout(f); l.setContentsMargins(17,14,17,15); l.setSpacing(10)
        h=QLabel(title); h.setObjectName("section"); l.addWidget(h); return f
    def log_line(self,s): self.log.append(s)
    def refresh_ports(self):
        old=self.port.currentData(); self.port.clear()
        try:
            from serial.tools import list_ports
            ps=sorted(list_ports.comports(),key=lambda p:p.device)
            for p in ps: self.port.addItem(f"{p.device}  —  {p.description}",p.device)
            if old:
                i=self.port.findData(old)
                if i>=0: self.port.setCurrentIndex(i)
            self.badge.setText("●  DEVICE DETECTED" if ps else "●  NO DEVICE")
            self.log_line(f"Serial scan: {len(ps)} port(s).")
        except Exception as e: self.log_line(f"Serial scan error: {e}")
    def add_bin(self):
        name,_=QFileDialog.getOpenFileName(self,"Select firmware BIN","","Firmware (*.bin)")
        if not name: return
        box=QMessageBox(self); box.setWindowTitle("Flash offset required"); box.setText(f"Exact offset for {Path(name).name}")
        edit=QLineEdit(""); edit.setPlaceholderText("Required: exact vendor/partition-table offset"); edit.setMinimumWidth(340); box.layout().addWidget(edit,1,0,1,box.layout().columnCount())
        box.setStandardButtons(QMessageBox.Ok|QMessageBox.Cancel)
        if box.exec()!=QMessageBox.Ok: return
        try: parse_address(edit.text()); self.images.append((name,edit.text().strip())); self.rebuild()
        except ValueError as e: QMessageBox.warning(self,"Invalid address",str(e))
    def rebuild(self):
        self.table.setRowCount(0)
        try:
            items=make_plan(self.images)
            for x in items:
                r=self.table.rowCount(); self.table.insertRow(r)
                for c,v in enumerate([x.path.name,hex(x.address),f"{x.size:,} bytes",x.sha256[:18]+"…"]):
                    it=QTableWidgetItem(v); it.setToolTip(str(x.path) if c==0 else x.sha256); self.table.setItem(r,c,it)
            self.summary.setText(f"{len(items)} image(s)  ·  {sum(x.size for x in items):,} bytes  ·  no overlaps")
        except ValueError as e: self.summary.setText("Plan needs attention: "+str(e))
    def remove_bin(self):
        rows=self.table.selectionModel().selectedRows()
        if rows: del self.images[rows[0].row()]; self.rebuild()
    def start_flash(self):
        port=self.port.currentData()
        if not port: QMessageBox.warning(self,"No device","Connect ESP32-C3 and refresh ports."); return
        try: plan=make_plan(self.images)
        except ValueError as e: QMessageBox.warning(self,"Invalid plan",str(e)); return
        lines="\n".join(f"{x.path.name} → {hex(x.address)} ({x.size:,} bytes)" for x in plan)
        q=QMessageBox.question(self,"Confirm flash",f"ESP32-C3 on {port}\n\n{lines}\n\nOnly these ranges are overwritten. Full-chip erase is not requested.\n\nContinue?",QMessageBox.Yes|QMessageBox.No,QMessageBox.No)
        if q!=QMessageBox.Yes: return
        self.worker=Writer(port,int(self.baud.currentText()),plan)
        self.worker.line.connect(self.log_line); self.worker.progress.connect(self.bar.setValue); self.worker.done.connect(self.finished)
        self._busy(True); self.bar.setValue(0); self.status.setText("Connecting and writing…"); self.worker.start()
    def cancel_flash(self):
        if self.worker and self.worker.isRunning(): self.worker.cancel(); self.status.setText("Cancellation requested; wait for esptool to exit.")
    def finished(self,ok,message):
        self._busy(False); self.status.setText(message); self.log_line(("SUCCESS: " if ok else "ERROR: ")+message)
        if ok: QMessageBox.information(self,"Flash complete",message)
        else: QMessageBox.critical(self,"Flash failed",message)
    def _busy(self,b):
        for w in (self.port,self.refresh,self.baud,self.flash): w.setEnabled(not b)
        self.cancel.setEnabled(b)
    def closeEvent(self,event):
        if self.worker and self.worker.isRunning(): QMessageBox.warning(self,"Operation active","Wait for esptool to stop."); event.ignore()
        else: event.accept()
def apply_theme(app):
    app.setStyle("Fusion"); app.setFont(QFont("Segoe UI",10))
    app.setStyleSheet("""
    QWidget{background:#10151d;color:#e8edf4}
    QFrame#card{background:#171f2a;border:1px solid #2a3746;border-radius:12px}
    QLabel#brand{font-size:25px;font-weight:800;letter-spacing:3px;color:#f4f8fb}
    QLabel#eyebrow,QLabel#field,QLabel#section{color:#60d5e8;font-size:10px;font-weight:700;letter-spacing:1px}
    QLabel#hero{font-size:23px;font-weight:700;color:white} QLabel#muted{color:#a8b5c4}
    QLabel#hint{color:#e6b66b;font-size:11px} QLabel#badge{color:#e6b66b;background:#302719;border-radius:8px;padding:8px 12px;font-weight:700}
    QLabel#footer{color:#718196;font-size:10px}
    QComboBox,QLineEdit,QTextEdit,QTableWidget{background:#0d131b;border:1px solid #344456;border-radius:7px;padding:8px;selection-background-color:#176d82}
    QHeaderView::section{background:#202c39;color:#9eb1c4;border:0;padding:9px;font-size:10px;font-weight:700}
    QPushButton{background:#263545;border:1px solid #3b5065;border-radius:8px;padding:9px 13px;font-weight:600}
    QPushButton:hover{background:#31475d} QPushButton#primary,QPushButton#primarySmall{background:#087f91;border:1px solid #25c0d1;color:white;font-weight:800}
    QPushButton#primary{padding:12px 22px;min-width:175px} QPushButton:disabled{color:#667587;background:#202a35}
    QProgressBar{border:1px solid #344456;border-radius:6px;background:#0d131b;text-align:center;height:17px}
    QProgressBar::chunk{background:#16a6b8;border-radius:5px}
    """)
def main():
    if "--self-test" in sys.argv:
        app=QApplication([]); apply_theme(app); w=MainWindow()
        assert parse_address("0x10000")==0x10000
        assert w.table.columnCount()==4 and w.flash.text()=="FLASH ESP32-C3"
        print("GUI_SELF_TEST_PASS"); w.close(); return 0
    app=QApplication(sys.argv); apply_theme(app); w=MainWindow(); w.show(); return app.exec()
if __name__=="__main__": raise SystemExit(main())
