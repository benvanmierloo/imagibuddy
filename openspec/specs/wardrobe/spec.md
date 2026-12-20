# wardrobe Specification

## Purpose

Defines the pieces a pet can wear and how the child chooses one. Covers:
- how pieces are earned: parties, milestones, ideas, and care in the other styles for a grown-up;
- the Bedroom's wardrobe button and panel, including locked tiles for pieces still to come;
- wearing one piece at a time, saved per animal;
- keeping the wardrobe out of the way of parties, bubbles and sleep.

## Requirements

### Requirement: Earned pieces
An animal's pieces SHALL be the gifts from its parties: the bow (kid), the star clip (teen), its own style's accessory (grown-up), and the flower crown, party hat, rainbow band and golden crown from its milestone parties (`life-stages`). It SHALL also earn the idea pieces, one for every 7 of its ideas that come true (`daily-surprises`), and, once grown up, the accessories of the other three styles through care (see "The other styles' accessories"). Each animal SHALL have its own pieces. A piece, once earned, SHALL never be lost.

#### Scenario: A foodie at day 20
- **WHEN** a foodie panda on day 20 has had every party so far
- **THEN** its pieces are the bow, the star clip, the chef hat and the flower crown, plus one idea piece for every 7 ideas that came true, plus any other style accessory it has earned since growing up

### Requirement: The other styles' accessories
A grown-up SHALL be able to earn the accessories of the three styles it did not settle on, by giving it that style's care after it has grown up:

| Accessory | Care that counts | Needed |
|---|---|---|
| tiara | a bath | 30 |
| sweatband | play (as the style counts it) | 40 |
| nightcap | a book, or a tuck-in within the bedtime hour | 18 |
| chef hat | a snack | 18 |

The care SHALL count as it does for the style (`life-stages` "Style counters"), at most 4 of each kind per hour. Counting SHALL start when the pet is grown up, or when this feature first runs for a pet that is already grown up; care given before then SHALL NOT count. The numbers are about six days of that care in a balanced day; caring more of one kind gets there sooner. When a count is reached, a banner SHALL say there is a present, using the pet's name ("Een cadeautje voor Mochi!" / "A present for Mochi!"), and the accessory SHALL pop on (see "A new piece goes on at its party"). Earning one SHALL NOT change the pet's style, its flourish or its party banner. Its own style's accessory SHALL still come only from the grown-up party.

#### Scenario: A foodie earns the tiara
- **WHEN** a grown-up foodie has had 29 counted baths since growing up and gets one more
- **THEN** after the bath, the banner "Een cadeautje voor Mochi!" shows, the tiara pops on, and the pet is still a foodie

#### Scenario: Mashing doesn't help
- **WHEN** the child gives a grown-up 10 snacks in one hour
- **THEN** only 4 of them count toward the chef hat

#### Scenario: Teen care doesn't count
- **WHEN** a sporty panda gave 25 baths as a kid and teen, then grows up
- **THEN** its tiara count starts at 0

#### Scenario: Already grown when the update lands
- **WHEN** a grown-up sleepyhead boots this firmware for the first time
- **THEN** its sweatband, tiara and chef hat counts all start at 0, and its nightcap is already earned

### Requirement: The wardrobe button
The Bedroom bar SHALL have a wardrobe button. It SHALL open the wardrobe for the animal on screen. While the pet has no pieces yet, or is asleep, away or at school, the button SHALL be shown as not available, and a tap on it SHALL do nothing.

#### Scenario: Baby has nothing to wear
- **WHEN** the active pet is a baby (it has no piece yet) and the Bedroom is shown
- **THEN** the wardrobe button is pale and a tap opens nothing

#### Scenario: Kid opens the wardrobe
- **WHEN** a kid who has its bow taps the wardrobe button
- **THEN** the wardrobe opens with the bow and "nothing" to choose from

### Requirement: Choosing what to wear
The wardrobe SHALL show the pet above it, a tile for each earned piece drawn as it looks on the pet, a "nothing" tile, and a close button. The tile being worn SHALL be marked. A tap on a piece SHALL put it on the pet at once with its pop, and a tap on "nothing" SHALL take the worn piece off. The pet SHALL wear one piece at a time. Closing SHALL keep the choice. Choosing SHALL change no need, star or point.

#### Scenario: Swap the chef hat for the bow
- **WHEN** the panda wears its chef hat and the child taps the bow tile
- **THEN** the chef hat is gone, the bow pops on, and the bow tile is marked

#### Scenario: Nothing
- **WHEN** the child taps "nothing"
- **THEN** the pet wears no piece, and stays that way after the wardrobe is closed

### Requirement: Pieces still to come
The wardrobe SHALL also show each milestone piece not earned yet as a locked tile, with a "?" and the day it comes (for example "dag 30"). It SHALL show the next idea piece as a locked tile too, with seven dots of which those already earned toward it are filled. For a grown-up, each other style's accessory not earned yet SHALL show as a locked tile with the picture of the care that earns it (soap for the tiara, a ball for the sweatband, a book for the nightcap, a treat for the chef hat) and a bar showing how far its count has come. Before grown-up, the style accessories SHALL show as one locked tile with "?" and "dag 7". A locked tile SHALL NOT be worn; a tap on it SHALL only make it wiggle.

#### Scenario: Waiting for day 30
- **WHEN** a grown-up on day 20 opens the wardrobe
- **THEN** the party hat's tile is locked and shows "dag 30" (Dutch) or "day 30" (English), and so do the tiles for days 50 and 100

#### Scenario: Halfway to the tiara
- **WHEN** a grown-up foodie with 15 counted baths opens the wardrobe
- **THEN** the tiara's tile is locked, shows the soap picture, and its bar is half full

#### Scenario: Four ideas toward the next piece
- **WHEN** 11 of the pet's ideas have come true
- **THEN** it has the first idea piece, and the next idea piece's locked tile shows four of its seven dots filled

### Requirement: A new piece goes on at its party
When a party or a present (from ideas or from care) gives a new piece, the pet SHALL put it on at that moment, replacing whatever was chosen. The child MAY choose something else afterwards.

#### Scenario: Party hat over the bow
- **WHEN** the pet wears the bow it chose and the day-30 party plays
- **THEN** the party hat pops on, and the wardrobe now marks the party hat

### Requirement: The choice is saved per animal
The worn choice, including "nothing", SHALL be saved per animal and kept across restarts, power loss and species swaps. The wardrobe's save SHALL hold, per animal, what has been earned beyond the life records (the last milestone celebrated, the milestone pieces, the count of ideas come true, the other styles' accessories and their counts) and the worn choice. It SHALL be its own versioned save, separate from the life records and the care save; the life records' saved layout SHALL NOT change. Missing or unknown data SHALL start fresh (no milestone, no ideas, newest gift worn) and SHALL never stop the device from starting. With no saved choice (for example the first boot after this feature arrives), the pet SHALL wear its newest gift, as before.

#### Scenario: Swap and back
- **WHEN** the panda wears the bow, the child switches to the duck and back
- **THEN** the panda still wears the bow

#### Scenario: First boot with the wardrobe
- **WHEN** a grown-up sporty panda boots this firmware for the first time
- **THEN** it wears its sweatband, as before the update

### Requirement: The wardrobe stays out of the way
While the wardrobe is open, the pet's needs SHALL keep running as usual, and the wardrobe SHALL close by itself when the screen goes dark, when the pet falls asleep or leaves, or after 60 s without a touch. The wardrobe SHALL be built when it opens and released when it closes, so it costs no memory while closed. Every text in it SHALL come from the shared Dutch/English text table.

#### Scenario: Left open
- **WHEN** the wardrobe is open and nobody touches the screen for 60 s
- **THEN** it closes and the Bedroom is shown with the chosen piece still on
