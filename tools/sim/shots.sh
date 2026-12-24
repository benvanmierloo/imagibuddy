#!/bin/sh
# Headless look-check screenshots (gitignored).
#   bun run sim:shots                 the panda      -> tools/sim/shots/
#   bun run sim:shots <species>       one species    -> tools/sim/shots/<species>/
#   bun run sim:shots all             every cut species (panda in shots/, others in shots/<sp>/)
# Builds the simulator if needed. One PNG per emotion (emotion_<name>.png) plus
# the rig checks (gaze, blink, mouth, baby, body width, tween, away, picker
# round-trip, animations, idle tics) and the visitor's moments (meet_<kind>.png).
set -e
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
S="$ROOT/tools/sim/build/pet_sim"
SP="${1:-panda}"
if [ "$SP" = "all" ]; then
  for sp in $(sh "$ROOT/tools/sim/run.sh" --list-species); do sh "$0" "$sp"; done
  exit 0
fi
if [ "$SP" = "panda" ]; then OUT="$ROOT/tools/sim/shots"; else OUT="$ROOT/tools/sim/shots/$SP"; fi
mkdir -p "$OUT"
sh "$ROOT/tools/sim/run.sh" --list-emotions > "$OUT/.emotions"   # builds once
q() { "$S" --species "$SP" "$@" > /dev/null; }

for e in $(cat "$OUT/.emotions"); do
  q --shot "$OUT/emotion_$e.png" --emotion "$e" --frames 40
done
rm -f "$OUT/.emotions"

q --shot "$OUT/rest.png"          --frames 40
q --shot "$OUT/eyes_left.png"     --frames 40 --pointer 10,90
q --shot "$OUT/eyes_right.png"    --frames 40 --pointer 310,90
q --shot "$OUT/eyes_up.png"       --frames 40 --pointer 160,0
q --shot "$OUT/eyes_down.png"     --frames 40 --pointer 160,239
q --shot "$OUT/blink_half.png"    --frames 40 --blink 1
q --shot "$OUT/blink_closed.png"  --frames 40 --blink 2
q --shot "$OUT/mouth_touch.png"   --frames 40 --pointer 160,170 --press   # finger on the belly
q --shot "$OUT/press_sky.png"     --frames 40 --pointer 300,30 --press    # off the pet: no mouth
q --shot "$OUT/baby.png"          --frames 40 --baby
q --shot "$OUT/baby_left.png"     --frames 40 --baby --pointer 10,150
# Body width from weight (visible-weight): only the body stretches; the head and the feet stay,
# and the riders (tail, book) stay attached. 0.85 = weight 10, 1.25 = weight 40.
q --shot "$OUT/weight_slim.png"   --frames 40 --width 0.85
q --shot "$OUT/weight_round.png"  --frames 40 --width 1.25
q --shot "$OUT/tween_mid.png"     --frames 30 --toggle-at 20
q --shot "$OUT/away.png"          --frames 40 --away
q --shot "$OUT/picker_return.png" --frames 40 --picker-at 20
q --shot "$OUT/picker_faces.png"  --frames 2 --faces                         # every species' face tile
# Every-animal-alive D9: the picker's badges (food, moon, house, none; then every kind) and the animals
# button's marker dot on both Grove pages. Look for: a badge in each tile's top-right corner that does not
# cover the face or the name, and the dot on the animals button's rim, clear of the face.
q --shot "$OUT/picker_badges.png"      --frames 2 --picker-badges
q --shot "$OUT/picker_badges_all.png"  --frames 2 --picker-badges all
# Battery-awareness D4: the picker's bottom row with its battery icon (3900 = green, 3 steps; 3655 = red, 1 step;
# 0 = no cell, no icon), and the widest row with the "more" button. Look for: the row inside 320 px, the icon
# centred on the buttons' height and clear of the gear.
q --shot "$OUT/picker_battery_ok.png"       --frames 2 --picker-battery 3900
q --shot "$OUT/picker_battery_low.png"      --frames 2 --picker-battery 3655
q --shot "$OUT/picker_battery_none.png"     --frames 2 --picker-battery 0
q --shot "$OUT/picker_battery_ok_more.png"  --frames 2 --picker-battery 3900 more
q --shot "$OUT/animals_dot.png"        --frames 40 --room 2 --animals-dot
q --shot "$OUT/animals_dot_away.png"   --frames 40 --page 5 --away --animals-dot
q --shot "$OUT/swap_return.png"   --frames 40 --swap-at 20
q --shot "$OUT/night.png"         --frames 40 --night
# safer-choices: the egg screen with and without its back arrow (day and night), and the questions. Look for: the arrow
# round, top left, clear of the egg; "terug" left in pink and "Ja!" right in green; the keypad's bottom row delete,
# accents, OK; the back arrow only on the renaming keypad; the longest accented name inside the screen.
q --shot "$OUT/egg.png"            --frames 5 --egg 70
q --shot "$OUT/egg_back.png"       --frames 5 --egg 70 --egg-back
q --shot "$OUT/egg_back_night.png" --frames 5 --egg 40 --egg-back --night
if [ "$SP" = "panda" ]; then
  q --shot "$OUT/egg_ask.png"         --frames 5 --egg-ask
  q --shot "$OUT/namepad.png"         --frames 5 --namepad Mochi
  q --shot "$OUT/namepad_rename.png"  --frames 5 --namepad Lola --rename
  q --shot "$OUT/name_ask_nl.png"     --frames 5 --namepad "Anaïsëlé" --ask
  q --shot "$OUT/name_ask_en.png"     --frames 5 --namepad "Anaïsëlé" --ask --lang en
fi
q --shot "$OUT/sad_left.png"      --frames 40 --emotion sad --pointer 10,90       # fixed eyes stay, head leans
q --shot "$OUT/sleepy_touch.png"  --frames 40 --emotion sleepy --pointer 160,170 --press   # asleep: no mouth
q --shot "$OUT/baby_sad.png"      --frames 40 --emotion sad --baby      # fixed eyes scale with the head
q --shot "$OUT/baby_sick.png"     --frames 40 --emotion sick --baby     # overlays scale with their part
# Animations on the rig (group 5). Eating and play run under Excited (as on the
# board): the open pupils watch the prop instead of the star eyes.
q --shot "$OUT/eat_drop.png"      --frames 6  --emotion excited --play eat    # ~230 ms: mouth closed, eyes up
q --shot "$OUT/eat_arrive.png"    --frames 12 --emotion excited --play eat    # ~430 ms: mouth opens
q --shot "$OUT/eat_chomp.png"     --frames 17 --emotion excited --play eat    # ~590 ms: a bite closes it
q --shot "$OUT/snack_arrive.png"  --frames 12 --emotion excited --play snack  # the treat (never the meal)
q --shot "$OUT/drink_full.png"    --frames 12 --emotion excited --play drink  # the glass at the mouth, full
q --shot "$OUT/drink_gulp.png"    --frames 25 --emotion excited --play drink  # two gulps down
q --shot "$OUT/kick_roll.png"     --frames 10 --emotion excited --play kick   # ball rolling in, eyes on it
q --shot "$OUT/kick_windup.png"   --frames 31 --emotion excited --play kick   # ~1056 ms: kick1 body
q --shot "$OUT/kick_extend.png"   --frames 36 --emotion excited --play kick   # ~1221 ms: kick2 body
q --shot "$OUT/kick_flight.png"   --frames 55 --emotion excited --play kick   # ball up-right, eyes follow
q --shot "$OUT/daydream.png"      --frames 30 --play dream                    # glance up-right at the bubble (the first daydream)
q --shot "$OUT/daydream_2.png"    --frames 30 --play dream --dream 1          # the next one (cycles; none if the animal has no daydreams)
# Wishes (books-tricks-wishes 4.4): the same thought bubble with the wish picture, centred, never
# clipped; food is the animal's own (the same item FEED drops), the rest are the 40 px wish icons.
for w in food drink play clean meds plug; do q --shot "$OUT/wish_$w.png" --frames 30 --wish "$w"; done   # plug: the battery's thought (battery-awareness D3)
q --shot "$OUT/idle_glance.png"   --frames 30 --idle happy2
q --shot "$OUT/idle_grin.png"     --frames 30 --idle happy3
q --shot "$OUT/idle_hop.png"      --frames 30 --idle ears_up
q --shot "$OUT/idle_tail.png"     --frames 30 --idle tail_left
q --shot "$OUT/idle_unknown.png"  --frames 30 --idle no_such_pose             # ignored: the rest look
# Tricks (books-tricks-wishes 2.3): the held poses at their key times (ms after the start; the
# rest look is rest.png). Look for: the wink shuts ONE eye, bow shuts both, peekaboo pops up with
# star eyes + the O mouth, the wiggle shows the tongue, the jump's leap stays clear of the top bar.
tk() { q --shot "$OUT/trick_$1_$2.png" --trick "$1" --trick-t "$2"; }
tk wink 100;     tk wink 450;     tk wink 900
tk bow 500;      tk bow 1100
tk peekaboo 450; tk peekaboo 900; tk peekaboo 1100
tk wiggle 100;   tk wiggle 250
tk jump 100;     tk jump 400;     tk jump 700
q --shot "$OUT/trick_bow_excited.png" --emotion excited --trick bow --trick-t 500    # drawn-in eyes shut too
# The Grove's star bar (grove-steady-care D6): six plain stars in the bar strip, gold from the left,
# cream with a grey rim after, the flower mark on the sixth. 8 stars keep it full (all six gold).
for n in 0 4 8; do q --shot "$OUT/grove_stars_$n.png" --frames 40 --room 2 --stars "$n"; done
# The day's visitor and the pet's moment together (visitors-stay-and-play D3, D4, D6): the pet's grove visit and the
# visitor's meet on the front twin, shot --meet-t ms after the tap (the visit's play window is 750..2250 ms). 1500 is the
# middle: the butterfly has flown its arc to the far ear, the ladybug is climbing the body's near side, the bird is at the
# top of a hop, the hedgehog has just popped out, the frog is on the far side (meet_frog_leap: 1100, over the head, under
# the meters' strip). 2200 is the end of the visitor's part, held until the back hops: the ladybug on the body's near side
# (on a big head, its near cheek), the butterfly on the far ear (beside a small head's top corner). Look for: the visitor
# in front of the pet (never hidden behind a part), on or against the pet once off the grass and never over its face, the
# ground critters on the grass by the pet's feet, the pet's eyes on it, and nothing under the meters' strip, the arrow
# tabs or the action bar (y >= 196).
for k in butterfly ladybug snail bird hedgehog frog; do q --shot "$OUT/meet_$k.png" --meet "$k" --meet-t 1500; done
q --shot "$OUT/meet_ladybug_arrive.png"    --meet ladybug   --meet-t 750    # at its spot on the grass, the pet has just arrived
q --shot "$OUT/meet_ladybug_perch.png"     --meet ladybug   --meet-t 2200
q --shot "$OUT/meet_butterfly_perch.png"   --meet butterfly --meet-t 2200
q --shot "$OUT/meet_frog_leap.png"         --meet frog      --meet-t 1100
q --shot "$OUT/meet_ladybug_rejoin.png"    --meet ladybug   --meet-t 2500   # the pet hops home, the visitor still on the twin on its way back
if [ "$SP" = "panda" ]; then
  # The anchors on the narrowest pet (a baby flamingo at the lightest weight: a 24 px head, a 57 px box) and the widest (a
  # grown panda at the heaviest: a 187 px box, the tiara on), the ladybug and the butterfly at 1500 and at their perch.
  for k in ladybug butterfly; do for t in 1500 2200; do
    "$S" --species flamingo --stage 1 --width 0.85 --meet "$k" --meet-t "$t" --shot "$OUT/meet_${k}_narrow_$t.png" > /dev/null
    "$S" --species panda    --stage 4 --width 1.25 --meet "$k" --meet-t "$t" --shot "$OUT/meet_${k}_wide_$t.png" > /dev/null
  done; done
fi
echo "wrote $(ls "$OUT"/*.png | wc -l | tr -d ' ') $SP shots to ${OUT#$ROOT/}/"
