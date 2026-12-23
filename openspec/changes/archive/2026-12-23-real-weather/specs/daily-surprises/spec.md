# Spec Delta

## MODIFIED Requirements

### Requirement: A surprise day
Each hatched, named animal SHALL have its own surprise for each day. Its day SHALL be the grove day (03:00 to 03:00, as `grove-progression` defines it), including the grove's day count when there is no clock. The surprise SHALL be chosen the first time the day is seen, and SHALL then stay the same through restarts and power loss on that day. The surprise SHALL be one scene surprise, either a visitor or weather, together with that day's idea. When a forecast covers the moment of choosing (`real-weather`), the scene surprise SHALL always be a visitor. A scene surprise SHALL never be the same as the one the animal had on the last day it was seen, and the same visitor SHALL NOT come back within the animal's last three seen days, or its last two when a forecast covers the moment of choosing. An egg, or a pet that has not been named yet, SHALL have no surprise.

#### Scenario: Different every day
- **WHEN** the panda's Monday surprise was a ladybug visitor
- **THEN** its Tuesday surprise is not a ladybug, and it is something different from Monday's

#### Scenario: Same day after a restart
- **WHEN** there is no forecast and the device restarts at 14:00 on a rain day
- **THEN** it is still a rain day after the restart

#### Scenario: Each animal its own
- **WHEN** the panda and the duck are both hatched and named
- **THEN** each has its own surprise and idea that day, and they may differ

#### Scenario: Late evening counts as the same day
- **WHEN** today's idea was done at 21:00 and the device is used again at 01:30
- **THEN** it is still the same grove day: the idea stays done and no new surprise is chosen

#### Scenario: A visitor in the rain
- **WHEN** the forecast covers today and it rains this afternoon
- **THEN** today still has a visitor, and it is in the Grove while the rain falls

### Requirement: Weather
While a forecast covers the current hour, the Grove's weather SHALL come from `real-weather`, and the random weather of this requirement SHALL NOT show, also not on a day whose surprise is weather. Otherwise, on a weather day, the Grove SHALL show one kind of weather for the whole day, outside the care night window, while the Grove is shown:
- rain: drops fall, and a puddle lies on the grass;
- wind: leaves blow sideways across the scene, and the grass bends further than usual;
- a snow day instead of rain, when the date is in the snow season (`visual-feedback`): snow falls, and a snow pile lies on the grass.

A tap on the puddle or the snow pile while the pet is awake, well, home and idle SHALL start a short visit. The pet SHALL go there, jump in with a splash (drops or snow), and come back. This SHALL count as a quick play, like visiting the unlocks. When the pet cannot visit, the tap SHALL only make the puddle ripple or the pile puff. Weather SHALL NOT change any need on its own.

#### Scenario: Puddle jump
- **WHEN** a puddle lies in the Grove, the panda is awake and idle, and the child taps the puddle
- **THEN** the panda goes to the puddle, jumps in with a splash, comes back, and its Fun rises as for a quick play

#### Scenario: Snow day in December
- **WHEN** there is no forecast, the day's weather would be rain and the date is 19 December
- **THEN** it is a snow day: snow falls, and a snow pile is on the grass instead of a puddle

#### Scenario: Windy
- **WHEN** there is no forecast, it is a wind day and the Grove is shown
- **THEN** leaves blow sideways and the grass sways further than on other days

#### Scenario: Indoors
- **WHEN** it is a rain day and the Kitchen is shown
- **THEN** no rain is drawn in the Kitchen

#### Scenario: The forecast wins
- **WHEN** the day's surprise is rain and a forecast that says "clear" arrives at 14:00 because a parent set the home town
- **THEN** the Grove is sunny from then on
