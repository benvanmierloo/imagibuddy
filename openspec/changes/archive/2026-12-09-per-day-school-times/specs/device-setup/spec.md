## MODIFIED Requirements

### Requirement: Setup page fields
The setup page SHALL ask for the child's name and birthdate, the home Wi-Fi network and password, the timezone and the language. An optional section SHALL hold the school schedule, bedtime, wake time and school-holiday dates, pre-filled with the current values or the compiled defaults.

#### Scenario: Optional section untouched
- **WHEN** the grown-up fills in only the required fields and saves
- **THEN** the school and bedtime schedule stay at the compiled defaults (Mon–Fri 08:30–15:30, bedtime 20:00, wake 07:00)

#### Scenario: Schedule changed
- **WHEN** the grown-up sets school to 08:15–15:45 on every school day and bedtime to 20:30, and saves
- **THEN** after the restart, school mode and bedtime follow the new times

### Requirement: Invalid input never breaks the device
The device SHALL check every value it receives. A missing or invalid required field SHALL be refused on the page with a message. An invalid optional schedule value SHALL fall back to its compiled default. A school day's start and end time SHALL be checked as a pair per day: an invalid pair SHALL fall back to the compiled school times for that day only.

#### Scenario: Impossible birthdate
- **WHEN** the device receives the birthdate 31 February
- **THEN** it refuses the save and the page asks for a valid date

#### Scenario: School ends before it starts
- **WHEN** Tuesday's school end time is earlier than its start time, and Wednesday's times are 08:30–12:00
- **THEN** the compiled school times are used on Tuesday, and Wednesday keeps 08:30–12:00

### Requirement: Settings override the compiled defaults
The care schedule SHALL use the stored school days, each weekday's school times, bedtime and wake time when present. Each value that is missing or invalid SHALL fall back to its compiled default, and each weekday's school times SHALL fall back on their own. With no settings at all, behaviour SHALL be identical to the compiled defaults.

#### Scenario: Stored bedtime
- **WHEN** the stored bedtime is 20:30
- **THEN** the pet's night and the tuck-in grace start at 20:30, not 20:00

#### Scenario: No settings
- **WHEN** setup was postponed with Later
- **THEN** the compiled school and bedtime defaults apply

## ADDED Requirements

### Requirement: Saved settings survive the per-day schedule update
Settings saved by firmware that had one school window for all days SHALL still be read after the update. Nothing SHALL be lost and setup SHALL NOT open again. The single saved start and end time SHALL apply to every weekday. The school days, bedtime, wake time, holidays, Wi-Fi, name, birthday, timezone and language SHALL stay as they were.

#### Scenario: Update on a set-up device
- **WHEN** a device saved with school Mon–Fri 08:15–15:45 gets the new firmware
- **THEN** it boots straight to the pet with its Wi-Fi and name, school is 08:15–15:45 on every school day, and Settings shows 08:15–15:45 on every row

#### Scenario: Change one day after the update
- **WHEN** after the update the grown-up sets only Wednesday to 08:15–12:00 in Settings and saves
- **THEN** Wednesday is 08:15–12:00 and the other school days stay 08:15–15:45

### Requirement: School schedule per weekday on the setup page
The setup page's school schedule SHALL show one row per weekday, Monday to Sunday. Each row SHALL have a choice of whether that day is a school day, plus that day's school start and end time. The times of a day that is not a school day SHALL be shown as not in use.

#### Scenario: Different times per day
- **WHEN** the grown-up sets Wednesday to 08:30–12:00 and Friday to 08:30–15:00, leaves the other school days at 08:30–15:30, and saves
- **THEN** after the restart, the pet is at school until 12:00 on Wednesday, until 15:00 on Friday and until 15:30 on the other school days

#### Scenario: Page shows each day's times
- **WHEN** the grown-up opens Settings after saving Wednesday as 08:30–12:00
- **THEN** the Wednesday row shows 08:30 and 12:00, and the other rows show their own times
