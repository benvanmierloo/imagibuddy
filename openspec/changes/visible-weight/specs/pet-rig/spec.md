# Spec Delta

## MODIFIED Requirements

### Requirement: Adjustable proportions
The pet SHALL be drawable at different head, body and eye proportions, from grown-up to a baby about 55% as tall with a bigger head and eyes, and at a body width from 0.85 to 1.25 times as cut. Its feet SHALL stay planted. A change of proportions or body width SHALL animate smoothly over about 0.6 s. Only the body, its dirt overlay and the held book SHALL stretch sideways; parts riding on the side of the body (tail) SHALL stay attached to its edge. All of this SHALL use the same parts, with no extra art.

#### Scenario: Developer toggles baby proportions
- **WHEN** the developer triggers the baby-proportions toggle (debug build) and then triggers it again
- **THEN** the panda smoothly shrinks to the baby shape with its feet in place, then smoothly grows back to grown-up size

#### Scenario: A wide body keeps its tail
- **WHEN** the dragon is drawn at body width 1.25
- **THEN** its body is wider, its head is unchanged and its tail still joins the body with no gap

#### Scenario: Width and stage combine
- **WHEN** a kid with body width 1.2 grows into a teen
- **THEN** it grows to teen size and stays 1.2 times as wide as a teen as cut

#### Scenario: Nothing pokes out
- **WHEN** any cut animal is drawn at body width 1.25
- **THEN** no part of the body that is normally hidden behind the head shows beside it

### Requirement: Rig frame time
Redrawing the parts-drawn pet SHALL take at most 20 ms on average at grown-up proportions with the body as cut, and at most 33 ms on average at baby proportions or with a widened or narrowed body. Both are measured on the device while a finger steers the eyes continuously.

#### Scenario: Measure on the board
- **WHEN** a debug build runs and the user drags a finger around for 10 s at grown-up proportions, then again at baby proportions
- **THEN** the serial frame-time lines report averages within those limits

#### Scenario: Measure a round grown-up
- **WHEN** a debug build runs a grown-up at body width 1.25 and the user drags a finger around for 10 s
- **THEN** the serial frame-time lines report an average of at most 33 ms
