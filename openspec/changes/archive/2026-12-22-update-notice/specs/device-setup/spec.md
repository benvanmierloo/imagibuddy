# Spec Delta

## MODIFIED Requirements

### Requirement: One-shot Wi-Fi from stored settings
Outside setup mode, the device SHALL use Wi-Fi only once at each boot: it joins the stored network, syncs the time with the stored timezone, then turns Wi-Fi off. The nightly time-check restart is such a boot (it also makes the version request, see `update-notice`, before Wi-Fi goes off), and so is the clock retry: when a boot could not get the time, has no kept clock and a network is stored, a quiet restart tries again after 1 h, 2 h, 4 h and then every 8 h. Wi-Fi SHALL be used only at a power-up, the nightly time check and these retries. A failed sync after a restart SHALL keep the clock the device already had (see "Pet works when Wi-Fi fails later"). The setup access point, web server and DNS server SHALL never run outside setup mode.

#### Scenario: Normal boot
- **WHEN** the device boots with completed settings
- **THEN** it joins the stored network, sets local time with the stored timezone, and Wi-Fi is off before the pet appears

#### Scenario: Nightly time check
- **WHEN** the device restarts for its nightly time check
- **THEN** it joins the stored network, syncs the time, makes the version request and turns Wi-Fi off, with the screen dark throughout

#### Scenario: Nightly check without network
- **WHEN** the nightly time check cannot join the network
- **THEN** the device keeps its current clock and does not fall back to the clock-unknown rules

#### Scenario: No portal while playing
- **WHEN** the pet is running
- **THEN** no setup network is visible to nearby phones

### Requirement: Settings stay on the device
The child's name, birthdate and the Wi-Fi password SHALL be stored only on the device. They SHALL NOT be sent to any outside service. The only outside traffic SHALL be the time request at boot and the nightly version request (`update-notice`), which carry none of them.

#### Scenario: Normal day
- **WHEN** the device boots, syncs the time and runs
- **THEN** no request other than the time sync and the nightly version request leaves the device, and neither contains a name, birthdate or password
