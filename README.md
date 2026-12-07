# StudyAgenda

English | [简体中文](README.zh-CN.md)

StudyAgenda is a standalone Windows desktop app for organizing study sessions and receiving native Windows notifications when it is time to study.

The agenda is the main view. A calendar provides a secondary way to browse dates. The app works independently of Windows Calendar, stores data locally, and does not require a Microsoft account.

## Project status

Version 0.1.0 is implemented and builds on Windows x64. The Chinese-language Qt Widgets interface supports recurring plans, a daily agenda, SQLite persistence, per-day progress, occurrence/future edits and deletions, calendar navigation, system tray reminders, single-instance activation, and login startup. The application is written in C++17.

## Run the application

On this development machine, open `C:\yuan\StudyAgenda\dist\StudyAgenda.exe`. Keep the entire `dist` folder together: its Qt DLLs and plugins are required. A machine without the Microsoft Visual C++ x64 runtime may need the included `vc_redist.x64.exe` installed first.

Create a plan with **新建计划**, select daily or specific weekdays, and save. Use the calendar to browse dates and the status dropdown to mark each session independently. Select a row to edit/delete only that occurrence or that occurrence and future sessions. Historical sessions retain their original details; their completion status remains editable.

Closing the main window keeps the app in the tray. Right-click its icon and choose **退出 StudyAgenda** to exit. Starting another copy opens today's agenda in the existing process.

Normal startup registers the current executable under `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`, value `StudyAgenda`, with `--hidden`. Launch from the final `dist` location so this path remains valid. Windows Task Manager can manage login startup. For development, `--no-autostart` skips registration; `--data-dir <directory>` uses isolated data and also skips registration. Neither option removes an existing startup entry.

## Build and test

The checked environment is:

| Component | Version / location |
|---|---|
| OS | Windows 11 x64, build 26300 |
| Compiler | MSVC 19.51.36260, Visual Studio Community 2026 18.11.2, `C:\yuan\visual studio` |
| Windows SDK | 10.0.26100.0 |
| CMake / Ninja | 4.3.1-msvc1 / 1.13.2, bundled with Visual Studio |
| Qt | 6.8.3 MSVC 2022 x64, `C:\yuan\tools\Qt\6.8.3\msvc2022_64` |
| SQLite | 3.49.1, bundled with Qt's QSQLITE driver |

Run in PowerShell from the repository:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\build.ps1
# For a different Qt installation:
.\build.ps1 -QtRoot 'D:\Qt\6.8.3\msvc2022_64'
```

The script finds Visual Studio with `vswhere`, loads its x64 compiler environment, builds with CMake/Ninja, runs CTest, and deploys the executable and runtime files to `dist`. `-SkipTests` and `-SkipDeploy` are available. The executable is also built at `build\release\StudyAgenda.exe`, where running it directly requires Qt's `bin` directory on `PATH`.

Qt development prerequisites: Qt 6.8+ with Core, Widgets, Sql, Network, and Test; its SQLite driver; and an MSVC-compatible x64 compiler. Qt was installed separately using `aqtinstall` in `C:\yuan\tools\studyagenda-setup`:

```powershell
C:\yuan\tools\studyagenda-setup\Scripts\python.exe -m aqt install-qt windows desktop 6.8.3 win64_msvc2022_64 -O C:\yuan\tools\Qt --archives qtbase
```

For a quick deployment check, run `dist\StudyAgenda.exe --smoke-test`. It creates temporary data, saves and reloads a plan, opens the UI briefly, and exits without changing normal data or startup registration. CTest runs the same check with the Qt SDK's offscreen backend.

## Verified behavior and remaining checks

- CTest: the core/UI suite and executable smoke check pass.
- Native Windows Qt Test run: 13 passes, zero failures/skips, covering daily/weekly recurrence, date bounds, optional notes, SQLite reopen persistence, separate progress, edit/delete scopes, reminder deduplication, startup/sleep gaps, midnight, time zones, DST, UI creation/status, and close-to-tray.
- Deployed-process checks without the Qt SDK on `PATH`: smoke test, hidden startup, second-instance activation, reopening after close, and one real scheduled reminder reaching the native tray notification call.
- The login startup registry value was verified to point to `dist\StudyAgenda.exe --hidden`. Notification appearance and click navigation, explicit tray Exit, physical sleep/wake, a real Windows time-zone change, and startup after signing back in still need manual end-to-end verification.
- This version uses `QSystemTrayIcon::showMessage`, backed by native Windows tray notifications. Windows controls delivery, appearance, sound, and Do Not Disturb. Notification clicks navigate to the latest reminder's date; the tray API does not provide durable activation for each older notification or launch the app after it has exited.
- There is no installer yet. Search, statistics, backup/export, and richer notification identity/activation remain later work.

## Main workflow

1. Create a study schedule with a title, start time, duration, and optional notes.
2. Choose a start date of today or a future date.
3. Set it to repeat every day or on selected weekdays, with an optional end date.
4. See the resulting sessions in today's agenda and on future dates.
5. Receive a native Windows notification when a session begins.
6. Open the agenda from the notification and mark the session as completed or skipped.

Example: create “Study English” for 7:00–7:30 PM, repeating every day from today with no end date. The session appears automatically on each applicable day.

## First version

### Agenda and schedules

- Make today's agenda the default screen, ordered by start time.
- Clearly display the next study session.
- Create, edit, and delete study schedules.
- Support daily repetition and selected weekdays.
- Allow schedules to start today or on a future date.
- Allow an optional end date; otherwise, continue repeating indefinitely.
- Follow the current Windows system time zone: a 7:00 PM session stays at 7:00 PM local time after a time zone change.
- Track completion or skipping separately for each day's session.
- Allow changes to one occurrence or to that occurrence and future sessions, preserving earlier history.

### Windows notifications

- Use native Windows notifications for study reminders.
- Show the study title and scheduled time.
- Open the relevant agenda when a notification is clicked.
- Send a required reminder at the start of every scheduled session; provide no in-app reminder-disable, snooze, or advance-notice option.
- Respect Windows notification permissions, sound settings, and Do Not Disturb.
- Start automatically when the user signs in to Windows.
- Keep the app running in the system tray when its main window is closed.
- Provide an explicit Exit action in the tray menu.

Notification delivery requires the app to be running and the computer to be awake. Skip reminders missed while the app was not running or the computer was asleep; do not send catch-up notifications after startup or wake. Required reminders do not override Windows notification controls.

### Calendar and local storage

- Provide a small calendar for selecting a date and browsing its agenda.
- Include a Today button to return to the current date.
- Save schedules and session progress locally so they survive app restarts.
- Support offline use.

## Interface

- **Visual style:** warm eye-care paper palette (ivory canvas, soft warm surfaces, terracotta accents, sage-green completion state) with Windows 11 native DWM Acrylic frosted-glass dialogs (Editor, Scope, and Notice dialogs).
- **Main area:** independent rounded card-stream agenda with time range, duration pill, title/notes hierarchy, recurrence tag, colored status selector, inline Edit/Delete actions, and a dedicated empty-state card.
- **Top bar:** selected date, previous/next day and Today navigation buttons, New schedule button, plus a Next Session highlight card with live countdown on today's view.
- **Secondary area:** custom-painted warm paper calendar with scheduled-date indicator dots, paired with a daily progress summary card.
- **Schedule editor:** frosted-glass grouped layout with title, notes, start time, duration + quick preset chips, live end-time preview, capsule weekday toggles, start date, and optional end date.
- **System tray menu:** open agenda and exit the app.

## Implementation notes

Plans are expanded into sessions on demand instead of pre-generating future rows. SQLite stores plan segments, per-date overrides/cancellations, progress, and a reminder ledger. Future edits split a plan transactionally, preserving earlier history and transferring future progress/reminder records; they clear existing future single-occurrence overrides. Single-occurrence edits change title, time, duration, and notes without moving the occurrence to another date.

Times are local wall-clock times. On a daylight-saving gap, a nonexistent start time is skipped; on an overlap, the first occurrence is used. A persisted `(plan, local date)` reminder key prevents repeat delivery, including after a restart or clock change. The timer uses a one-second polling interval, allows up to five seconds of normal scheduling delay, and resets after longer gaps, clock/time-zone changes, and Windows power broadcasts. Missed reminders are skipped rather than queued.

## Confirmed data location

Store user data in `%LOCALAPPDATA%\StudyAgenda`, inside the current Windows user's local application data folder, separate from application files and source code. The SQLite database file is `%LOCALAPPDATA%\StudyAgenda\studyagenda.db`.

## Confirmed technology choices

- **Programming language:** C++.
- **UI framework:** Qt Widgets, for building windows, buttons, the agenda, and the calendar.
- **Local storage:** SQLite, for saving schedules and progress in a single local database file.

## Possible later features

- Study categories and colors.
- Search across schedules.
- Study history and progress statistics.
- Backup, restore, and schedule import/export.
