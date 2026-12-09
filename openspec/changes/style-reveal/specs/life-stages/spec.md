# Spec Delta

## ADDED Requirements

### Requirement: Grown-up party names the style
After its "grown up" banner, the grown-up party SHALL show a second banner that names what the pet loves, following its settled style: bath time for sparkly, playing for sporty, bedtime stories for sleepyhead, snacks for foodie. The banner SHALL use the pet's name and come from the shared Dutch/English text table. Kid and teen parties SHALL show no second banner.

#### Scenario: Foodie in Dutch
- **WHEN** the grown-up party plays for "Bao", whose style is foodie, and the language is Dutch
- **THEN** the banner "Bao is nu volwassen!" is followed by "Bao houdt van snoepjes!", and the chef hat appears

#### Scenario: Sporty in English
- **WHEN** the grown-up party plays for "Bao", whose style is sporty, and the language is English
- **THEN** the second banner reads "Bao loves to play!"

#### Scenario: Skipped straight to grown-up
- **WHEN** a kid becomes a grown-up while the device is off, and its party plays
- **THEN** the one party shows both the grown-up banner and the style banner

#### Scenario: Teen party has no style banner
- **WHEN** the teen party plays
- **THEN** only the teen banner is shown

#### Scenario: Long accented name
- **WHEN** the grown-up party plays for a sleepyhead named "Anaïsëlé"
- **THEN** the second banner shows the whole name and the whole sentence

### Requirement: Teens hint at their style
While home, content and awake, a teen SHALL now and then do the idle flourish of the style it would get if it grew up now (sparkle, hop, yawn or snack bubble), about every 8 minutes, so less often than a grown-up. The hint SHALL follow the care as it changes. A teen SHALL NOT wear a style accessory. Babies and kids SHALL do no style flourish.

#### Scenario: Teen hints at sporty
- **WHEN** a teen has had far more weighted play than other care, and is home, content and awake for about 8 minutes
- **THEN** it gives a hop, and it still wears its star clip, not a sweatband

#### Scenario: The hint follows the care
- **WHEN** a teen's leading style is sporty, and it is then given enough snacks that foodie takes the lead
- **THEN** its next hint is a snack picture bubble instead of a hop

#### Scenario: Kid gives no hint
- **WHEN** a kid is content and awake at home for a long time
- **THEN** it does no style flourish
