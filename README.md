# StudyAgenda

StudyAgenda is a planned standalone Windows desktop app for organizing study sessions and receiving native Windows notifications when it is time to study.

The agenda is the main view. A calendar provides a secondary way to browse dates. The app works independently of Windows Calendar, stores data locally, and does not require a Microsoft account.

## Project status

Planning stage. This repository currently contains the project outline; the application is not implemented yet. The programming language, UI framework, and storage format have not been selected.

## Main workflow

1. Create a study schedule with a title, start time, duration, and optional notes.
2. Choose a start date of today or a future date.
3. Set it to repeat every day or on selected weekdays, with an optional end date.
4. See the resulting sessions in today's agenda and on future dates.
5. Receive a native Windows notification when a session begins.
6. Open the agenda from the notification and mark the session as completed or skipped.

Example: create “Study English” for 7:00–7:30 PM, repeating every day from today with no end date. The session appears automatically on each applicable day.

## Planned first version

### Agenda and schedules

- Make today's agenda the default screen, ordered by start time.
- Clearly display the next study session.
- Create, edit, and delete study schedules.
- Support daily repetition and selected weekdays.
- Allow schedules to start today or on a future date.
- Allow an optional end date; otherwise, continue repeating indefinitely.
- Track completion or skipping separately for each day's session.
- Allow changes to one occurrence or to that occurrence and future sessions, preserving earlier history.

### Windows notifications

- Use native Windows notifications for study reminders.
- Show the study title and scheduled time.
- Open the relevant agenda when a notification is clicked.
- Respect Windows notification permissions, sound settings, and Do Not Disturb.
- Keep the app running in the system tray when its main window is closed.
- Provide an explicit Exit action in the tray menu.

Notification delivery requires the app to be running and the computer to be awake. Handling missed reminders after sleep or restart remains a design decision.

### Calendar and local storage

- Provide a small calendar for selecting a date and browsing its agenda.
- Include a Today button to return to the current date.
- Save schedules and session progress locally so they survive app restarts.
- Support offline use.

## Proposed interface

- **Main area:** today's sessions, their times, and completion status.
- **Top bar:** selected date, Today button, and New schedule button.
- **Secondary area:** a compact calendar for date navigation.
- **Schedule editor:** title, time, duration, notes, repetition, start date, and optional end date.
- **System tray menu:** open agenda and exit the app.

## Development milestones

1. Select the desktop framework and local storage approach.
2. Implement schedule creation, recurrence, and persistent storage.
3. Build the daily agenda and session status controls.
4. Integrate native Windows notifications and system tray behavior.
5. Add calendar navigation and editing of individual or future sessions.
6. Verify recurrence, restart persistence, notification activation, and behavior after sleep.

## Decisions still to make

- Programming language and Windows UI framework.
- Local storage format and data location.
- Whether to offer automatic startup at Windows sign-in.
- Whether reminders should support snoozing or advance notice.
- How to handle reminders missed while the app is closed or the computer is asleep.
- How schedules should behave when the system time zone changes.

## Possible later features

- Study categories and colors.
- Search across schedules.
- Study history and progress statistics.
- Backup, restore, and schedule import/export.
