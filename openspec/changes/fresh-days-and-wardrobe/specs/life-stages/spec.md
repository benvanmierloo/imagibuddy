# Spec Delta

## ADDED Requirements

### Requirement: Milestone parties
A grown-up SHALL get a milestone party on **day 14, day 30, day 50 and day 100**, counted as the stages are, from its hatch day. A milestone party SHALL wait like a growing-up party (home, awake, not busy, and a touch), and SHALL come after any pending growing-up party and once no banner is showing. It SHALL show confetti, a banner with the pet's name and its age, and its piece popping on:

| Day | Banner (Dutch / English) | Piece |
|---|---|---|
| 14 | "Mochi is 2 weken!" / "Mochi is 2 weeks old!" | flower crown |
| 30 | "Mochi is 1 maand!" / "Mochi is 1 month old!" | party hat |
| 50 | "Mochi is 50 dagen!" / "Mochi is 50 days old!" | rainbow band |
| 100 | "Mochi is 100 dagen!" / "Mochi is 100 days old!" | golden crown |

Each milestone SHALL be celebrated at most once, and a celebrated milestone SHALL never be taken back, even if the clock moves backwards.

#### Scenario: Two weeks old
- **WHEN** the panda "Mochi" hatched on 1 December, and the child touches the screen on 14 December (day 14) once Mochi is awake and home
- **THEN** confetti plays, the banner reads "Mochi is 2 weken!", and the flower crown pops on

#### Scenario: Already past day 14 when this arrives
- **WHEN** a grown-up on day 16 boots this firmware for the first time
- **THEN** at the next touch one party plays for day 14 and gives the flower crown

#### Scenario: Several milestones missed
- **WHEN** a grown-up last seen on day 12 is next used on day 35
- **THEN** exactly one party plays, for day 30, and both the flower crown and the party hat are recorded as received, with the party hat worn

#### Scenario: Party survives power loss
- **WHEN** the day-30 party is pending and the battery runs flat before anyone sees it
- **THEN** the party plays after power returns, at the next touch while the pet is awake and home

#### Scenario: Grown-up party and milestone on one morning
- **WHEN** a teen is not used from day 6 to day 15, then the child touches the screen
- **THEN** the grown-up party plays first, and the day-14 party plays at the next touch after it

### Requirement: Milestones need the calendar past day 46
Without a valid clock, the day count from powered-on time SHALL still raise milestones for days 14 and 30, but stops counting at about day 46. Days 50 and 100 SHALL then wait until a valid clock is available, and play once the calendar day reaches them.

#### Scenario: No network for two months
- **WHEN** a pet has never had a valid clock and has been powered on for 60 days
- **THEN** the day-14 and day-30 parties have played, and the day-50 party waits for network time

### Requirement: Milestone data survives power loss
Which milestone was last celebrated, and the milestone pieces, SHALL be saved per animal and survive restarts and power loss (`wardrobe` says where). The life records' saved layout SHALL NOT change.

#### Scenario: Restart after the party
- **WHEN** the day-14 party played and the device restarts
- **THEN** no day-14 party plays again, and the flower crown is still earned

## MODIFIED Requirements

### Requirement: Party gifts
Each party SHALL give a gift accessory:
- becoming a kid gives a bow;
- becoming a teen gives a star clip;
- becoming a grown-up gives the accessory of the pet's style;
- each milestone party gives its piece (see "Milestone parties").

Gifts for skipped stages and skipped milestones SHALL still be given. A new gift SHALL be put on at its party, whatever was chosen before. Afterwards, the pet SHALL wear what the child chose in the wardrobe (`wardrobe`), which may be "nothing". Until the child has chosen, it SHALL wear its most recent gift.

#### Scenario: Teen party gift
- **WHEN** the teen party plays
- **THEN** a star clip appears on the pet's head and replaces the bow

#### Scenario: Skipped kid party
- **WHEN** a baby jumps straight to teen across a power loss
- **THEN** both the bow and the star clip are recorded as received, and the star clip is worn

#### Scenario: New gift over "nothing"
- **WHEN** a kid's child chose "nothing" in the wardrobe and the teen party plays
- **THEN** the star clip pops on and is worn

#### Scenario: Chosen piece stays on
- **WHEN** a grown-up has chosen its bow in the wardrobe and the device restarts
- **THEN** it wears the bow, not its newest gift
