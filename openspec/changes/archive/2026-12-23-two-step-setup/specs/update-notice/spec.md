# Spec Delta

## MODIFIED Requirements

### Requirement: The settings page names the new version
While a newer version is known, the setup page in settings mode SHALL show the new version number and the address of the update page, in the page's language. The address SHALL be readable as text and SHALL come from the firmware, never from the server's answer. On the home network it SHALL also be a link; on the device's own network it SHALL NOT, because the phone has no internet there.

#### Scenario: Newer version known
- **WHEN** a grown-up opens settings while version 1.2.0 is known
- **THEN** the page says that version 1.2.0 is available and shows where to read how to update

#### Scenario: First-time setup
- **WHEN** the setup page is opened in first-time setup
- **THEN** no update line is shown

#### Scenario: Phone on the home network
- **WHEN** the settings page is open on the home network while version 1.2.0 is known
- **THEN** a tap on the address opens the update page
