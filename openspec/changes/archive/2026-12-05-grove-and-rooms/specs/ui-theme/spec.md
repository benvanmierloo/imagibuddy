# Spec Delta

## MODIFIED Requirements

### Requirement: List-driven action bar
The bottom row SHALL be built from ordered lists of actions, one list per page, each action with a picture icon and a candy background colour. Only one page SHALL be shown at a time. A page's buttons SHALL be spread evenly across the width in list order. A page of more than six actions SHALL log an error and show only the first six. An action's icon SHALL be changeable while running. Adding an action SHALL need only a new list entry.

#### Scenario: Buttons follow the list
- **WHEN** a page is built from a list of three actions
- **THEN** three round buttons appear, evenly spaced across the bottom, in list order

#### Scenario: Six actions fit
- **WHEN** a page's list has six actions
- **THEN** six buttons appear, evenly spaced, with no overlap and every button fully on-screen

#### Scenario: Too many actions
- **WHEN** a page's list has seven actions
- **THEN** an error is logged and only the first six buttons are shown

#### Scenario: Icon changes with state
- **WHEN** a feature changes one action's icon while the bar is shown
- **THEN** that button shows the new picture on the next frame, and its position and touch area stay the same

#### Scenario: One page at a time
- **WHEN** the Kitchen page is shown and then the Bathroom page
- **THEN** only the Bathroom page's buttons are visible and pressable

## ADDED Requirements

### Requirement: A page can hold a widget
A page SHALL be able to reserve part of the row for a custom widget, such as the grove's stars. Its buttons SHALL then be spread evenly across the rest of the row.

#### Scenario: Grove page
- **WHEN** the Grove page is shown with the pet home
- **THEN** the four stars fill the left part of the row and the animals button sits evenly in the rest, with no overlap
