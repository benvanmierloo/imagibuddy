#!/bin/sh
# The README's screenshots (docs/screens/, committed): bun run sim:readme
# Every shot uses the firmware's real scene (--scene: the biome, the rooms, the grove's unlocks) at 2x
# (640x480). Dutch unless a shot says otherwise; the panda is "Oreo". Re-run after a UI change and
# look at every PNG before committing.
set -e
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
S="$ROOT/tools/sim/build/pet_sim"
OUT="$ROOT/docs/screens"
mkdir -p "$OUT"
sh "$ROOT/tools/sim/run.sh" --list-species > /dev/null   # builds once
rm -f "$OUT"/*.png
q() { name="$1"; shift; "$S" --scale 2 --frames 40 --name Oreo --needs 90,75,60,80 --shot "$OUT/$name.png" "$@" > /dev/null; }

# Home: the Grove after eight good-care days (flowers, pond, swing, treehouse, the ball), six stars today.
q home            --room 2 --grove-days 8 --ball --stars 6
q picker          --picker-badges

# The five rooms (the Grove is home above).
q room_bedroom    --room 0 --not-now 5
q room_bathroom   --room 1 --not-now 4
q room_kitchen    --room 3 --needs 40,30,60,80
q wish            --room 2 --grove-days 3 --wish drink --needs 90,25,60,80
q room_games      --room 4

# The grove grows: a new grove, then three good-care days (flowers and a pond), and the night.
q grove_day0      --room 2 --stars 1
q grove_day3      --room 2 --grove-days 3 --ball --stars 2 --banner "Je tuin groeit! Een vijver!"
q grove_night     --room 2 --grove-days 8 --ball --stars 6 --night --emotion sleepy

# Growing up and care.
q egg             --egg 70
q namepad         --namepad Oreo
q gift            --room 2 --grove-days 5 --ball --stage 4 --gift 4 --burst star
q style           --room 2 --grove-days 5 --ball --stage 4 --gift 32 --banner "Oreo houdt van snoepjes!"
q bath            --room 1 --emotion dirty --bath 60,170,120 --needs 90,75,60,20
q bedtime         --room 0 --night --bedtime lay
q sick            --room 1 --emotion sick --needs 20,40,30,10
q plug            --room 2 --grove-days 3 --ball --stars 3 --wish plug

# Games.
q catch           --catch --frames 90
q memory          --memory 3 --memory-flip 0
q trick           --room 2 --grove-days 5 --ball --trick flip --trick-t 400

# Something new every day: a visitor, the weather and what the pet thinks of it, today's idea, the morning dream, a milestone party, the wardrobe.
q visitor         --room 2 --grove-days 5 --ball --stars 3 --visitor hedgehog --frames 80
q rain            --room 2 --grove-days 5 --ball --stars 2 --cover overcast --weather rain --frames 120
q rainbow         --room 2 --grove-days 8 --ball --stars 3 --rainbow --puddle puddle --at 15:00,2026-05-20 --frames 60
q snow            --room 2 --grove-days 5 --ball --stars 2 --cover overcast --weather snow --at 11:00,2026-01-12 --frames 120
q beanie          --room 2 --grove-days 5 --stars 2 --cover overcast --at 10:00,2026-01-12 --thought beanie
q idea            --room 2 --grove-days 5 --ball --stars 4 --wish idea:swing
q dream           --room 2 --grove-days 5 --ball --stars 1 --dream visitor:hedgehog
q milestone       --room 2 --grove-days 8 --ball --stage 4 --piece goldcrown --burst star --banner "Oreo is 100 dagen!"
q wardrobe        --room 0 --wardrobe --milestones 2 --ideas 9 --piece partyhat

# Special days: the child's birthday (in English).
q birthday        --room 2 --grove-days 2 --lang en --date 6-12 --birthday 6-12 --child Lotte --banner "Happy birthday, Lotte!"

# Every animal in its own grove.
for pair in panda:Oreo giraffe:George groundhog:Hank flamingo:Frances cheetah:Spot duck:Waddles dragon:Draco; do
  sp="${pair%%:*}"
  "$S" --scale 2 --frames 40 --species "$sp" --name "${pair#*:}" --needs 90,75,60,80 --room 2 --grove-days 5 --ball --stars 2 \
    --shot "$OUT/sp_$sp.png" > /dev/null
done
echo "wrote $(ls "$OUT"/*.png | wc -l | tr -d ' ') shots to ${OUT#$ROOT/}/"
