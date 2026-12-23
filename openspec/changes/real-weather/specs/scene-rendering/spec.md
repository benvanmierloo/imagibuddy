# Spec Delta

## ADDED Requirements

### Requirement: The moon's shape and place
With a known date, the moon SHALL have the shape it really has that night, as seen from the northern hemisphere: lit on the right while it grows and on the left while it shrinks. The unlit part SHALL be faintly visible. In the Grove the moon SHALL stand at one fixed place at the top right all night, clear of every animal, the unlocks and the arrow tabs. The moon in the indoor windows SHALL have the same shape. The sun SHALL keep moving along its path. This SHALL need no network and no home town.

#### Scenario: Full moon
- **WHEN** it is the evening of 22 January 2027
- **THEN** the moon is a full disc

#### Scenario: Growing half moon
- **WHEN** it is the evening of 15 January 2027
- **THEN** the right half of the moon is lit

#### Scenario: Not hidden
- **WHEN** it is 19:00 in winter and the treehouse is unlocked
- **THEN** the whole moon is visible beside any of the animals

#### Scenario: Behind a thought
- **WHEN** the pet has a thought bubble at night
- **THEN** the bubble may cover the moon, and the moon is back when the bubble leaves

### Requirement: A grey sky over any world
An overcast sky SHALL be made from the active animal's own sky and ground colours for the current day/night phase, turned greyer, so every animal's world keeps its character. Dawn, dusk and night SHALL stay recognisable under it. A change of cloud cover SHALL update the whole scene without disturbing the pet or the controls. Within the frame budget, an overcast sky, rain and the rainbow SHALL keep motion as smooth as the random weather does.

#### Scenario: Overcast on two worlds
- **WHEN** the sky is overcast and the child swaps from the panda to the giraffe
- **THEN** both groves are grey, and the savanna still looks different from the bamboo grove

#### Scenario: Overcast night
- **WHEN** it is night and overcast
- **THEN** the sky is dark, with clouds and without stars or moon

## MODIFIED Requirements

### Requirement: Day/night appearance
The sky and ground colors SHALL follow the active animal's biome palette for the current day/night phase, turned greyer when the sky is overcast. Stars and the sun or moon SHALL appear according to that phase, except under an overcast sky, which hides them. A phase change SHALL update the whole scene without disturbing the pet or the controls.

#### Scenario: Dusk to night
- **WHEN** the day/night phase changes from dusk to night and the sky is not overcast
- **THEN** the sky and ground switch to the biome's night colors, stars appear and the moon replaces the sun, all without flicker

#### Scenario: Dusk to night under clouds
- **WHEN** the phase changes from dusk to night while the sky is overcast
- **THEN** the sky and ground switch to the greyer night colors, with no stars and no moon
