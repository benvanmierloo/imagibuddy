# Spec Delta

## MODIFIED Requirements

### Requirement: Season from the date
When the local date is known, the scene SHALL show an ambient decoration for the season. Northern-hemisphere dates are used.

| Dates | Decoration |
|---|---|
| Dec 1 – Jan 31, Feb 15 – end of Feb | snow falling, snow along the horizon |
| Feb 1 – Feb 14 | little hearts drifting up |
| Mar 1 – May 31 | blossom petals drifting down |
| Jun 1 – Aug 31 | none |
| Sep 1 – Nov 30 | leaves drifting down |

The decoration SHALL update when the date changes without a reboot. Whenever drops, flakes or blown leaves show as weather (`daily-surprises`, `real-weather`), they SHALL replace the season's drifting particles in the Grove; the season's props (such as snow along the horizon) SHALL stay. While a forecast covers the current hour, the season's falling snow SHALL NOT show: flakes then fall only when the forecast says snow. Hearts, petals and autumn leaves SHALL still drift in dry weather.

#### Scenario: Winter
- **WHEN** there is no forecast and the date is January 10
- **THEN** snowflakes fall gently over the scene and snow lines the horizon

#### Scenario: Sunny winter day
- **WHEN** the date is January 10 and the forecast says clear
- **THEN** no snowflakes fall, and snow still lines the horizon

#### Scenario: February hearts
- **WHEN** the date is February 5 and it is dry
- **THEN** little hearts drift up instead of snow

#### Scenario: Summer
- **WHEN** the date is July 4 and it is dry
- **THEN** no seasonal particles or props are shown

#### Scenario: Wind in autumn
- **WHEN** the date is October 12 and it is windy and dry
- **THEN** the Grove shows the wind's sideways leaves instead of the season's falling leaves
