"""Pretends to be a unit in Wi-Fi mode, to try web/index.html without hardware.

Usage: python test/fake_unit.py [--usb]
Then open http://localhost:8770. With --usb it is http://localhost:8771, without the API, so the page offers the USB cable.
It has no password, and it checks less than the firmware does.
"""
import json
import math
import pathlib
import sys
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

PAGE = pathlib.Path(__file__).resolve().parent.parent / "web" / "index.html"
SETTINGS = {"name": "presence", "network": "wifi", "room_hold_s": 30, "close_enabled": 1, "close_cm": 100, "close_on_s": 3,
            "close_off_s": 30, "radar_step_cm": 50, "range_cm": 700, "ignore_from_cm": 450, "ignore_to_cm": 520,
            "move_threshold": 40, "still_threshold": 30, "radar_bluetooth": 0, "heat_factor": 0.08, "temp_offset_c": 0,
            "wifi_ssid": "Example network"}
start = time.time()
late = {}
password_set = [True]


def status():
    still = int(240 + 180 * math.sin(time.time() / 6))
    return {"ok": True, "fw": "fake", "name": SETTINGS["name"], "uptime_s": int(time.time() - start), "room": True,
            "close": still < SETTINGS["close_cm"], "moving_cm": 0, "still_cm": still, "temp_c": 20.4, "humidity": 48.1,
            "lux": 12.0, "co2_ppm": None, "temp_raw_c": 22.1, "humidity_raw": 43.3, "chip_c": 44.0,
            "modules": ["ld2412", "sht41", "bh1750"], "faults": ["heat"], "network": SETTINGS["network"], "paired": False,
            "online": True, "address": "presence-ab0c", "ip": "192.0.2.10", "own_wifi": False}


def learned():
    late.clear()
    late.update({"ok": True, "pending": True})
    time.sleep(3)
    SETTINGS["close_cm"] = 135
    late.clear()
    late.update({"ok": True, "key": "close_cm", "value": 135, "restart": False})


class Handler(BaseHTTPRequestHandler):
    def reply(self, doc, code=200):
        self.send(json.dumps(doc).encode(), "application/json", code)

    def send(self, body, kind, code=200):
        self.send_response(code)
        self.send_header("Content-Type", kind)
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        if self.path == "/":
            return self.send(PAGE.read_bytes(), "text/html; charset=utf-8")
        if "--usb" not in sys.argv:
            if self.path == "/api/status":
                return self.reply(status())
            if self.path == "/api/settings":
                return self.reply({"ok": True, "settings": SETTINGS, "wifi_password_set": password_set[0]})
            if self.path == "/api/result":
                return self.reply(late)
        self.send(b"Not found", "text/plain", 404)

    def do_POST(self):
        body = json.loads(self.rfile.read(int(self.headers["Content-Length"])))
        if self.path == "/api/settings":
            if float(body.get("close_cm", 100)) > 300:
                return self.reply({"ok": False, "error": "range", "message": "close_cm must be 30 to 300"}, 400)
            if "wifi_password" in body:
                password_set[0] = bool(body["wifi_password"])
            SETTINGS.update({k: v for k, v in body.items() if "password" not in k})
            return self.reply({"ok": True, "restart": "name" in body})
        if body["command"] == "learn close":
            threading.Thread(target=learned, daemon=True).start()
            return self.reply({"ok": True, "pending": True}, 202)
        self.reply({"ok": True, "restart": True})

    def log_message(self, *_):
        pass


if __name__ == "__main__":
    ThreadingHTTPServer(("127.0.0.1", 8770 if "--usb" not in sys.argv else 8771), Handler).serve_forever()
