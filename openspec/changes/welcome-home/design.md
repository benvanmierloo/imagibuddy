# Design

## Context

- `applyStatus()` (`src/main.cpp`) picks `TextId::MsgGrandma` while `pet.presence()` is `Grandma`. The status pill (`ui::setStatus`) is Fredoka 14, at most 300 px wide with 14 px padding each side.
- `BTN_HOME` calls `Pet::callHome()`. The debug key `H` repeats the same steps. Both already read the presence first, to tell school from grandma's.
- `Pet::callHome()` from grandma's clears `away_` only. In school hours `presence()` is then `School`, so the pet is still hidden.
- `fx::banner(text, fx::Burst::Hearts)` queues up to 3 banners. Parties wait for `!fx::bannerBusy()`.

## Goals / Non-Goals

**Goals:** a kinder story around the same rule, with no new state.

**Non-Goals:** no new pose or art (no suitcase), no postcard from grandma, no leaving message, and no change for school.

## Decisions

**D1: Keep the "Tap HOME" hint.** The text becomes "On holiday at grandma's! Tap HOME" / "Op vakantie bij oma! Tik op THUIS". Measured in the site's Fredoka at 14 px it is about 254 px (EN) and 232 px (NL), so with padding it stays on one line. *Alternative:* the holiday sentence alone. Rejected: a child who comes back to an empty Grove needs to know what to do.

**D2: One text for both ways in.** `CareState` keeps only `away`, not why. Telling them apart would need a new saved field, and the kind story should be the same in both cases anyway.

**D3: The welcome fires at the call, not at the presence edge.** A small helper in `main.cpp` does what `BTN_HOME` and `H` do today, and adds: when the pet was at grandma's and `presence()` is `Home` after `callHome()`, queue `fx::banner(tr(TextId::HomeFromGrandma), fx::Burst::Hearts)`. *Alternative:* the `home != s_wasHome` edge in the loop. Rejected: that edge also fires after school and does not say where the pet came from.

**D4: Presence is read again after the call.** This leaves out the school-hours case, where the pet goes straight on to school and "See you after school!" is the right message.

**D5: No name in the banner.** "It was fun at grandma's!" is the pet speaking. It needs no `%s`, so a long name cannot push it past the banner's 48 bytes.

## Risks / Trade-offs

- [The font on the board is a converted bitmap, so its widths can differ slightly from the measurement] → about 18 px is spare in English; the pill wraps to a second line rather than cutting off. Checked by eye in task 2.3.
- [Growing-up or milestone party due at the same moment] → it already waits until no banner is showing, so it plays at a later touch.
