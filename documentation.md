# SeePU Technical Documentation

This document describes the current implementation of SeePU. It is based on the code in this repository, not on intended future behavior.

## Overview

SeePU is a Qt 6 Windows application for eco-feedback experiments. It combines:

- Win32 process and active-window monitoring
- CPU package energy readings from Hubblo's Scaphandre Windows RAPL driver
- Proportional per-process energy attribution
- Configurable visual feedback
- CSV logging for later analysis

The app is Windows-only. The monitoring layer depends on APIs such as `EnumProcesses`, `OpenProcess`, `GetProcessTimes`, `EnumServicesStatusExA`, `GetForegroundWindow`, `QueryFullProcessImageName`, `DeviceIoControl`, and `SetDeviceGammaRamp`.

## Runtime Flow

`main.cpp` creates the `QApplication`, applies a light Fusion palette, and uses `QLockFile` at `%TEMP%\myApp.lock` to prevent duplicate instances. The `--reload` argument bypasses the duplicate-instance warning and is used during day-rollover restart.

Startup then loads `Configuration config`. If `Monitoring_only=False`, `MainWindow` is shown. Even in monitoring-only mode, `MainWindow` is constructed and creates the monitoring manager, so logging still starts.

`MainWindow`:

- loads the app icon from `images/Icon.ico`
- reads `Forced_feedback`, `Monitoring_only`, and `Metaphor_type`
- creates the `NotificationManager` singleton
- creates `ChartFactoryManager`
- positions the feedback window at the bottom-right of the primary screen
- installs `TitleBarWidget` as a custom title bar
- creates the selected feedback UI

`ChartFactoryManager` owns two timers:

| Timer | Interval | Slot | Purpose |
| --- | --- | --- | --- |
| `cpuMonitoringTimer` | `Refresh_rate(s)` | `fetchData()` | Process CPU, energy read, logging, feedback update |
| `activeWindowTimer` | 1 second | `activeWindow()` | Foreground executable/path/title logging |

On destruction, `ChartFactoryManager` closes CSV files, optionally archives old logs, closes the Scaphandre handle, and frees cached service data.

## Configuration

Config files use plain `key=value` lines. Empty lines and lines starting with `#` are ignored. Keys and values are trimmed.

The default `Configuration()` constructor searches `<exe_dir>/configs/`:

1. Load `config_master` if it exists.
2. Otherwise, search files matching `config-*-*`.
3. For timed config files, parse names as `config-DD_MM_YYYY-DD_MM_YYYY[-GROUP]`.
4. If `grp.txt` exists, read its first line and match it against the optional group suffix.
5. If no timed config matches, try to load `config_BU`.

This repository currently ships `configs/config_master`. The fallback behavior exists in code, but `config_BU` is not included here.

Typed accessors:

| Method | Behavior |
| --- | --- |
| `getValue(key)` | Returns a string or `""` if missing |
| `getDoubleValue(key)` | Uses `QString::toDouble()` or returns `-1` if missing |
| `getBooleanValue(key)` | Accepts `true`, `false`, `1`, `0`, case-insensitive; returns `false` on error |

Important configuration keys:

| Key | Type | Meaning |
| --- | --- | --- |
| `Refresh_rate(s)` | float | CPU and energy polling interval |
| `Monitoring_only` | bool | Log data without showing feedback |
| `Forced_feedback` | bool | Prevent close/minimize controls |
| `Archiving` | bool | Compress older CSV logs |
| `Username` | string | Present in config, not used for log filenames |
| `Feedback_type` | enum | `Historical`, `Desegregated`, `Injunctive`, `Metaphor` |
| `IntervalWindow(min)` | float | Retained chart window |
| `DesegregationAmount` | int | Number of top processes shown |
| `Data_viz` | enum | `Line`, `Bar`, `Pie` |
| `Injunctive_slow` | float | Percent threshold for slow state |
| `Injunctive_stop` | float | Percent threshold for stop state |
| `Metaphor_type` | enum | Currently `Slave` |
| `Notifications_on` | bool | Enables notification analysis |
| `Notifications_type` | enum | `Surge`, `Surge_app`, `Surge_lumos`; `Audio` exists as an unsupported placeholder |
| `CPU_Analysis` | enum | `MovingAVG`, `Plateaux`, `Quarter` |
| `Notifications_moving_average_window(s)` | int | Number of samples retained for notification analysis |
| `Notifications_interval(min)` | float | Minimum gap between notifications |
| `Surge_interval(%)` | float | Required moving-average increase |

## Monitoring and Energy Collection

### EnergyGatherer

`monitoring/EnergyGatherer.cpp` opens `\\.\ScaphandreDriver` with `CreateFile` and reads MSRs through `DeviceIoControl`.

The driver must be installed separately. If it cannot be opened, energy reads return `-1.0f` and the application logs driver or read failure events.

`LoadScaphandreDriver()` reads `MSR_RAPL_POWER_UNIT` to calculate:

- `power_unit`
- `energy_unit`
- `time_unit`

`ReadEnergyConsumption()` reads the package energy register by default:

- `MSR_PKG_ENERGY_STATUS` (`0x611`)

If `force_use_platform` is set when loading the driver, it uses:

- `MSR_PLATFORM_ENERGY_STATUS` (`0x64D`)

The code stores the previous 32-bit counter value per MSR, calculates the delta, multiplies by `energy_unit` to get Joules, then divides by `3.6` to return mWh. Implausible or non-finite deltas are discarded and reported as failed reads.

### SystemInfoGatherer

`monitoring/SystemInfoGatherer.cpp` estimates per-process CPU usage with `GetProcessTimes`.

The returned value is a fraction of total CPU capacity, normalized by the logical processor count. For example, about `0.25` means roughly 25% of total CPU capacity.

The first sample for a process returns `0` because there is no previous CPU time to compare. The code stores previous user time, kernel time, and wall time per PID. If user or kernel time decreases, it treats that as PID reuse and returns `0` for that sample.

`get_system_username()` uses `QDir::home().dirName()`, not the Windows credential store.

### ProcessInfoGatherer

`monitoring/ProcessInfoGatherer.cpp` provides:

- `refresh_services()`: caches Windows service process IDs with `EnumServicesStatusExA`
- `is_process_service(pid)`: checks whether a PID is in the service cache
- `get_process_name(pid, handle)`: resolves the executable base name with `EnumProcessModulesEx` and `GetModuleBaseName`

Service processes and processes whose name cannot be resolved are grouped as `<Unknown>`.

## Data Collection Loop

`ChartFactoryManager::fetchData()` runs on each CPU monitoring tick:

1. Detect day rollover. If the day changed, close logs, optionally archive older logs, emit `reloadRequested()`, and let `MainWindow` restart the app.
2. Enumerate processes with `EnumProcesses`.
3. Refresh the Windows service PID cache.
4. Open each process with `OpenProcess`.
5. Resolve process name and CPU fraction.
6. Aggregate CPU by executable name.
7. Mark a process active if its executable name appeared in the recent active-window list.
8. Read CPU package energy in mWh.
9. If energy is unavailable, log an event and use `0` as attributable energy for process rows.
10. Attribute energy to each process as `process_cpu_fraction * package_energy_mWh`.
11. Write one energy row per process and one `TOTAL ENERGY` row.
12. Update the selected feedback mode.
13. Run notification analysis if enabled.
14. Clear per-tick maps.

The active-window list retains executable names seen during the last 60 seconds.

## Energy Attribution Model

SeePU uses a simple proportional CPU-share model:

```text
process_energy_mWh = process_cpu_fraction * package_energy_mWh
```

This is easy to understand but has important limitations:

- Idle/package baseline energy is not attributed to a process.
- CPU frequency and voltage scaling are not modeled.
- DRAM, GPU, storage, network, and display energy are not included.
- Multiple processes with the same executable name are grouped.
- Windows service processes are grouped under `<Unknown>`.

The sum of attributed process energy can be lower than the raw package energy because CPU fractions are not forced to sum to `1.0`.

## Feedback Modes

### Historical

Uses the selected chart type to show total estimated energy over the configured time window.

Supported chart types:

- `Line`
- `Bar`

### Desegregated

Shows the top `DesegregationAmount` processes over the retained window.

Supported chart types:

- `Line`
- `Bar`
- `Pie`

### Injunctive

Replaces the chart with an image:

| State | Image | Condition |
| --- | --- | --- |
| Initial/default | `Off.png` | Before first state update or fallback |
| Go | `Go.png` | Total CPU percent `< Injunctive_slow` |
| Slow | `Slow.png` | Total CPU percent `< Injunctive_stop` |
| Stop | `Stop.png` | Total CPU percent `>= Injunctive_stop` |

The code sums CPU fractions, multiplies by `100`, then compares that percentage to the configured thresholds.

### Metaphor

Replaces the chart with a grid of robot images and a cumulative energy label.

The implemented `Metaphor_type` is `Slave`. The UI adds one `images/metaphor/robot.png` for each additional `2400 mWh` consumed during the session. Before the first threshold is reached, it displays `images/metaphor/None.png`.

## Charts

`ChartFactory` is the abstract base for chart renderers. It owns a `QChart` and persistent per-process colors.

Concrete factories:

| Class | Purpose |
| --- | --- |
| `LineChartFactory` | Historical total line or per-process lines |
| `BarChartFactory` | Historical time bars or per-process aggregate bars |
| `PieChartFactory` | Desegregated process share pie chart |

`PieChartFactory` is meaningful for `Desegregated`; `Historical` pie mode is effectively a no-op.

## Notifications

`NotificationManager` owns the system tray icon and delivers notification actions. It is a singleton created with the first `Configuration` passed to `getInstance()`.

Supported notification delivery:

| Type | Behavior |
| --- | --- |
| `Surge` | Tray notification with surge icon |
| `Surge_app` | Tray notification naming the highest-consuming process in the analysis buffer |
| `Surge_lumos` | Temporarily lowers display gamma ramp to about 50%, then restores it |
| `Audio` | Placeholder tray message saying audio notifications are not included |

The default config uses `Notifications_on=False`.

Notification analysis is performed in `ChartFactoryManager::send_notifications()`:

| `CPU_Analysis` | Behavior |
| --- | --- |
| `MovingAVG` | Notify when the rolling average rises by more than `Surge_interval(%)` |
| `Plateaux` | Notify when a full-window average exceeds the stored plateau |
| `Quarter` | Notify once when total CPU percent crosses 25%, 50%, or 75% upward |

Notifications are suppressed until at least `Notifications_interval(min)` has elapsed since the previous successful notification.

## Logging

Logs are written to `<exe_dir>/data/`.

### Energy Log

File name:

```text
log-DD_MM_YYYY-<user>.csv
```

Header:

```text
TIME;NAME;CPU;CPUC;ActiveWindow
```

Rows:

```text
1718100000;firefox.exe;0.023451;0.000412;1
1718100000;TOTAL ENERGY;0.314159;1.234500;NaN
```

Fields:

| Field | Meaning |
| --- | --- |
| `TIME` | Unix timestamp in seconds |
| `NAME` | Executable name, `<Unknown>`, or `TOTAL ENERGY` |
| `CPU` | CPU fraction, not percent |
| `CPUC` | Per-process attributed energy in mWh, or raw package mWh for `TOTAL ENERGY` |
| `ActiveWindow` | `1`, `0`, or `NaN` for `TOTAL ENERGY` |

If an energy read fails, process `CPUC` values are written as `0` for that tick and the `TOTAL ENERGY` `CPUC` field is written as `NaN`.

### Activity Log

File name:

```text
Activity_log-DD_MM_YYYY-<user>.csv
```

Header:

```text
TIME;Executable_Name;Executable_Path;Active_Window
```

The active-window timer writes one row per second when it can resolve the foreground process path.

### Event Log

File name:

```text
Event_log-DD_MM_YYYY-<user>.csv
```

Header:

```text
TIME;EVENT
```

Events include startup, shutdown, minimize/open actions, driver failures, energy read failures, and notification dispatch status.

### Archiving

If `Archiving=True`, `data_compressing()` scans `.csv` files in `data/`, skips files named for the current date, and compresses older files into:

```text
data/archive/<basename>.tar.gz
```

It launches `tar.exe czf` with `QProcess`. On successful compression, the original CSV is deleted.

## Build and Deployment Details

`SeePU.pro` declares:

```text
QT += core gui charts axcontainer
CONFIG += qt6 config c++17
LIBS += -lAdvapi32 -lPdh
```

On Windows, `QMAKE_POST_LINK`:

- copies `images/` into the release output
- copies `images/metaphor/` into the release output
- copies `configs/` into the release output
- runs `windeployqt.exe` on `release/SeePU.exe`

Generated qmake files, build output folders, runtime logs, and local IDE files are ignored by `.gitignore`.

## Source Map

| Area | Main files |
| --- | --- |
| Entry point | `main.cpp` |
| Runtime paths | `applicationpaths.*` |
| Configuration | `configuration.*` |
| Main UI | `mainwindow.*`, `mainwindow.ui`, `titlebarwidget.*` |
| Chart orchestration | `chartfactorymanager.*` |
| Chart rendering | `chartfactory.*`, `linechartfactory.*`, `barchartfactory.*`, `piechartfactory.*` |
| Notifications | `notificationmanager.*` |
| Energy and process monitoring | `monitoring/EnergyGatherer.*`, `monitoring/SystemInfoGatherer.*`, `monitoring/ProcessInfoGatherer.*` |
| CSV logging | `monitoring/datalogger.*` |

## Privacy and Study Data

The activity log can include executable paths and active window titles. These may reveal usernames, local file names, project names, document titles, URLs, or other sensitive context. Review, anonymize, or aggregate logs before sharing participant data.
