# Development setup

What you need to build and flash the firmware, run the Workbench, and run the same checks as CI, on Windows, Linux and macOS.

You don't need everything. Pick the rows for what you want to do:

| To… | You need |
|---|---|
| Build and flash the firmware | Git, PlatformIO, USB-serial driver (Windows only, if not automatic) |
| Run the firmware unit tests | PlatformIO and a host C++ compiler |
| Use the Workbench | Chrome or Edge, Python 3 (or any static web server) |
| Run formatting and lint checks | uv, Node.js ≥ 20.19, Bash |
| Run the end-to-end check (`tools/poc_check.py`) | uv (fetches Python, `hidapi` and `pyserial`) |

Tested so far on macOS only. The Windows and Linux steps follow each tool's own instructions but have not been tried on this project yet; corrections are welcome.

## What each tool is for

- **[Git](https://git-scm.com/)**: get the code. On Windows it also provides Git Bash, which runs `scripts/check.sh`.
- **[PlatformIO](https://platformio.org/)**: builds, flashes and monitors the firmware, and runs the unit tests. Use either the VS Code extension ("PlatformIO IDE") or PlatformIO Core on the command line. The first build downloads the ESP32 toolchain and Arduino core (pinned in `platformio.ini`), which takes a while and several hundred MB.
- **[uv](https://docs.astral.sh/uv/)**: runs the pinned Python-packaged tools (clang-format, cppcheck, ruff, PlatformIO) without installing them globally, and fetches a Python for them.
- **[Node.js](https://nodejs.org/)** 20.19 or newer (22 LTS recommended): Prettier and ESLint, installed with `npm ci`.
- **Host C++ compiler**: only for `pio test -e native`, which compiles the tests for your computer rather than the ESP32.
- **Chrome or Edge** on a desktop: the Workbench uses Web Serial and Web Bluetooth, which Firefox and Safari don't support.

## macOS

```sh
xcode-select --install          # Git and the C++ compiler (clang), if not already installed
brew install uv node            # with Homebrew (https://brew.sh)
uv tool install platformio      # puts `pio` on your PATH
```

- **USB-serial driver:** none needed. macOS has a built-in driver for the CH340 on the "COM" port, which appears as `/dev/cu.usbserial-*`. The native "USB" port in download mode appears as `/dev/cu.usbmodem*`. See the [hardware inventory](hardware-inventory.md) for a known problem with *reading* flash over "COM".
- **Bluetooth:** allow your terminal (and Chrome) to use Bluetooth when macOS asks, in System Settings → Privacy & Security → Bluetooth.
- Opening "COM" restarts the board.

## Linux

Debian and Ubuntu shown; use your distribution's equivalents elsewhere.

```sh
sudo apt install git curl build-essential           # build-essential: gcc/g++ for the native tests
curl -LsSf https://astral.sh/uv/install.sh | sh     # uv; or see the uv docs for other methods
uv tool install platformio
```

- **Node.js:** distribution packages are often older than 20.19. Check with `node --version`; if it's too old, install the current LTS with [nvm](https://github.com/nvm-sh/nvm), [fnm](https://github.com/Schniz/fnm) or [NodeSource](https://github.com/nodesource/distributions).
- **Serial port access:** add yourself to the group that owns serial ports, then log out and in again:

  ```sh
  sudo usermod -aG dialout "$USER"      # "uucp" on Arch-based distributions
  ```

- **PlatformIO udev rules**, so flashing and the native "USB" port work without root:

  ```sh
  curl -fsSL https://raw.githubusercontent.com/platformio/platformio-core/develop/platformio/assets/system/99-platformio-udev.rules \
    | sudo tee /etc/udev/rules.d/99-platformio-udev.rules
  sudo udevadm control --reload-rules && sudo udevadm trigger
  ```

- **Ports:** "COM" (CH340) appears as `/dev/ttyUSB0`; the native "USB" port in download mode as `/dev/ttyACM0`. Use these in place of the macOS names in the firmware README.
- **CH340 disappears straight after plugging in:** on some Ubuntu releases the `brltty` (braille display) service claims CH340 adapters. If you don't use a braille display, `sudo apt remove brltty`.
- **Gamepad tests:** `evtest` and `jstest` (packages `evtest`, `joystick`) show the gamepad's buttons and axes. `poc_check.py` reads HID reports through hidraw, which may need a udev rule or `sudo` for your user to open the device.
- **Web Bluetooth** in Chrome on Linux needs BlueZ and may need `chrome://flags/#enable-experimental-web-platform-features`; `chrome://bluetooth-internals` helps when it doesn't find the board.

## Windows

In PowerShell, with [winget](https://learn.microsoft.com/windows/package-manager/winget/):

```powershell
winget install Git.Git astral-sh.uv OpenJS.NodeJS.LTS
uv tool install platformio
```

Open a new terminal afterwards so the new PATH entries apply.

- **Running the checks:** `scripts/check.sh` is a Bash script. Run it from **Git Bash**: `bash scripts/check.sh`.
- **Native unit tests need a C++ compiler on PATH**, which Windows doesn't have by default. One option is [MSYS2](https://www.msys2.org/) (`winget install MSYS2.MSYS2`), then in the MSYS2 UCRT64 shell `pacman -S mingw-w64-ucrt-x86_64-gcc`, and add `C:\msys64\ucrt64\bin` to your PATH. Check with `g++ --version` in a new terminal. Only the unit tests need this; building the firmware doesn't.
- **USB-serial driver:** Windows 10 and 11 usually install the CH340 driver automatically. If the board shows up in Device Manager without a COM port, install WCH's CH341SER driver from [wch-ic.com](https://www.wch-ic.com/downloads/CH341SER_EXE.html).
- **Ports:** both "COM" and the native "USB" port appear as `COM3`, `COM4` and so on. Device Manager → Ports shows which is which ("USB-SERIAL CH340" is "COM"). Use these in place of the macOS names in the firmware README, for example `pio run -t upload --upload-port COM4`.
- **Keep the clone in a short path**, such as `C:\src\perfect-open-gamepad`. ESP32 toolchains can hit Windows' path-length limit in deep folders.
- **Line endings:** the repository's `.gitattributes` keeps files as LF, which the formatters expect, whatever your Git `core.autocrlf` setting.

## Get the code and check the setup

```sh
git clone https://github.com/LeeNX/perfect-open-gamepad.git   # or https://gitlab.com/leet/perfect-open-gamepad.git
cd perfect-open-gamepad
npm ci                          # Prettier and ESLint
scripts/check.sh                # formatting, lint and unit tests (Windows: bash scripts/check.sh)
```

All three steps should pass on a fresh clone. Then, with the board connected:

```sh
cd firmware/poc-gamepad
pio run                                       # build
pio run -t upload --upload-port <COM port>    # flash
pio device monitor --port <COM port>          # console; type HELP
```

See the [firmware README](../firmware/poc-gamepad/README.md) for wiring, flashing over the native "USB" port, and the console commands.

### Workbench

```sh
cd workbench
python3 -m http.server 8000     # Windows: py -m http.server 8000, or: uv run python -m http.server 8000
```

Open <http://localhost:8000> in Chrome or Edge. Web Serial and Web Bluetooth only work on `localhost` or `https://` pages. See the [Workbench README](../workbench/README.md).

### End-to-end check

```sh
cd firmware/poc-gamepad
uv run --with hidapi --with pyserial tools/poc_check.py --port <COM port> --link usb
```

## Editor

Any editor works. With VS Code, these extensions match the project's tools:

- PlatformIO IDE (`platformio.platformio-ide`)
- clang-format (`xaver.clang-format`); point it at the pinned version, or accept small differences and run `scripts/check.sh fix` before committing
- Prettier (`esbenp.prettier-vscode`) and ESLint (`dbaeumer.vscode-eslint`), which pick up the project's `node_modules`
- Ruff (`charliermarsh.ruff`)
