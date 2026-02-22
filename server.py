#!/usr/bin/env python3
"""ESPHand bridge — streams IMU, finger encoders, and button to browser via WebSocket."""

import asyncio
import json
import threading
import webbrowser
from http.server import HTTPServer, SimpleHTTPRequestHandler
from pathlib import Path

import time

import serial
import websockets

SERIAL_PORT = "/dev/cu.usbserial-0001"
BAUD_RATE   = 115200
WS_PORT     = 8765
HTTP_PORT   = 8080

clients     = set()
last_quat   = [1.0, 0.0, 0.0, 0.0]
last_enc1   = 0
last_enc2   = 0
last_button = 0
ser         = None


def read_serial(loop):
    global last_quat, last_enc1, last_enc2, last_button, ser
    while True:
        try:
            ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=1)
            print(f"Serial open: {SERIAL_PORT}")
            break
        except serial.SerialException as e:
            print(f"Serial unavailable, retrying… ({e})")
            time.sleep(1)
    while True:
        raw = ser.readline().decode(errors="replace").strip()
        if not raw:
            continue

        if raw.startswith("Q,"):
            try:
                last_quat = list(map(float, raw[2:].split(",")))
                asyncio.run_coroutine_threadsafe(
                    broadcast(json.dumps({"quat": last_quat})), loop)
            except ValueError:
                pass

        elif raw.startswith("E1,"):
            try:
                last_enc1 = int(raw[3:])
                asyncio.run_coroutine_threadsafe(
                    broadcast(json.dumps({"enc1": last_enc1})), loop)
            except ValueError:
                pass

        elif raw.startswith("E2,"):
            try:
                last_enc2 = int(raw[3:])
                asyncio.run_coroutine_threadsafe(
                    broadcast(json.dumps({"enc2": last_enc2})), loop)
            except ValueError:
                pass

        elif raw.startswith("B,"):
            try:
                last_button = int(raw[2:])
                asyncio.run_coroutine_threadsafe(
                    broadcast(json.dumps({"button": last_button})), loop)
            except ValueError:
                pass

        elif raw.startswith("S,"):
            msg = raw[2:]
            print(f"  ESP32: {msg}")
            asyncio.run_coroutine_threadsafe(
                broadcast(json.dumps({"status": msg})), loop)


async def broadcast(msg):
    dead = set()
    for ws in set(clients):
        try:
            await ws.send(msg)
        except Exception:
            dead.add(ws)
    clients.difference_update(dead)


async def ws_handler(websocket):
    clients.add(websocket)
    # Send the current state to the newly connected client
    await websocket.send(json.dumps({"quat":   last_quat}))
    await websocket.send(json.dumps({"enc1":   last_enc1}))
    await websocket.send(json.dumps({"enc2":   last_enc2}))
    await websocket.send(json.dumps({"button": last_button}))
    try:
        async for _ in websocket:
            pass
    finally:
        clients.discard(websocket)


class StaticHandler(SimpleHTTPRequestHandler):
    def __init__(self, *a, **kw):
        super().__init__(*a, directory=str(Path(__file__).parent / "web"), **kw)

    def log_message(self, *_):
        pass


async def main():
    loop = asyncio.get_running_loop()
    threading.Thread(target=read_serial, args=(loop,), daemon=True).start()
    http_server = HTTPServer(("", HTTP_PORT), StaticHandler)
    threading.Thread(target=http_server.serve_forever, daemon=True).start()

    print(f"  Web UI  →  http://localhost:{HTTP_PORT}")
    webbrowser.open(f"http://localhost:{HTTP_PORT}")

    async with websockets.serve(ws_handler, "localhost", WS_PORT):
        await asyncio.Future()


asyncio.run(main())
