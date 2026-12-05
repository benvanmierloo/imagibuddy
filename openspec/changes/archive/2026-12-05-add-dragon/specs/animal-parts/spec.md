## MODIFIED Requirements

### Requirement: Every animal is drawn from parts
Every shipped animal SHALL have a part set and SHALL be drawn and animated by the parts rig. These are the giraffe, groundhog, flamingo, cheetah, duck, panda and dragon. No animal SHALL depend on whole-pose pictures.

#### Scenario: Cycle through all animals
- **WHEN** the user selects each of the seven animals in the picker in turn
- **THEN** each one breathes, blinks, and turns its head toward a held finger, showing it is drawn from parts

#### Scenario: The dragon spreads his fins
- **WHEN** the content dragon plays its ear tic
- **THEN** its side fins lift and settle back, and its head and wings stay in place
