# power-board

power-board è il firmware di una scheda con microcontrollore STM32F407VG che controlla due motori in corrente continua.

## Struttura del progetto

- `_app/` contiene l'applicazione che controlla i motori.
- `_boot/` contiene il bootloader che avvia e aggiorna l'applicazione.
- `src/` contiene i sorgenti condivisi, `Drivers/` le librerie STM32 e `tools/` gli script Python.

## Compilazione

Su Windows serve Python 3. Al primo avvio lo script scarica GNU Make e GNU Arm Embedded Toolchain nella cartella `.temp` del progetto. Dalla radice del progetto, installa le dipendenze Python e compila applicazione e bootloader.

```powershell
py -3 -m pip install --target .temp/packages -r tools/requirements-build.txt
py -3 tools/build.py all
```

Su Debian x86-64 servono Python 3, `python3-venv` e GNU Make. La toolchain Arm viene scaricata automaticamente in `.temp`.

```bash
python3 -m venv .venv
. .venv/bin/activate
python -m pip install -r tools/requirements-build.txt
python tools/build.py all
```

Per compilare soltanto l'applicazione usa `py -3 tools/build.py app`. Per il bootloader usa `py -3 tools/build.py boot`.

La build scrive i file ELF, HEX e MAP in `.build/app/` e `.build/boot/`, con i file intermedi nelle rispettive sottocartelle `obj/`. La build dell'applicazione genera anche i file BIN e il pacchetto di aggiornamento `.build/app/_drive.zip`.

GitHub Actions compila BOOT e APP a ogni push. Quando si invia un tag, una build riuscita pubblica una release con lo ZIP chiamato `<SW_VERSION_STR>.zip`, usando il valore definito in `_app/system.h`.

