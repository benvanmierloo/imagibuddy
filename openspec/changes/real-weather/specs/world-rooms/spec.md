# Spec Delta

## MODIFIED Requirements

### Requirement: Indoor room look
Each indoor room SHALL show:
- a wall and a floor in the candy palette;
- a window showing the current sky colour, and the sun or moon by phase, or only the grey sky when it is overcast;
- a few furniture shapes that fit the room.

Furniture SHALL stay clear of the pet's area and the arrow tabs, except low pieces drawn behind the pet. Indoor rooms SHALL use no picture files.

#### Scenario: Night in the kitchen
- **WHEN** it is night, not overcast, and the Kitchen is shown
- **THEN** the window shows the night sky colour with the moon, and the room uses the theme's night chrome

#### Scenario: Grey day in the kitchen
- **WHEN** it is an overcast day and the Kitchen is shown
- **THEN** the window shows the grey sky without the sun, and no rain or snow is drawn
