# GigPrep

A Windows desktop app for musicians to manage pre-gig tasks. The user defines a gig (name, venue, date/time, travel time) and adds tasks (name, duration, buffer). The app computes when each task must start (`gig time − duration − buffer`) and fires Windows tray notifications when those times arrive.

## Stack

- **Language**: C++17
- **GUI**: Win32 API (no external GUI framework — works out of the box with MinGW)
- **Persistence**: JSON via nlohmann/json (single header at `third_party/json.hpp`), saved to `%APPDATA%\GigPrep\gigs.json`
- **Alerts**: `QSystemTrayIcon` equivalent via `NOTIFYICONDATA` + `Shell_NotifyIconA`, polled every 60s with `WM_TIMER`
- **Compiler**: MinGW (g++ 13.2.0 from Strawberry Perl at `C:\Strawberry\c\bin\`)
- **Build system**: CMake with MinGW Makefiles

## Project Structure

```
GigPrep/
├── CMakeLists.txt
├── build.bat                  # convenience build script
├── third_party/json.hpp       # nlohmann/json v3.11.3
└── src/
    ├── main.cpp               # WinMain entry, initializes common controls, runs message loop
    ├── models/
    │   ├── Gig.h              # Gig struct: id, name, venue, dateTime (ISO "YYYY-MM-DDTHH:MM"), travelMinutes, tasks
    │   └── Task.h             # Task struct: name, durationMinutes, bufferMinutes
    ├── storage/
    │   ├── GigStore.h/.cpp    # Loads/saves gigs.json; add/update/remove helpers auto-save
    ├── ui/
    │   ├── MainWindow.h/.cpp  # Main Win32 window: left gig listbox + right task ListView + tray icon
    │   ├── GigDialog.h/.cpp   # Modal dialog: add/edit a gig
    │   └── TaskDialog.h/.cpp  # Modal dialog: add/edit a task
    └── alerts/
        └── AlertManager.h/.cpp # Checks task start times each tick, fires tray balloon notifications
```

## Key Design Decisions

- **No Qt** — Qt is not installed on the dev machine. Pure Win32 avoids any external dependencies.
- **Dialogs are built programmatically** — no `.rc` resource file; `DialogBoxIndirectParamA` with a minimal `DLGTEMPLATE` plus child controls created in `WM_INITDIALOG`.
- **Alert deduplication** — `AlertManager` tracks fired alerts in a `std::set<std::string>` keyed by `gigId + taskName + date` to avoid repeat notifications within the same day.
- **Travel as a pseudo-task** — `travelMinutes` on the `Gig` is rendered as a "[Travel / Leave]" row at the top of the task list; it has no buffer.
- **Must Start By** = `gig.dateTime − durationMinutes − bufferMinutes`, displayed as a local-time string.

## Building

```bat
cd D:\Claude\GigPrep
build.bat
```

Or manually:
```bat
cmake -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Output: `build\GigPrep.exe` (self-contained, ~400 KB, no installer needed).

## Running

Double-click `build\GigPrep.exe`. A system tray icon appears. The app checks for due task alerts every 60 seconds and fires Windows balloon notifications.
