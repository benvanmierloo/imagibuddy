# Spec Delta

## MODIFIED Requirements

### Requirement: Picker round-trip
Opening and closing the species picker SHALL leave the active parts-drawn pet looking and behaving exactly as before the picker opened.

#### Scenario: Back out of the picker
- **WHEN** the user opens the picker with the animals button and then taps back
- **THEN** the panda reappears intact (no garbled or missing parts) and keeps breathing, blinking and following touches
