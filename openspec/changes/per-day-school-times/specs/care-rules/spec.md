## MODIFIED Requirements

### Requirement: School mode
On the configured school days, between that day's start and end times (see "School hours per weekday"), the pet SHALL be at school. While it is at school, the pet SHALL be hidden and the after-school message SHALL show (NL "Tot na school!", EN "See you after school!"). The world clock SHALL run at 1/4 speed. At that day's end time, the pet SHALL be home again.

#### Scenario: School morning
- **WHEN** it is Tuesday 08:30
- **THEN** the pet leaves for school and "see you after school!" shows

#### Scenario: Weekend
- **WHEN** it is Saturday 10:00
- **THEN** the pet is home and the world clock runs at normal speed

#### Scenario: After school
- **WHEN** it is Tuesday 15:30
- **THEN** the pet is home, and its needs show the slowed-down school-day decay

### Requirement: Configured care settings
The care rules SHALL read their schedule from one configured schedule. Its defaults SHALL be compiled in from one configuration header (`care_config.h`):
- the school days, and one school start and end time that applies to every school day;
- bedtime and wake time;
- the child's birthday (month and day).

This change offers no on-device editing. A later change, such as first-time setup, MAY override the configured values at runtime, including a different start and end time for each weekday.

#### Scenario: Change the school schedule
- **WHEN** a developer changes the school end time in the configuration header and reflashes
- **THEN** the pet comes home from school at the new time on every school day

## ADDED Requirements

### Requirement: School hours per weekday
Each weekday SHALL have its own school start and end time, so school days may have different hours. The compiled defaults from `care_config.h` are Monday–Friday, 08:30–15:30 local, the same on every school day. School mode, call-home, boot catch-up and the dark device's schedule wakes SHALL all use that day's own times.

#### Scenario: Wednesday half day
- **WHEN** Wednesday's school time is 08:30–12:00, the other school days are 08:30–15:30, and it is Wednesday 13:00
- **THEN** the pet is home and the world clock runs at normal speed

#### Scenario: Each day its own end
- **WHEN** Wednesday's school time is 08:30–12:00 and Thursday's is 08:30–15:30
- **THEN** the pet comes home at 12:00 on Wednesday and at 15:30 on Thursday

#### Scenario: Catch-up across a short day
- **WHEN** the device was off from Wednesday 09:00 to 14:00, and Wednesday's school time is 08:30–12:00
- **THEN** 09:00–12:00 counts at 1/4 speed and 12:00–14:00 at full speed
