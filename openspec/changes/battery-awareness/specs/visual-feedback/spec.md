# Spec Delta

## MODIFIED Requirements

### Requirement: Asking for a low need
While a need is below 40, the pet SHALL ask for it with its thought bubble showing what fixes it. The lowest need wins, with ties in the order Hunger, Thirst, Fun, Hygiene. The pictures are: Hunger, the animal's own food (none if it has no food art); Thirst, a drink glass; Fun, a ball; Hygiene, soap. A sick pet SHALL wish for medicine instead. A wish SHALL show for about 3.8 s, at least every 16 s, or every 32 s while the battery's plug thought takes its turn (`battery`). There SHALL be no other need-ask bubble; the plug is not a need-ask.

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
- **THEN** the food wish stops, and the next bubble shows the next lowest need's wish, or a daydream if none is below 40

#### Scenario: Low battery shares the bubble
- **WHEN** Thirst is 35 and the battery is low
- **THEN** the drink glass still shows at least every 32 s, with the plug thought between
