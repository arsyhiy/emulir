#!/usr/bin/env python3
"""Teletyper console for the Altair UART TCP bridge (127.0.0.1:8765)."""

import argparse
import select
import socket
import threading
import time
import tkinter as tk
from pathlib import Path
from tkinter import filedialog, messagebox, ttk

HOST = "127.0.0.1"
PORT = 8765


class Teletyper:
    def __init__(self, root: tk.Tk, host: str, port: int) -> None:
        self.root = root
        self.host = host
        self.port = port
        self.connection: socket.socket | None = None
        self.connected = threading.Event()
        self.stop_event = threading.Event()
        self.window = tk.Frame(root, padx=8, pady=8)
        self.window.pack(fill="both", expand=True)
        self.output = tk.Text(self.window, width=80, height=24, wrap="word", state="disabled")
        self.output.pack(fill="both", expand=True)
        controls = ttk.Frame(self.window)
        controls.pack(fill="x", pady=(8, 0))
        self.status = tk.StringVar(value=f"Disconnected — connect to {host}:{port}")
        ttk.Label(controls, textvariable=self.status).pack(side="left", expand=True, anchor="w")
        ttk.Button(controls, text="Connect", command=self.connect).pack(side="left", padx=4)
        ttk.Button(controls, text="Load paper tape…", command=self.load_tape).pack(side="left")
        self.entry = ttk.Entry(self.window)
        self.entry.pack(fill="x", pady=(8, 0))
        self.entry.bind("<KeyPress>", self.send_key)
        self.entry.focus_set()
        self.root.protocol("WM_DELETE_WINDOW", self.close)
        self.root.after(50, self.poll_output)

    def connect(self) -> None:
        if self.connected.is_set():
            return
        try:
            self.connection = socket.create_connection((self.host, self.port), timeout=2)
            self.connection.setblocking(True)
        except OSError as error:
            messagebox.showerror("Teletyper", f"Cannot connect to Altair UART: {error}")
            return
        self.connected.set()
        self.status.set(f"Connected — RS-232 data, {self.host}:{self.port}")

    def _send(self, data: bytes) -> None:
        connection = self.connection
        if not self.connected.is_set() or connection is None:
            return
        try:
            connection.sendall(data)
        except OSError as error:
            self.status.set(f"Connection lost: {error}")
            self.connected.clear()

    def send_key(self, event: tk.Event) -> str | None:
        if event.keysym in ("Return", "KP_Enter"):
            self._send(b"\r")
            return "break"
        if event.keysym == "BackSpace":
            self._send(b"\x08")
            return "break"
        if event.char and event.char.isprintable():
            self._send(event.char.encode("ascii", errors="replace"))
        return None

    def load_tape(self) -> None:
        filename = filedialog.askopenfilename(
            title="Select paper tape image",
            filetypes=(("Binary/program files", "*.bin *.hex *.txt *.com"), ("All files", "*")),
        )
        if not filename:
            return
        try:
            data = Path(filename).read_bytes()
        except OSError as error:
            messagebox.showerror("Teletyper", f"Cannot read selected file: {error}")
            return
        if not self.connected.is_set():
            messagebox.showerror("Teletyper", "Connect to Altair before loading a paper tape.")
            return
        threading.Thread(target=self.transmit_tape, args=(data,), daemon=True).start()
        self.status.set(f"Sending paper tape: {Path(filename).name} ({len(data)} bytes)")

    def transmit_tape(self, data: bytes) -> None:
        # Raw serial byte stream; a short inter-byte interval prevents overrunning
        # the emulated 8080 polling loop. ASCII hex tapes are transmitted as-is.
        for offset in range(0, len(data), 64):
            if self.stop_event.is_set() or not self.connected.is_set():
                break
            self._send(data[offset : offset + 64])
            time.sleep(0.01)
        self.root.after(0, lambda: self.status.set("Tape transmission finished"))

    def poll_output(self) -> None:
        connection = self.connection
        if connection is not None and self.connected.is_set():
            try:
                readable, _, _ = select.select([connection], [], [], 0)
                if readable:
                    data = connection.recv(4096)
                    if not data:
                        self.connected.clear()
                        self.status.set("Disconnected")
                    else:
                        self.output.configure(state="normal")
                        self.output.insert("end", data.decode("ascii", errors="replace"))
                        self.output.see("end")
                        self.output.configure(state="disabled")
            except OSError as error:
                self.connected.clear()
                self.status.set(f"Connection lost: {error}")
        self.root.after(50, self.poll_output)

    def close(self) -> None:
        self.stop_event.set()
        if self.connection is not None:
            self.connection.close()
        self.root.destroy()


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--host", default=HOST, help="Altair serial bridge host (default: %(default)s)")
    parser.add_argument("--port", type=int, default=PORT, help="Altair serial bridge port (default: %(default)s)")
    args = parser.parse_args()
    root = tk.Tk()
    root.title("Altair Teletyper")
    Teletyper(root, args.host, args.port)
    root.mainloop()


if __name__ == "__main__":
    main()
