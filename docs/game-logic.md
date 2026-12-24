# Game logic

What happens when, and what triggers what. This is a summary for the curious; the specs under
[`openspec/specs/`](../openspec/specs/) are the source of truth, and each section links its spec.

## The world clock

Every need timer runs on a **world clock**, not the wall clock:

| When | World clock |
|---|---|
| Awake at home | real speed |
| At school | ¼ speed |
| Night (bedtime to wake time, default 20:00–07:00) | paused, tucked in or not |
| At grandma's | paused |
| In a game | paused, for every animal |
| A baby or kid napping | its needs don't drop |

Babies use up their needs 1.5× as fast, kids 1.25×. Spec: [care-rules](../openspec/specs/care-rules/spec.md).

## Needs

Four needs, 0–100. Meters are green from 60, yellow from 30 and red below 30.

| Need | Runs out in | Notes |
|---|---|---|
| Hunger | about 6 h 40 | drops to 25 every morning (the pet wakes hungry) |
| Thirst | about 4 h 30 | drops to 30 every morning |
| Fun | about 8 h | |
| Hygiene | no timer of its own | a poop appears every 70 min (up to 4), each one −15 Hygiene |

Below 40, the pet **wishes** for the lowest need in its thought bubble (its food, a drink, a ball or soap;
medicine when sick). Tapping the bubble or a meter goes to the room that helps.

## Care actions

| Action | Room | Effect | Refused when |
|---|---|---|---|
| Meal | Kitchen | Hunger to 100 | Hunger ≥ 80 ("I'm full!") |
| Drink | Kitchen | +50 Thirst | Thirst ≥ 80 ("I'm not thirsty!") |
| Snack | Kitchen | +15 Fun, +10 Hunger, +2 weight | Hunger is 100 |
| Bath | Bathroom | scrub about 500 px: +40 Hygiene, all poop gone | |
| Medicine | Bathroom | cures sickness | not sick (button is pale) |
| Book | Bedroom | reading; counted books teach tricks | |
| Bedtime | Bedroom | blanket on, lamp off: asleep, lights out | outside the night window, or tucked in and asleep (pale) |
| Wardrobe | Bedroom | choose what the pet wears (see Wardrobe) | no piece yet, asleep, away or at school (pale) |
| Play | Games corner, Grove | +25 Fun, −1 weight | |
| Cuddle | anywhere | rub the pet: +3 Fun per 60 px of rubbing | |

**Play** is a game with at least one catch or pair, a quick play, kicking the ball, or a visit to the pond,
swing or treehouse. After a meal or snack, FEED rests for 5 minutes, and DRINK for 3 minutes after a drink.
A refused action changes nothing at all.

**Weight** (10–40, starting at 20) only changes the pet's body width. It drifts one step back toward 20
every 2 hours and never has a penalty.

## Stars and the grove

| Trigger | Result |
|---|---|
| A meal, drink, play or finished bath when that meter was below 60 | one star |
| A cuddle of at least 3 beats when Fun was below 60 | one star |
| The first tuck-in of the night | one star |
| The same kind of care again within the hour | the care works, no star |
| Snacks, books, medicine | no star |
| 6 stars in one grove day | a **good-care day** |

A grove day runs from 03:00 to 03:00, so a late tuck-in still counts for the evening. Good-care days unlock:

| Good-care days | Unlock |
|---|---|
| 1 | flowers (one more each good day, up to 8) |
| 3 | a pond |
| 5 | a swing |
| 8 | a treehouse |

The next morning, at the child's first touch, a banner says "Je tuin groeit!" and the new unlock
sparkles. Days with fewer stars simply don't count, and nothing is ever taken away. Spec:
[grove-progression](../openspec/specs/grove-progression/spec.md).

## Sick and grandma's

| Trigger | Result |
|---|---|
| Hunger or Hygiene at 0 for 2 hours (world time) | sick |
| Medicine, or any two care actions while sick | better |
| Sick for 24 hours, or holiday mode in the settings (every animal) | on holiday at grandma's, and the screen says so: hidden, clock paused, a house in the Grove |
| Tap the house | home, every need at least 50, nothing lost, and a welcome banner with hearts (none in school hours: it goes on to school) |

Thirst and Fun at 0 never make it sick. Spec: [care-rules](../openspec/specs/care-rules/spec.md).

## Night and school

| Trigger | Result |
|---|---|
| Bedtime | the night window starts; the screen lights up with the bedtime button ready |
| Bedtime (blanket and lamp) | asleep, lights out, dark a minute later |
| Not tucked in within an hour of bedtime | a grumpy mood the next morning, for up to 30 min (mood only) |
| A care action at night | awake for 5 minutes, then asleep again; bedtime can tuck it back in at once |
| Wake time | Hunger and Thirst drop to their morning values; the screen lights up |
| School start (per weekday, default Mon–Fri 08:30–15:30) | the pet goes too: hidden, clock at ¼ |
| HOME during school | every animal comes home for the rest of that day's school time |
| School end | home again; the screen lights up |

There is no school on the hatch day, on school holidays, or without a network clock. School holidays are the ones typed on
the setup page and the ones found for the chosen school region, which the pet reads again every night. A typed holiday
replaces every found one it overlaps; the rest of the found ones keep counting. A failed night keeps the known dates.

## Growing up

| Trigger | Result |
|---|---|
| 50 taps on the egg (at most 2 counted per second) | it hatches and the name keyboard opens |
| A tap on the egg screen's back arrow (shown when another animal has hatched) | back to the pet that was on screen before (after a restart: a hatched pet); the egg keeps its warmth and cracks |
| OK on the name keyboard | it asks "Heet ik …?": "Ja!" saves the name, "terug" goes back to the letters |
| A 3 s hold on the pet's name in the top bar | the name keyboard with the current name, and a back arrow that keeps it; nothing but the name changes |
| Day 3 / 5 / 7 since hatching | kid / teen / grown-up |
| A new stage | a party at the next touch, with a gift: a bow (kid), a star clip (teen), the style's accessory (grown-up) |
| Day 14 / 30 / 50 / 100, once grown up | a milestone party at the next touch (after any growing-up party, once no banner shows): confetti, "… is 2 weken!" / "… is 1 maand!" / "… is 50 dagen!" / "… is 100 dagen!", and a flower crown / party hat / rainbow band / golden crown |

A new piece goes on at its party. Missed milestones give every skipped piece in one party, for the highest
day reached. Each milestone is celebrated once and never taken back. Without network time the day count stops
at 46: days 14 and 30 still come, days 50 and 100 wait for network time.

A baby naps about 20 minutes after 90 minutes awake, and a kid after 3 hours. Until it is grown up, care adds
to its **style**:

| Care | Style | Grown-up accessory | Idle flourish |
|---|---|---|---|
| Bath | sparkly | tiara | a sparkle |
| Play | sporty | sweatband | a hop |
| Books, a tuck-in within the bedtime hour | sleepyhead | nightcap | a yawn |
| Snacks | foodie | chef hat | a snack bubble |

Each count is weighted by how often that care normally happens, and the highest wins when the pet grows up.
Teens show the flourish of the style they're heading for. Spec:
[life-stages](../openspec/specs/life-stages/spec.md).

## Wardrobe

Each animal keeps every piece it earns, and wears one at a time:

| Pieces | How they are earned |
|---|---|
| bow, star clip | the kid and teen parties |
| tiara, sweatband, nightcap or chef hat | the grown-up party gives the style's accessory; a grown-up earns the other three through care (below) |
| flower crown, party hat, rainbow band, golden crown | the milestone parties at days 14, 30, 50 and 100 |
| sun hat, beanie, bunny ears, headphones, feather, cherry clip | one for every 7 of the day's ideas that come true, in that order |

A grown-up also earns the accessories of the three styles it did not settle on, by giving that care after it
has grown up:

| Accessory | Care that counts | Needed |
|---|---|---|
| tiara | a bath | 30 |
| sweatband | play | 40 |
| nightcap | a book, or a tuck-in within the bedtime hour | 18 |
| chef hat | a snack | 18 |

The care counts as it does for the style, at most 4 of each kind an hour, and only from the day the pet is
grown up (care before then does not count, nor before this existed for a pet that was already grown up). The
numbers are about six days of that care in a balanced day. When a count is reached, a banner says "Een cadeautje
voor Mochi!" and the accessory goes on. Its own style's accessory comes only from the grown-up party, and earning
another never changes the style.

The wardrobe button in the Bedroom opens a panel under the pet: "nothing", every owned piece, and locked tiles
for what is still to come (each milestone piece with "?" and its day, the next idea piece with seven dots, filled
for the ideas done toward it, and for a grown-up each other style's accessory not earned yet, with the picture of
its care and a bar of how far the count has come; before grown-up one "?" tile with "dag 7"). A tap puts a piece
on at once, or "nothing" takes it off; a locked tile only wiggles. A new piece from a party or a present goes on at once, over the choice. The choice is saved per animal
and kept through restarts and swaps; with no choice the pet wears its newest milestone piece, else its newest
gift. Choosing changes no need, star or point. The wardrobe closes on its button, when the screen goes dark,
when the pet falls asleep or leaves, and after 60 s without a touch; needs keep running while it is open. Spec:
[wardrobe](../openspec/specs/wardrobe/spec.md) (synced from the fresh-days-and-wardrobe change when it is archived).

## Every day

Each hatched, named animal has its own surprise each day (a grove day, 03:00 to 03:00), picked when the day is first
seen and kept through restarts: one scene, a visitor or weather, and one idea (see Today's idea). The scene is never
the one of the last day the animal was seen, and the same visitor doesn't come back within its last three seen days.
An egg or an unnamed pet has no surprise.

**The visitor.** On a visitor day a small critter comes to the Grove, one that lives in the animal's world:

| World | Its visitors |
|---|---|
| bamboo grove (panda), meadow (groundhog) | butterfly, ladybug, snail, bird, hedgehog, frog |
| marsh (duck) | butterfly, ladybug, snail, bird, frog |
| lagoon (flamingo) | butterfly, snail, bird, frog |
| savanna (giraffe), plains (cheetah) | butterfly, ladybug, bird, hedgehog |
| peaks (dragon) | butterfly, ladybug, snail, bird |

It is there in the Grove all day, whenever the pet is home and awake, outside the night window (bedtime to wake time);
not while the pet is away or at school, and a restart doesn't send it away. The butterfly flutters in the air to the
right of the pet; the others crawl, hop, trot or leap in the grass to its left, between the screen edge and the
treehouse's trunk. Tap it as often as you like. When the pet is free (the rule for visiting the pond, swing or
treehouse: awake, well, home and idle), it hops over and they play a moment together that fits the visitor, with
hearts, then it hops back; that counts as a quick play, like an unlock visit. Otherwise the visitor only does its move
(a loop, a hop, a peek, a leap) and the pet looks at it with a few hearts. The first tap of the day counts as meeting
it (for tomorrow's dream), and it stays. When bedtime comes while it is in the Grove, it does its move once more as a
goodbye and leaves by the nearest edge, and it doesn't come back that day. Meeting it changes no need, star or level on
its own (only a moment together does, as a quick play). Spec: [daily-surprises](../openspec/specs/daily-surprises/spec.md)
(synced from the fresh-days-and-wardrobe change when it is archived).

**The weather.** On a weather day the Grove shows it all day, outside the night window (bedtime to wake time), and
only in the Grove (no rain in the Kitchen):

| Weather | What you see |
|---|---|
| rain | drops fall, a puddle lies in the grass right of the pet, under the swing's feet |
| snow day | rain in the snow season (1 Dec to 31 Jan, 15 Feb to the end of February) with a known date: snow falls and a snow pile lies there instead |
| wind | leaves blow sideways across the scene and the grass bends twice as far |

The weather takes the place of the season's drifting particles for the day; the season's props (the snow along the
horizon) stay. Without network time the date is unknown, so it is never a snow day (always rain). A tap on the
puddle or the snow pile while the pet is awake, well, home and idle: it goes over, jumps in with a splash of drops or
snow and comes back, a quick play (Fun, and a play star when Fun was low), like visiting the pond. Otherwise the
puddle only ripples, the pile only puffs. Weather changes no need on its own.

**The real weather.** With a home town (chosen on the setup page), the pet fetches the forecast once a night, right after
its 03:00 time check, and the Grove follows it hour by hour:

| The hour | What you see |
|---|---|
| clear | the blue sky without clouds |
| a few clouds | the usual sky with its drifting clouds |
| overcast | a grey sky with a bank of clouds; no sun, moon or stars |
| rain | the grey sky, drops and the puddle, which stays an hour longer than the rain |
| snow | the grey sky, flakes and the snow pile, which stays until 03:00 |
| windy | leaves blow and the grass bends further; when it also rains or snows, only the grass |
| the first dry, bright hour after rain, by day | a rainbow |

In the night window nothing falls or blows, but the sky stays grey when it is overcast. The windows of the rooms turn grey
too. While there is a forecast, every day has a visitor beside the real weather (the same one doesn't come back within two
seen days), and the random weather days above don't come. The forecast reaches about two days ahead. If a night's check
fails, the pet goes on with what it has; when that runs out, or without a home town, the random weather days are back.

**Weather thoughts.** On a daydream's turn (so after any wish and the plug) the pet can think of the weather: of its beanie
when today gets no warmer than 5 °C, of its sun hat when it gets 25 °C or more. Only if it has that piece and isn't
wearing it, and at most every second turn, so today's idea keeps showing. In the last two hours before bedtime it dreams
once of a snow cloud, with the purple "z", when snow is forecast for the next day. A tap on these does nothing special.

**The moon.** At night the Grove's moon has the shape it really has that night (lit on the right while it grows, on the
left while it shrinks), at one fixed place at the top right; the bedroom window shows the same shape. It comes from the
date alone, without network. The sun moves along its arc between the real sunrise and sunset of the home town (without one:
of the time zone's city).

**The morning dream.** At the first touch of a day with the pet awake and home, it tells its dream: for about 5 s
its thought bubble shows yesterday's highlight with a small purple "z" in the corner. That is the idea it got to
do yesterday, else the visitor it met, else one of its own daydreams (also after a day it wasn't seen). It shows
in any mood (a grumpy or hungry morning still tells its dream), ahead of a need wish, which follows as usual; not
while the pet is asleep or busy (then it waits and comes back). Once a day, also after a restart, and none on the
hatch day.

The morning's order: a growing-up party (at a touch), then a milestone party (at the next touch, once no banner
shows), then the grove's "Je tuin groeit!" (at a touch, once the party has played and no banner shows), and the
birthday or New Year greeting (it comes as soon as the screen is first bright that day). The dream comes last: it
waits until all of these have played and their banners are gone, and then follows without another touch. While one
of them still waits for a touch (the tap that wakes a dark screen starts no party), need wishes keep their turns.

## Today's idea

Each hatched, named animal has one idea a day (a grove day, 03:00 to 03:00), picked when the day is first
seen and kept through restarts. It is never the same as the previous idea:

| Idea | Possible when | Comes true with | A tap on its bubble goes to |
|---|---|---|---|
| visit the pond, swing or treehouse | that unlock shows in the Grove | a visit to it | the Grove |
| read a book | always | a counted book | the Bedroom |
| play Catch / Memory | always | a game with at least one catch / pair | the Games corner |
| have a bath | always | a finished bath | the Bathroom |
| get a cuddle | always | a cuddle of at least 3 beats | (stays) |

The idea shows in the thought bubble, with a small gold sparkle (the idea mark), in place of a daydream: when no
need is below 40, the pet is happy, awake, home and not busy. A need wish and the low-battery plug always come
first (and once a day, before all of them, the morning dream). Its pictures never look like a wish (a tub with a duck, not soap; a hug, not a heart). A tap on it only
moves to the room; nothing starts there.

When the idea comes true, the care works as usual, then the pet dances with hearts and the banner says
"Mochi is zo blij!". This happens once a day; after that the bubble shows daydreams again. It gives no star,
point or need, and an idea that doesn't happen is simply gone the next day. Every 7th idea that comes true
brings the next idea piece (see Wardrobe): a second banner "Een cadeautje voor Mochi!" follows, and the piece
pops on. After the sixth piece (42 ideas), ideas still bring the dance and banner, but no present. The count
never goes down and survives power loss. Spec: [daily-surprises](../openspec/specs/daily-surprises/spec.md)
(synced from the fresh-days-and-wardrobe change when it is archived).

## Tricks and games

| Trigger | Result |
|---|---|
| A game with something caught or found, or a cuddle of 3+ beats | one play point |
| 3 / 7 play points | learns flip / dance |
| 2 / 4 / 7 / 10 / 14 counted books (at least 20 min apart) | learns wink / bow / peekaboo / wiggle / big jump |
| Tap the pet | a random learned trick, or a hop |
| Happy and idle in the Grove | shows off a trick every 45–90 s |

**Catch** lasts 15 seconds: steer the pet under the animal's own falling food (1 point, a star is 2).
**Memory** is 12 cards, six pairs of animal faces, no timer. Games end after 60 s without a touch. Specs:
[play-activities](../openspec/specs/play-activities/spec.md), [mini-games](../openspec/specs/mini-games/spec.md).

## Many animals

Every hatched animal follows all of the above on its own, on screen or not; an egg waits frozen until
it is picked. Care only reaches the animal on screen. The picker shows one badge per animal: a house at
grandma's, a moon at night until tucked in, otherwise its wish. A dot on the animals button means
another animal needs care.

## Off, dark and battery

| Trigger | Result |
|---|---|
| 2.5 min without a touch | the pet dozes |
| 30 s later | the screen dims |
| 1 min later, or a short BOOT press | dark (light sleep); the day goes on under the normal rules |
| A tap or BOOT on a dark screen | wakes; that tap does nothing else |
| Switched back on after being off | catches up the gap: night counts 0, school ¼, at most 4 hours, never below 25. "I napped" after 15+ min |
| Battery below about 20% | the plug thought now and then; red battery in the picker |
| Battery empty (about 3.45 V) | saves, shows "Charge me!", goes dark until charged |

Without a network clock at boot there is no school, night window or catch-up: the pet sleeps after 2 hours
without a touch instead. Specs: [power-saving](../openspec/specs/power-saving/spec.md),
[battery](../openspec/specs/battery/spec.md).
