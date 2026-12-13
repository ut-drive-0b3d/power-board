#!/usr/bin/env python3
"""Use the DRIVE HOST_COMM protocol over USART3."""

import argparse
from binascii import crc_hqx
from pathlib import Path
import struct
import sys
import time

if sys.pycache_prefix is None:
    sys.pycache_prefix = str(Path(__file__).resolve().parents[1] / ".temp" / "pycache")

from build import BLOCK_SIZE, BUILD_ROOT, FLASH_START, firmware_image

MAX_PAYLOAD = 248
DEFAULT_IMAGE = BUILD_ROOT / "app" / "_drive_full.bin"

STATUS = 0x08
INFO = 0x0A
RESET = 0x0B
FLASH_WRITE = 0x42
FLASH_ADDRESS = 0x45
FLASH_ERASE = 0x48
FLASH_RUN = 0x49


class ProtocolError(Exception):
    pass


def frame(command, payload=b""):
    data = bytes((len(payload), command)) + payload
    return data + crc_hqx(data, 0).to_bytes(2, "big")


def read_exact(port, size, deadline):
    data = bytearray()
    while len(data) < size and time.monotonic() < deadline:
        data.extend(port.read(size - len(data)))
    if len(data) != size:
        raise TimeoutError("Risposta HOST_COMM incompleta")
    return bytes(data)


def request(port, command, payload=b"", *, timeout=1):
    port.write(frame(command, payload))
    deadline = time.monotonic() + timeout
    header = read_exact(port, 2, deadline)
    length, reply = header
    if length > MAX_PAYLOAD:
        raise ProtocolError("Lunghezza risposta HOST_COMM non valida")
    data = read_exact(port, length + 2, deadline)
    if crc_hqx(header + data, 0):
        raise ProtocolError("CRC risposta HOST_COMM non valido")
    if reply == (command | 0x80):
        raise ProtocolError(f"Comando HOST_COMM 0x{command:02X} rifiutato")
    if reply != command:
        raise ProtocolError(f"Risposta HOST_COMM inattesa: 0x{reply:02X}")
    return data[:-2]


def device_info(port):
    status = request(port, STATUS, timeout=0.35)
    info = request(port, INFO, timeout=0.35)
    if len(status) != 2 or len(info) != 12:
        raise ProtocolError("Risposta di identificazione DRIVE non valida")
    boot = bool(status[0] & 8)
    version = info[1:].decode("ascii", errors="replace")
    if not version.startswith("BRA" if boot else "DRF"):
        raise ProtocolError(f"Firmware DRIVE non riconosciuto: {version}")
    return boot, version


def connect(serial, name, *, boot=None, timeout=15):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        port = None
        try:
            port = serial.Serial(name, 115200, timeout=0.1, write_timeout=1)
            port.reset_input_buffer()
            mode, version = device_info(port)
            if boot is None or boot == mode:
                return port, mode, version
        except (serial.SerialException, TimeoutError, ProtocolError):
            pass
        if port is not None:
            port.close()
        time.sleep(0.25)
    firmware = "DRIVE" if boot is None else ("BOOT" if boot else "APP")
    raise TimeoutError(f"{firmware} non risponde su {name}")


def flash(port, image):
    if request(port, FLASH_ERASE, struct.pack("<I", len(image)), timeout=30) != b"\x00":
        raise ProtocolError("Cancellazione dell'area APP fallita")
    if request(port, FLASH_ADDRESS, struct.pack("<I", FLASH_START)) != b"\x00":
        raise ProtocolError("Indirizzo APP rifiutato")
    for offset in range(0, len(image), BLOCK_SIZE):
        block = image[offset:offset + BLOCK_SIZE]
        if request(port, FLASH_WRITE, block, timeout=2) != b"\x00":
            raise ProtocolError(f"Scrittura fallita a 0x{FLASH_START + offset:08X}")
        if not (offset + BLOCK_SIZE) % 4096 or offset + BLOCK_SIZE == len(image):
            print(f"Scritti {offset + BLOCK_SIZE}/{len(image)} byte", flush=True)
    if request(port, FLASH_RUN, timeout=3) != b"":
        raise ProtocolError("Risposta di fine programmazione non valida")


def main(argv=None):
    parser = argparse.ArgumentParser(description="HOST_COMM per DRIVE via USART3")
    parser.add_argument("port", help="Porta seriale, per esempio COM7")
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("info", help="Legge la versione APP o BOOT")
    update = commands.add_parser("update", help="Programma l'immagine APP tramite BOOT")
    update.add_argument("image", nargs="?", type=Path, default=DEFAULT_IMAGE)
    args = parser.parse_args(argv)
    try:
        import serial
    except ImportError:
        parser.exit(1, "Installa pyserial con: py -m pip install pyserial\n")

    try:
        image = firmware_image(args.image) if args.command == "update" else None
        port, boot, version = connect(serial, args.port)
        with port:
            print(f"{'BOOT' if boot else 'APP'} {version} su {args.port}", flush=True)
            if image is None:
                return 0
            if boot:
                flash(port, image)
            else:
                port.write(frame(RESET))
                try:
                    port.flush()
                except serial.SerialException:
                    pass
        if not boot:
            port, _, version = connect(serial, args.port, boot=True)
            with port:
                print(f"BOOT {version} su {args.port}", flush=True)
                flash(port, image)
        port, _, version = connect(serial, args.port, boot=False)
        with port:
            print(f"Aggiornamento completato. APP {version} su {args.port}")
    except (OSError, ValueError, ProtocolError) as exc:
        print(f"Errore: {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
