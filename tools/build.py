#!/usr/bin/env python3
"""Compile DRIVE and create the APP update images."""

import argparse
from binascii import crc_hqx
from datetime import datetime
import hashlib
from io import BytesIO
import os
from pathlib import Path
import platform
import shutil
import struct
import subprocess
import sys
from tempfile import NamedTemporaryFile, TemporaryDirectory
from urllib.parse import urlsplit
from urllib.request import urlopen
from zipfile import ZipFile

FLASH_START = 0x08020000
FLASH_END = 0x08100000
HEADER_SIZE = 0x200
BLOCK_SIZE = 128
FLASH_INFO = struct.Struct("<H2xIIH")
TOOLS_DIR = Path(__file__).resolve().parent
PROJECT_DIR = TOOLS_DIR.parent
BUILD_ROOT = PROJECT_DIR / ".build"
TEMP_DIR = PROJECT_DIR / ".temp"
if sys.pycache_prefix is None:
    sys.pycache_prefix = str(TEMP_DIR / "pycache")
APP_START = FLASH_START + HEADER_SIZE
TOOLCHAIN_NAME = "gcc-arm-none-eabi-9-2020-q2-update-win32"
TOOLCHAIN_URL = f"https://developer.arm.com/-/media/Files/downloads/gnu-rm/9-2020q2/{TOOLCHAIN_NAME}.zip"
TOOLCHAIN_SHA256 = "49d6029ecd176deaa437a15b3404f54792079a39f3b23cb46381b0e6fbbe9070"
MAKE_NAME = "xpack-windows-build-tools-4.4.1-3"
MAKE_URL = f"https://github.com/xpack-dev-tools/windows-build-tools-xpack/releases/download/v4.4.1-3/{MAKE_NAME}-win32-x64.zip"
MAKE_SHA256 = "113d4dfdbbc56dc9b865c9f75d38cd0da82f0d7094187e6f7a803fe6eef1d218"
LINUX_TOOLCHAIN = "gcc-arm-none-eabi-9-2020-q2-update"
LINUX_ARCHIVE = f"{LINUX_TOOLCHAIN}-x86_64-linux.tar.bz2"
LINUX_URL = f"https://developer.arm.com/-/media/Files/downloads/gnu-rm/9-2020q2/{LINUX_ARCHIVE}"
LINUX_SHA256 = "5adc2ee03904571c2de79d5cfc0f7fe2a5c5f54f44da5b645c17ee57b217f11f"
INSTALLING = ".installing"
# Legacy UTdrive package password.
UPDATE_PASSWORD = b'jkhfsdkjfkjdsnfu823324u28hrjkejnfkjnwefjkn2908o3uj2lknejwnowie'


def _validate_image(data, path):
    if not HEADER_SIZE + BLOCK_SIZE <= len(data) <= FLASH_END - FLASH_START or len(data) % BLOCK_SIZE:
        raise ValueError(f"{path}: dimensione immagine DRIVE non valida")
    header_crc, _, size, program_crc = FLASH_INFO.unpack_from(data)
    if (size != len(data) - HEADER_SIZE or header_crc != crc_hqx(data[2:HEADER_SIZE], 0)
            or program_crc != crc_hqx(data[HEADER_SIZE:], 0)):
        raise ValueError(f"{path}: intestazione o CRC non valido, usare _drive_full.bin")
    stack, reset = struct.unpack_from("<II", data, HEADER_SIZE)
    app_address = FLASH_START + HEADER_SIZE
    if not (0x20000000 < stack <= 0x20020000 and not stack % 8 and reset & 1
            and app_address <= reset < app_address + size):
        raise ValueError(f"{path}: vettori APP fuori intervallo")


def firmware_image(path):
    data = path.read_bytes()
    _validate_image(data, path)
    return data


def build_firmware_image(payload, source):
    if not 8 <= len(payload) <= FLASH_END - FLASH_START - HEADER_SIZE:
        raise ValueError(f"{source}: dimensione binario APP non valida")
    payload += b"\xff" * (-len(payload) % BLOCK_SIZE)
    # Preserve the local-time timestamp used by the legacy image format.
    timestamp = int((datetime.now() - datetime(1970, 1, 1)).total_seconds())
    header = bytearray(HEADER_SIZE)
    FLASH_INFO.pack_into(header, 0, 0, timestamp, len(payload), crc_hqx(payload, 0))
    struct.pack_into("<H", header, 0, crc_hqx(header[2:], 0))
    image = bytes(header) + payload
    _validate_image(image, source)
    return image


def download_archive(url, archive):
    filename = Path(urlsplit(url).path).name
    print(f"Download {filename}\n{url}", flush=True)
    digest = hashlib.sha256()
    downloaded = 0
    interactive = sys.stdout.isatty()
    with urlopen(url, timeout=120) as response, archive.open("wb") as output:
        length = response.headers.get("Content-Length", "")
        total = int(length) if length.isdigit() else 0
        try:
            while chunk := response.read(256 * 1024):
                output.write(chunk)
                digest.update(chunk)
                downloaded += len(chunk)
                if interactive:
                    if total:
                        percent = min(100, downloaded * 100 // total)
                        filled = percent * 30 // 100
                        progress = f"[{'#' * filled}{'-' * (30 - filled)}] {percent:3d}%"
                        progress += f"  {downloaded / 1048576:.1f}/{total / 1048576:.1f} MiB"
                    else:
                        progress = f"Scaricati {downloaded / 1048576:.1f} MiB"
                    print(f"\r{progress}", end="", flush=True)
        finally:
            if interactive:
                print()
    if not interactive:
        print(f"Scaricati {downloaded / 1048576:.1f} MiB", flush=True)
    return digest.hexdigest()


def install_windows_tool(source, destination):
    try:
        source.replace(destination)
    except PermissionError:
        print(f"Rinomina non disponibile. Copia di {destination.name}...", flush=True)
        destination.mkdir()
        marker = destination / INSTALLING
        marker.touch()
        shutil.copytree(source, destination, dirs_exist_ok=True)
        marker.unlink()


def build_environment():
    env = os.environ.copy()
    if sys.platform.startswith("linux"):
        if platform.machine() not in ("x86_64", "amd64"):
            raise OSError("La toolchain Linux automatica richiede un sistema x86_64.")
        make = shutil.which("make", path=env.get("PATH"))
        if not make:
            raise FileNotFoundError("GNU Make non trovato. Su Debian installare il pacchetto make.")
        toolchain = TEMP_DIR / LINUX_TOOLCHAIN
        tool_bin = toolchain / "bin"
        executables = ("arm-none-eabi-gcc", "arm-none-eabi-objcopy", "arm-none-eabi-size")
        if not all((tool_bin / name).is_file() for name in executables):
            tar = shutil.which("tar", path=env.get("PATH"))
            if not tar:
                raise FileNotFoundError("tar non trovato. Su Debian installare il pacchetto tar.")
            toolchain.parent.mkdir(parents=True, exist_ok=True)
            with TemporaryDirectory(prefix="gcc-download-", dir=toolchain.parent) as temp:
                temp = Path(temp)
                archive = temp / LINUX_ARCHIVE
                if download_archive(LINUX_URL, archive) != LINUX_SHA256:
                    raise ValueError("Checksum SHA-256 della toolchain Linux non valido")
                extracted = temp / "extracted"
                extracted.mkdir()
                subprocess.run([tar, "-xjf", str(archive), "-C", str(extracted),
                                "--no-same-owner", "--no-same-permissions"], check=True, env=env)
                unpacked = extracted / LINUX_TOOLCHAIN
                if not all((unpacked / "bin" / name).is_file() for name in executables):
                    raise ValueError("Archivio toolchain Linux incompleto")
                if toolchain.exists():
                    shutil.rmtree(toolchain)
                unpacked.replace(toolchain)
        env["PATH"] = str(tool_bin) + os.pathsep + env.get("PATH", "")
        return make, env
    if sys.platform != "win32":
        raise OSError("Sistema operativo non supportato: usare Windows o Linux.")
    make_dir = TEMP_DIR / MAKE_NAME
    make = make_dir / "bin" / "make.exe"
    if not make.is_file() or (make_dir / INSTALLING).exists():
        if os.name != "nt":
            raise OSError("Il download automatico di GNU Make è disponibile su Windows.")
        make_dir.parent.mkdir(parents=True, exist_ok=True)
        with TemporaryDirectory(prefix="make-download-", dir=make_dir.parent) as temp:
            temp = Path(temp)
            archive = temp / "make.zip"
            if download_archive(MAKE_URL, archive) != MAKE_SHA256:
                raise ValueError("Checksum SHA-256 di GNU Make non valido")
            extracted = temp / "extracted"
            with ZipFile(archive) as source:
                source.extractall(extracted)
            candidates = list(extracted.glob("*/bin/make.exe"))
            if len(candidates) != 1:
                raise ValueError("Archivio GNU Make incompleto")
            if make_dir.exists():
                shutil.rmtree(make_dir)
            install_windows_tool(candidates[0].parent.parent, make_dir)
    toolchain = TEMP_DIR / TOOLCHAIN_NAME
    tool_bin = toolchain / "bin"
    executables = ("arm-none-eabi-gcc.exe", "arm-none-eabi-objcopy.exe", "arm-none-eabi-size.exe", "arm-none-eabi-gdb.exe")
    if (toolchain / INSTALLING).exists() or not all((tool_bin / name).is_file() for name in executables):
        if os.name != "nt":
            raise OSError("Il download automatico della toolchain è disponibile su Windows.")
        toolchain.parent.mkdir(parents=True, exist_ok=True)
        with TemporaryDirectory(prefix="gcc-download-", dir=toolchain.parent) as temp:
            temp = Path(temp)
            archive = temp / "toolchain.zip"
            if download_archive(TOOLCHAIN_URL, archive) != TOOLCHAIN_SHA256:
                raise ValueError("Checksum SHA-256 della toolchain non valido")
            extracted = temp / "extracted"
            with ZipFile(archive) as source:
                source.extractall(extracted)
            if not all((extracted / "bin" / name).is_file() for name in executables):
                raise ValueError("Archivio toolchain incompleto")
            if toolchain.exists():
                shutil.rmtree(toolchain)
            install_windows_tool(extracted, toolchain)
    env["PATH"] = os.pathsep.join((str(tool_bin), str(make.parent), env.get("PATH", "")))

    tools = {name: shutil.which(name, path=env["PATH"]) for name in (
        "make", "arm-none-eabi-gcc", "arm-none-eabi-objcopy", "arm-none-eabi-size"
    )}
    missing = ", ".join(name for name, executable in tools.items() if not executable)
    if missing:
        raise FileNotFoundError(f"Strumenti di build mancanti ({missing}).")

    return tools["make"], env


def write_artifact(path, data):
    # Stage beside the destination to inherit the build directory's permissions.
    temporary = NamedTemporaryFile(dir=path.parent, prefix=f".{path.name}-", delete=False)
    staged = Path(temporary.name)
    try:
        with temporary:
            temporary.write(data)
        staged.replace(path)
    finally:
        staged.unlink(missing_ok=True)


def package_app(build_dir):
    if sys.platform == "win32":
        packages = TEMP_DIR / "packages"
        # Older checkouts may still have the dependencies installed here.
        if not packages.is_dir():
            packages = TOOLS_DIR / "packages"
        sys.path.insert(0, str(packages))
    from intelhex import IntelHex, IntelHexError
    import pyzipper

    hex_path = build_dir / "_drive.hex"
    try:
        firmware = IntelHex(str(hex_path))
    except IntelHexError as exc:
        raise ValueError(f"{hex_path}: {exc}") from exc

    segments = [(max(start, APP_START), min(stop, FLASH_END)) for start, stop in firmware.segments()
                if start < FLASH_END and stop > APP_START]
    if not segments:
        raise ValueError(f"{hex_path}: nessun dato nell'area APP")

    # The legacy pipeline padded occupied blocks with FF and left whole gaps at zero.
    blocks = [(start - start % BLOCK_SIZE, stop + (-stop % BLOCK_SIZE))
              for start, stop in segments]
    payload = bytearray(max(stop for _, stop in blocks) - APP_START)
    firmware.padding = 0xff
    for start, stop in blocks:
        payload[start - APP_START:stop - APP_START] = firmware.tobinstr(start=start, end=stop - 1)

    image = build_firmware_image(bytes(payload), hex_path)
    payload = image[HEADER_SIZE:]

    update_zip = BytesIO()
    with pyzipper.AESZipFile(update_zip, "w", compression=pyzipper.ZIP_DEFLATED) as archive:
        archive.setpassword(UPDATE_PASSWORD)
        archive.setencryption(pyzipper.WZ_AES, nbits=256)
        archive.writestr("update", payload)

    artifacts = (
        ("_drive.bin", payload),
        ("_drive.zip", update_zip.getvalue()),
        ("_drive_full.bin", image),
    )
    for name, data in artifacts:
        write_artifact(build_dir / name, data)
        print(f"Creato {build_dir.relative_to(PROJECT_DIR) / name}")


def main():
    parser = argparse.ArgumentParser(description="Compila DRIVE e genera i pacchetti APP")
    parser.add_argument("target", nargs="?", choices=("app", "boot", "all"), default="app")
    parser.add_argument("-j", "--jobs", type=int, default=4, help="Compilazioni in parallelo")
    parser.add_argument("-B", "--rebuild", action="store_true", help="Ricompila tutti i sorgenti")
    args = parser.parse_args()
    if args.jobs < 1:
        parser.error("--jobs deve essere maggiore di zero")

    targets = ("boot", "app") if args.target == "all" else (args.target,)
    try:
        make, env = build_environment()
        for target in targets:
            build_dir = BUILD_ROOT / target
            (build_dir / "obj").mkdir(parents=True, exist_ok=True)
            command = [make, "-j", str(args.jobs), "-f", f"Makefile_{target}.mk"]
            if args.rebuild:
                command.append("-B")
            subprocess.run(command, cwd=PROJECT_DIR, env=env, check=True)
            if target == "app":
                package_app(build_dir)
    except subprocess.CalledProcessError as exc:
        return exc.returncode
    except ImportError as exc:
        target_dir = " --target .temp/packages" if sys.platform == "win32" else ""
        parser.exit(1, f"Dipendenza APP mancante ({exc.name}). Eseguire dalla radice:\n"
                       f"{sys.executable} -m pip install{target_dir} -r tools/requirements-build.txt\n")
    except (OSError, ValueError) as exc:
        parser.exit(1, f"Errore: {exc}\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
