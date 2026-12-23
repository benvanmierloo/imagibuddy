# Proposal

## Why

A pet at grandma's is only announced with "At grandma's! Tap HOME", and it comes back without a word. A child who was away for a while should get a happy reunion, not a reminder that the pet was left alone. Holiday mode already sends every pet to grandma's before a trip, so "on holiday at grandma's" is a story the device can tell in both cases.

## What Changes

- While the pet is at grandma's, the message on screen says it is on holiday there: "On holiday at grandma's! Tap HOME" / "Op vakantie bij oma! Tik op THUIS".
- When the child calls it home from grandma's, a banner with hearts welcomes it: "It was fun at grandma's!" / "Het was leuk bij oma!".
- A pet that goes straight on to school (called home during school hours) gets no welcome: it is not on screen.
- Coming home from school stays as it is.
- No rule changes: when a pet goes to grandma's, the paused clock, the needs it comes home with and "nothing is lost" all stay the same.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `care-rules`: adds how a stay at grandma's is told to the child (the holiday message) and the welcome when the pet is called home. The existing requirements about going there and coming home are unchanged.

## Impact

- `src/core/text.{h,cpp}`: one changed text, one new text.
- `src/main.cpp`: the call-home action, and its debug-key twin (`H`).
- `test/test_text`: the two texts.
- `docs/game-logic.md`: the "Sick and grandma's" table.
- No change to saves, the setup page, timing or art. It reaches devices with a later release.
