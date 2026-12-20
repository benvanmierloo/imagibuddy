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

The decoration SHALL update when the date changes without a reboot. On a weather day (`daily-surprises`), the day's weather SHALL replace the season's drifting particles in the Grove for that day; the season's props (such as snow along the horizon) SHALL stay.

#### Scenario: Winter
- **WHEN** the date is January 10
- **THEN** snowflakes fall gently over the scene and snow lines the horizon

#### Scenario: February hearts
- **WHEN** the date is February 5
- **THEN** little hearts drift up instead of snow

#### Scenario: Summer
- **WHEN** the date is July 4
- **THEN** no seasonal particles or props are shown

#### Scenario: Wind in autumn
- **WHEN** the date is October 12 and it is a wind day
- **THEN** the Grove shows the wind's sideways leaves instead of the season's falling leaves

### Requirement: Asking for a low need
While a need is below 40, the pet SHALL ask for it with its thought bubble showing what fixes it. The lowest need wins, with ties in the order Hunger, Thirst, Fun, Hygiene. The pictures are: Hunger, the animal's own food (none if it has no food art); Thirst, a drink glass; Fun, a ball; Hygiene, soap. A sick pet SHALL wish for medicine instead. A wish SHALL show for about 3.8 s, at least every 16 s, or every 32 s while the battery's plug thought takes its turn (`battery`). Once a day, the morning dream (`daily-surprises`) SHALL take the bubble's first turn ahead of a wish. There SHALL be no other need-ask bubble; the plug, the dream and today's idea are not need-asks.

#### Scenario: Thirsty pet asks
- **WHEN** Thirst is 35, the other needs are higher, and the pet is awake, well and idle
- **THEN** within 16 s a thought bubble with a drink glass appears by its head, and no small speech bubble asks for the same thing

#### Scenario: Hungry panda
- **WHEN** the panda's Hunger is the lowest need, below 40
- **THEN** its wish bubble shows the panda's own food, the same item FEED drops for it

#### Scenario: Sick pet
- **WHEN** the pet is sick and its Hygiene is 10
- **THEN** its wish bubble shows medicine, not soap

#### Scenario: No nagging while asleep
- **WHEN** a need is low and the pet is asleep
- **THEN** no wish bubble appears until the pet is awake

#### Scenario: Busy pet
- **WHEN** a need is low and the pet is reading, eating, being bathed, tucked in, in a game, at a party or away, or the picker is open
- **THEN** no wish bubble appears until that ends

#### Scenario: Egg
- **WHEN** the active animal is still an egg or not yet hatched
- **THEN** no wish or daydream bubble appears

#### Scenario: Wish granted
- **WHEN** the pet wishes for food and the child presses FEED so Hunger rises to 40 or above
- **THEN** the food wish stops, and the next bubble shows the next lowest need's wish, or today's idea or a daydream if none is below 40

#### Scenario: Low battery shares the bubble
- **WHEN** Thirst is 35 and the battery is low
- **THEN** the drink glass still shows at least every 32 s, with the plug thought between

#### Scenario: The dream goes first
- **WHEN** Hunger is 25 after wake time and the morning dream is due
- **THEN** the dream shows once, then the food wish

### Requirement: Happy daydreams
When the pet has no wish and is content, its thought bubble SHALL show today's idea until it is done (`daily-surprises`), and after that the animal's own daydream pictures, one at a time in turn. Each SHALL stay about 3.8 s, with about 20 s between them. Daydreams SHALL NOT show while the pet shows any other mood, or when the conditions that pause a wish apply.

#### Scenario: All needs fine
- **WHEN** every need is at 40 or above, the pet is well, awake, at home and idle, and today's idea is done
- **THEN** a thought bubble with one of its daydream pictures appears now and then, and the next one shows a different picture

#### Scenario: Idea first
- **WHEN** every need is at 40 or above, the pet is content, and today's idea is Memory and not done yet
- **THEN** the bubble shows the Memory idea with its idea mark instead of a daydream

#### Scenario: Grumpy morning
- **WHEN** every need is at 40 or above and the pet is grumpy after a missed bedtime
- **THEN** no daydream or idea appears

#### Scenario: A wish takes over
- **WHEN** a daydream is due but Thirst has dropped to 38
- **THEN** the bubble shows the drink glass instead of a daydream picture
