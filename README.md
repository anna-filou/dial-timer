# Dial Timer

[![Get it on the Pebble App Store](https://img.shields.io/badge/Get_it_on-Pebble_App_Store-FF5555)](https://apps.repebble.com/dial-timer_fabf7a02a422415e9841977d)

See how much time is left at a glance. A Pebble Time 2 timer that shows the
time left as a coloured wedge on a dial. The wedge shrinks as the time runs
out.

![Three screens: a red 20-minute timer, a green one with 14 minutes left and the numbers inside the dial, and a blue one on the two-hour dial](design/banner-720x320.png)

## How it works

- Plus and minus set the time in 5-minute steps, from 5 minutes to 2 hours.
  Hold a button to go faster.
- Play starts the timer. While it runs, the buttons are restart, pause and
  stop.
- Under the dial are the time of day, the time left and when the timer ends.
- When the time is up, the watch vibrates three times, even if you have left
  the app.
- Timers longer than an hour use a two-hour dial.

## Settings

In the Pebble phone app you can put the dial numbers inside or outside the
dial, and choose the colour of the wedge.

## Battery

The app does not count in the background. It stores the moment the timer ends
and asks the watch to open the app at that moment. While the app is open, the
screen is redrawn once a minute.

## Design

Built to look and feel like a stock Pebble app: system fonts, the standard
action bar, and a settings page made with
[Clay](https://github.com/pebble-dev/clay).

## Building

You need the [Pebble SDK](https://developer.repebble.com).

```sh
pebble package install @rebble/clay   # once, to fetch the settings library
pebble build
pebble install --emulator emery       # run in the emulator
pebble install --cloudpebble          # or send to your own watch
```

The app is built for Pebble Time 2 (`emery`) only.

## Project layout

```
src/c/visual-timer.c     the watch app
src/pkjs/index.js        phone side: starts the settings page
src/pkjs/config.js       the settings page
src/pkjs/page-style.js   settings page: button colours, full-width items
resources/images/        launcher icon and action bar icons
design/                  store icon, banner and the first sketch
screenshots/             store screenshots
notes/                   preferences
```

## Credits

- Inspired by the Time Timer. Dial Timer is not affiliated with Time Timer
  LLC.
- The play and pause icons follow Pebble's own system icons. The others are
  drawn to match them.

## Licence

MIT. See [LICENSE](LICENSE).
