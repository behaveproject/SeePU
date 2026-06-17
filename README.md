# SeePU

SeePU is a Windows desktop application for software energy feedback studies. It reads CPU package energy through the Scaphandre Windows RAPL driver, estimates each process share from CPU usage, shows configurable feedback to the user, and writes CSV logs for later analysis.

This repository contains the Qt source code, default configuration, and UI assets. For implementation details, see [documentation.md](documentation.md).

## Requirements

- Windows 10 or Windows 11, 64-bit
- Intel or AMD x86-64 CPU with RAPL support
- A physical machine; most virtual machines do not expose RAPL registers
- Qt 6 with the `core`, `gui`, `widgets`, `charts`, and `axcontainer` modules
- A C++17 compiler supported by Qt, such as MinGW 64-bit or MSVC
- [Hubblo's RAPL driver](https://github.com/hubblo-org/windows-rapl-driver) installed and running as `ScaphandreDriver`. The easiest way to install a signed version is through the [Scaphandre installer](https://github.com/hubblo-org/scaphandre/releases/download/v1.0.0/scaphandre_v1.0.0_installer.exe).

SeePU is Windows-only. The monitoring code uses Win32 APIs for process enumeration, CPU accounting, active-window tracking, services, and RAPL driver access.

## Build

### Qt Creator

1. Open `SeePU.pro`.
2. Select a Qt 6 kit for Windows.
3. Build the project.

The qmake project runs `windeployqt` after a successful Windows release build and copies `images/` and `configs/` to the release output.

### Command Line

```bat
qmake SeePU.pro -spec win32-g++ CONFIG+=release
mingw32-make release
```

Make sure the Qt tools, including `qmake`, `mingw32-make`, and `windeployqt`, are available in `PATH`.

## Run

1. Install Hubblo's Windows RAPL driver.
2. Build SeePU.
3. Check that the runtime folder contains:
   - `SeePU.exe`
   - `configs/config_master`
   - the `images/` folder
4. Run `SeePU.exe`.

The application prevents duplicate instances with a lock file in the system temp directory. The internal `--reload` argument is used when the app restarts itself after a day rollover.

If the energy driver cannot be opened, SeePU still runs and logs activity, but energy readings are unavailable.

## Configuration

Runtime settings live in `configs/config_master` by default. The format is one `key=value` pair per line:

```ini
Refresh_rate(s)=1
Monitoring_only=False
Feedback_type=Historical
Data_viz=Line
Notifications_on=False
```

Important options:

| Key | Meaning |
| --- | --- |
| `Refresh_rate(s)` | Polling interval for process and energy samples |
| `Monitoring_only` | Run without showing feedback, while still logging data |
| `Forced_feedback` | Prevent the user from closing or minimizing the feedback window |
| `Archiving` | Compress older CSV logs into `data/archive/` |
| `Feedback_type` | `Historical`, `Desegregated`, `Injunctive`, or `Metaphor` |
| `Data_viz` | `Line`, `Bar`, or `Pie` for chart-based feedback |
| `Notifications_on` | Enable notification analysis and delivery |

The code also supports dated config files named `config-DD_MM_YYYY-DD_MM_YYYY[-GROUP]` and a fallback file named `config_BU`, but this repository currently ships only `configs/config_master`.

## Feedback Modes

- `Historical`: chart of total estimated energy over time.
- `Desegregated`: chart or pie view of the top processes.
- `Injunctive`: traffic-light style image feedback based on total CPU usage.
- `Metaphor`: cumulative energy shown through repeated robot images.

Injunctive thresholds are configured as percentages. Internally, process CPU usage is tracked as a fraction, then total CPU usage is multiplied by 100 before comparing with `Injunctive_slow` and `Injunctive_stop`.

## Logs

SeePU writes runtime data under `<exe_dir>/data/`:

| File | Contents |
| --- | --- |
| `log-DD_MM_YYYY-<user>.csv` | Per-process CPU fraction, attributed energy, active-window flag, and a `TOTAL ENERGY` row |
| `Activity_log-DD_MM_YYYY-<user>.csv` | Foreground executable, path, and window title sampled every second |
| `Event_log-DD_MM_YYYY-<user>.csv` | Application events, driver failures, and notification events |

The energy log uses semicolons. Process CPU values are fractions, not percentages. When an energy read fails, process energy is clamped to `0` for that tick and the `TOTAL ENERGY` row writes `NaN` for the raw energy value.

Activity logs can contain executable paths and window titles. Review and anonymize them before sharing study data.

## Limitations

- Energy attribution is an estimate based on CPU time share.
- Idle power, frequency scaling, DRAM, GPU, and per-process hardware counters are not modeled.
- Processes with the same executable name are grouped together.
- Windows services are grouped under `<Unknown>`.
- The Scaphandre driver must be installed separately.
- Audio notification assets are not included. The code has a placeholder path that shows an unsupported-audio message.

## Repository Notes

The source layout is small:

```text
SeePU.pro
main.cpp
mainwindow.*
configuration.*
chartfactory*
notificationmanager.*
monitoring/
configs/config_master
images/
```

Generated qmake files, build folders, runtime logs, and local IDE files are ignored by `.gitignore`.

## License

SeePU is licensed under the GNU GPL 3 license only (GPL-3.0-only).

Copyright © 2024-2026, Thomas Zaragoza, Université de Pau et des Pays de l'Adour.
All rights reserved. This program and the accompanying materials are made available under the terms of the [GNU General Public License v3.0 (GPL-3.0-only)](https://www.gnu.org/licenses/gpl-3.0.en.html) which accompanies this distribution.