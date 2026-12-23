# real-weather Specification

## Purpose

Lets the grove show the weather of the family's home town. Covers getting and keeping a forecast, what the Grove shows from it hour by hour, the rainbow, the pet's weather thoughts, and what happens when there is no forecast.

## Requirements

### Requirement: A forecast for the home town
When a home town is known (`device-setup`), the device SHALL request an hourly forecast for it at every nightly check that got the network time. When a town is picked in setup, the setup page SHALL hand over a first forecast together with it; a page that cannot get one SHALL still save the town. The forecast SHALL cover at least the 48 hours after the request. The device SHALL NOT request it at a power-up or at a clock retry. Without a home town it SHALL make no weather request.

#### Scenario: A normal night
- **WHEN** the nightly check has synced the time and the home town is Gent
- **THEN** the device reads and keeps the forecast for Gent, with the screen dark throughout

#### Scenario: Weather on the first day
- **WHEN** a parent completes setup with a home town at 14:00
- **THEN** the grove follows the real weather that same afternoon, once an animal is hatched and named

#### Scenario: No home town
- **WHEN** the home town was left empty
- **THEN** no weather request is ever made, and the grove's weather works as it did before this change

#### Scenario: No first forecast
- **WHEN** the town was found in setup but the weather service did not answer the phone
- **THEN** the town is saved, the random weather shows that day, and the next nightly check reads the forecast

#### Scenario: Switching on
- **WHEN** the device is switched on at 10:00
- **THEN** it makes no weather request, starts as fast as before, and uses the forecast it kept

### Requirement: The forecast is kept until it runs out
The forecast SHALL survive restarts and power loss. A failed, empty or damaged answer SHALL leave the kept forecast as it was. Once the kept forecast does not cover the current hour, or while the clock is unknown, the device SHALL use the random weather of `daily-surprises`. A forecast for another town SHALL never be used: saving a different home town, or none, SHALL drop it.

#### Scenario: One failed night
- **WHEN** Monday night's request succeeded and Tuesday night's failed
- **THEN** on Wednesday the grove still follows the forecast read on Monday night

#### Scenario: Several failed nights
- **WHEN** the service has been unreachable for three nights
- **THEN** the grove shows the random weather and visitors as before, and nothing on the screen mentions a problem

#### Scenario: No clock
- **WHEN** the device is switched on while the router is off, so it does not know the time, and it still has a forecast
- **THEN** the forecast is not used, and the random weather shows until the time is known again

#### Scenario: Empty answer
- **WHEN** the service answers without any usable hours
- **THEN** it counts as a failed request, and the kept forecast stays

#### Scenario: Moved house
- **WHEN** a parent changes the home town from Gent to Namur and no new forecast could be read
- **THEN** the forecast for Gent is not used any more

### Requirement: The grove follows the hour
While the kept forecast covers the current hour, the Grove SHALL show that hour's weather, and SHALL change with the hour without a restart:

| Forecast | The Grove shows |
|---|---|
| clear | the sun or moon, no clouds |
| some clouds | the sun or moon, with the drifting clouds |
| overcast or fog | a grey sky with a bank of clouds; no sun, moon, stars or the grove's own butterfly |
| rain, drizzle, hail or thunder | the grey sky, falling drops and a puddle |
| snow | the grey sky, falling flakes and a snow pile |

Thunder SHALL look like plain rain, with no flash. When it is windy and dry, leaves SHALL also blow across the scene. In any wind the grass SHALL bend further than usual. Falling and blowing weather, puddles and snow piles SHALL show only outside the care night window. All of this SHALL show only in the Grove, except the sky's colour in the indoor windows.

#### Scenario: Rain at noon
- **WHEN** the forecast is clear at 11:00 and rain at 12:00, and the Grove is shown at 11:59
- **THEN** within about a minute after 12:00 the sky turns grey, drops fall and a puddle lies on the grass

#### Scenario: Thunderstorm
- **WHEN** the forecast for this hour is a thunderstorm
- **THEN** the Grove shows rain, with no flash

#### Scenario: Snow outside the snow season
- **WHEN** it snows on 25 November according to the forecast
- **THEN** flakes fall and a snow pile lies on the grass

#### Scenario: Indoors
- **WHEN** it rains and the Kitchen is shown
- **THEN** no drops are drawn in the Kitchen, and its window shows the grey sky

### Requirement: What the weather leaves behind
The puddle SHALL stay for the hour after the rain. The snow pile SHALL stay for the rest of that grove day. A tap on either SHALL work as `daily-surprises` "Weather" describes. Real weather SHALL NOT change any need, mood, star or level on its own.

#### Scenario: Puddle after the rain
- **WHEN** it rained until 15:00 and the child taps the puddle at 15:20 while the pet is awake and idle
- **THEN** the pet jumps in with a splash and comes back, as a quick play

#### Scenario: Snow pile in the afternoon
- **WHEN** it snowed only between 09:00 and 10:00
- **THEN** the snow pile is still there at 16:00

### Requirement: Rainbow
When an hour of rain is followed by an hour that is clear or has some clouds, a rainbow SHALL stand in the Grove's sky for that hour, between sunrise and sunset. It SHALL be drawn behind the pet, the unlocks and the clouds. The random weather SHALL never bring a rainbow.

#### Scenario: Sun after rain
- **WHEN** the forecast is rain at 14:00 and some clouds at 15:00
- **THEN** from 15:00 to 16:00 a rainbow stands behind the pet, and the puddle is still there

#### Scenario: After dark
- **WHEN** the rain stops and the sky clears at 22:00
- **THEN** there is no rainbow

### Requirement: Weather thoughts
With a forecast, the thought bubble SHALL sometimes show a weather thought in place of a daydream or the day's idea, never ahead of a need wish, the low-battery plug or the morning dream:
- its beanie, on a day whose highest temperature is 5 °C or lower;
- its sun hat, on a day whose highest temperature is 25 °C or higher;
- a snow cloud with the dream mark, once in the two hours before bedtime, when snow is forecast for the next day between wake time and bedtime.

A hat SHALL only be thought of when the animal owns it and is not wearing it. The hat thoughts SHALL take turns with the usual pictures, so the day's idea keeps showing.

#### Scenario: Cold day with a beanie
- **WHEN** the day's highest temperature is 3 °C, the panda owns the beanie, wears its bow and has no need below 40
- **THEN** the bubble shows the beanie in turn with today's idea

#### Scenario: No beanie yet
- **WHEN** the day's highest temperature is 3 °C and the panda does not own the beanie
- **THEN** the bubble never shows a beanie

#### Scenario: Snow is coming
- **WHEN** snow is forecast for tomorrow at 10:00, bedtime is 20:00 and the child plays at 18:30
- **THEN** the bubble once shows a snow cloud with the dream mark

### Requirement: The weather request reveals little
The weather request, from the device or from the setup page, SHALL contain only the home town's position, rounded to a tenth of a degree (about 10 km), and which values are wanted. It SHALL NOT contain the town's name, a name, a birthdate, network details, the installed version or any device identifier. The answer SHALL only ever be used as weather numbers: no text from it SHALL be shown.

#### Scenario: What the service sees
- **WHEN** two families in the same town each have a device
- **THEN** both devices send the same weather request

#### Scenario: Strange answer
- **WHEN** the answer is a web page, an error page or too long
- **THEN** it is ignored, and nothing from it appears on the screen

### Requirement: Credit for the weather data
The setup page, the README and the public site SHALL name Open-Meteo as the source of the weather data and mention its licence. The README and the site SHALL link to it.

#### Scenario: Reading the credit
- **WHEN** a grown-up opens the setup page
- **THEN** a small line names Open-Meteo as the source of the weather data
