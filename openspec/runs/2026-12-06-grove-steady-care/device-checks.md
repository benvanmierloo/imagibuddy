# grove-steady-care: device checks

## 0.1 Why three stars on the morning of 2026-12-06

This is a boot capture at 2026-12-06 18:50 CET (`bun run serial:capture -- --seconds 30 --reset`). NTP synced (`[daynight] time = 2026-12-06 18:50:28 local`), and the schedule had wake at 07:00 (`night 1200-420`).

```
[grove] record v1: powered-on 1273 min, clock anchor day 20793 (+696 min at 1273), last day 20793
[grove] panda day=20793 stars=0x7 good=1 lvl=1 reveal=0 (starsDay 20793, credited 20792) (boot)
```

I computed the calendar grove days from the date, with the day starting at wake time 07:00:
- 2026-12-05 is day 20792;
- 2026-12-06 is day 20793.

The anchor is 696 min after 07:00, which is 18:36, consistent with the clock.

**Finding.** The day number is correct and not pinned ahead: `day`, `starsDay` and `last day` all equal today's calendar day. Yesterday (20792) was credited as the panda's first good-care day. The three stars `0x7` (tummy, fun, clean) all belong to today, so they were all earned after 07:00. The soap star is a bath completed today, not yesterday's bath carried over.

This means the "care before the wake time" theory is ruled out for this case. The cause is the one-tap star rule itself, which `grove-steady-care` replaces. The 03:00 day change stays in the change as a separate fix for the general hole, but it was not the cause here.

Side note: the panda's Hygiene was 100 with no poop at boot. Under the new rule, a bath on a green Hygiene meter earns no star.
