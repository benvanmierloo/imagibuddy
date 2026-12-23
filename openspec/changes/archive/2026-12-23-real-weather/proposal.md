# Proposal

## Why

The grove already shows rain, wind and snow, but picks them at random. With the nightly internet moment the device has since 1.1.1, the grove can show the weather outside the child's own window, which makes the pet feel like it lives in the same place.

## What Changes

- Setup gets an optional home town in step two (`two-step-setup`), where the phone has internet: a country, any in the world, and a town name or postcode. The page searches while the parent types and shows the matches to pick from, with today's sun times. Left empty, everything stays as it is today.
- Sunrise and sunset follow the home town instead of the timezone's capital.
- Every night, in the same 03:00 Wi-Fi moment as the time and version checks, the device reads an hourly forecast and keeps it.
- With a forecast, the grove follows it hour by hour: sun, clouds, a grey sky, rain, snow and wind. When the sun comes out after rain, there is a rainbow.
- Weather becomes a layer of its own: with a forecast every day has a visitor, so a frog can sit in the rain.
- The pet thinks of its sun hat on a hot day, of its beanie on a cold day, and in the evening of the snow that comes tomorrow.
- The moon has its real shape and a fixed place at the top right, where neither the pet nor the treehouse hides it. This needs no internet and no town.
- In winter, snowflakes drift as decoration only without a forecast. With one, they fall only when it really snows.
- A failed night keeps yesterday's forecast, which reaches into the next day. After that, the random weather of today comes back.
- The privacy text changes: a device with a home town sends its rough location to the weather service. The setup page, README and site say so and credit the source.

Out of scope: automatic school holidays (the next change, which builds on the town), choosing a town without internet, live weather during the day, a forecast at power-on, thunder and lightning, weather that changes needs or mood, and messages from outside.

## Capabilities

### New Capabilities
- `real-weather`: how the device gets and keeps a forecast for the home town, what the Grove shows from it, the rainbow, the pet's weather thoughts, and the fallback

### Modified Capabilities
- `device-setup`: the home town field and its search, sun times that follow it, and what may leave the device
- `power-saving`: the nightly check also reads the forecast, within one time limit
- `daily-surprises`: with a forecast, the day's scene is always a visitor and the random weather rests
- `visual-feedback`: seasonal snowflakes rest while there is a forecast
- `scene-rendering`: the moon's shape and place, and a grey sky over any animal's palette that hides the sun, moon and stars
- `world-rooms`: the indoor windows show the grey sky too

## Impact

- **Code:** new hardware-free rules in `src/core/` (forecast, moon, the place's checks), a shared HTTPS request in `src/io/` taken out of `update_check`, a forecast store, `syncTime()` and the weather, bubble and sky code in `src/main.cpp`, `src/ui.cpp`, `src/ui/interiors.cpp`, and `src/setup/`.
- **Outside services:** Open-Meteo's free forecast and place search. No key, non-commercial use only, no uptime promise, data under CC BY 4.0 with a visible credit.
- **Resources:** one more HTTPS request a night, one after another, so the peak heap stays that of one request. A small saved record for the place and one for the forecast.
- **Order:** after `two-step-setup`, which gives the phone internet on the setup page.
- **Mockup:** approved on 2026-12-23. It ran the real grove code in the simulator. The setup page is in the setup flow mockup.
