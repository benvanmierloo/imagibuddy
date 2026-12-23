# Spec Delta

## MODIFIED Requirements

### Requirement: Nightly time check
When network time was set at boot, the device SHALL check the time once a night while the pet sleeps, by restarting with the screen dark. It SHALL join the stored network, sync the time, make the weather request when a home town is known (`real-weather`), the holiday request when a school region is known (`school-holidays`) and the version request (`update-notice`), one after another, turn Wi-Fi off and go back to sleep. A failed request SHALL NOT stop the next one while time is left. Wi-Fi SHALL be off within 60 s of the restart, whatever the servers do. The backlight SHALL stay off from the restart until the device sleeps again, not even a brief flash. The restart SHALL NOT count as a new bedtime, show "I napped" or change any need. If the check fails, the device SHALL keep its current clock.

#### Scenario: Clock corrected overnight
- **WHEN** the device has slept through two days and its clock has drifted by a minute
- **THEN** after the next night's check the clock is correct again, and the screen stayed dark throughout

#### Scenario: Router off at night
- **WHEN** the home network is off during the nightly check
- **THEN** the device keeps its clock, stays dark, and school and night keep working the next day

#### Scenario: Version request fails
- **WHEN** the time is synced at night but the version request fails
- **THEN** the corrected clock, the new forecast and the new holidays are kept, the screen stays dark and the device goes back to sleep

#### Scenario: Weather request fails
- **WHEN** the time is synced at night but the weather service does not answer
- **THEN** the holiday and version requests are still made, and the corrected clock and the kept forecast stay

#### Scenario: Everything hangs
- **WHEN** all three services accept the connection but never answer
- **THEN** Wi-Fi is off within 60 s, everything known before is kept, and the device goes back to sleep
