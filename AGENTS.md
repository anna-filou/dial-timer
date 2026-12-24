## Project Overview

Dial Timer is a Pebble Time 2 watchapp: a countdown timer that shows the time
left as a coloured wedge on a dial, shrinking as time runs out. The watch side
is written in C. The phone side (PebbleKit JS) only shows the settings page,
built with Clay. Its working name was "Visual Timer"; the folder on disk and the file names
still use that name.

The source is public on GitHub: `anna-filou/dial-timer` (MIT licence).

## Read first

- `notes/preferences.md` - how the owner wants Pebble apps to look, how the
  code should be written, and how to work with them. Follow it.

## Supported Platforms

This app targets **emery** (Pebble Time 2, 200x228) only. See `targetPlatforms`
in package.json.

The other platform names, for reference: aplite (Pebble classic), basalt
(Pebble Time), chalk (Pebble Time Round), diorite (Pebble 2), flint (Pebble 2
Duo), gabbro (Pebble Round 2).

Alloy (embedded JavaScript) projects run on emery and gabbro only.

## Commands

```bash
# Build the app for all platforms
pebble build

# Clean build artifacts
pebble clean

# Install the app on specific emulator
pebble install --emulator basalt

# Screenshot the running emulator
pebble screenshot --scale 6 --no-open screenshot.png
```

If you need more information on the `pebble` command or a sub-command, append `--help`.

## Verify your work

After every change, build, install, look at the result and read the logs. Do not stop at a successful build.

```bash
pebble build
pebble install --emulator emery --logs   # streams APP_LOG output; Ctrl-C once the app is up
pebble screenshot --scale 6 --no-open screenshot.png   # then view screenshot.png
pebble emu-button click select                          # drive the app
pebble screenshot --scale 6 --no-open screenshot.png   # check the new state
```

`pebble logs --emulator emery` streams until Ctrl-C, so run it in a second terminal or in the background while you interact with the app, and stop it before moving on.

Only keep a connection open (`pebble logs`, `--logs`) while you actually need its output. On a physical watch (`--phone` / `--cloudpebble`), an open log stream keeps Bluetooth active and drains the battery of the watch and phone. Leave out `--logs` when you only need to install, and stop any log stream as soon as you have what you need.

Repeat with `--emulator <platform>` for each platform in `targetPlatforms` in package.json. Round displays (chalk, gabbro) and the smaller aplite/diorite screens need their own check.

### Headless Environments

If you're running in an environment without a window server (e.g., headless Linux, Docker, CI), you must add `--vnc` to **all commands that interact with the emulator**. This includes app installs, screenshots, button presses, and any `emu-*` commands:

```bash
pebble install --emulator basalt --vnc
pebble screenshot --vnc --scale 6 --no-open screenshot.png
pebble emu-button --emulator basalt --vnc click select
```

The `--vnc` flag enables a VNC-based display backend that doesn't require X11.

## Project Structure

```
src/c/visual-timer.c   - The watch app
src/pkjs/index.js      - Phone side: starts Clay, which shows the settings page and sends the choices
src/pkjs/config.js     - The settings page, described for Clay
src/pkjs/page-style.js - Settings page fixes over stock Clay: button colours, full-width items (same as in 3 Tasks; see "Settings page (Clay)")
resources/images/      - Launcher icon (menu_icon.png) and action bar icons (plus, minus, play, pause, stop, restart), all on a 14x16 canvas (rules in notes/preferences.md)
design/mockup.webp     - The owner's sketch of the three screens (a sketch, not to be followed exactly)
design/icons/          - Store icons, 80x80 and 144x144: the launcher icon enlarged (2x and 4x), red wedge (#FF0000) on light red (#FF5555)
design/banner-720x320.png - Store banner, also shown at the top of the README (recipe in notes/preferences.md): three screenshots at full size with rounded corners (radius 14) in dark red borders (#AA0000, 8 wide, outer radius 14 + 8 = 22), no drawn watch: red and blue with the numbers outside, green in the middle with the numbers inside
screenshots/           - Store screenshots (emery_*.png, 200x228), taken with the emulator clock set to 10:30 (`pebble emu-set-time`). Reinstall the app after every backward clock change, or the action bar icons freeze 5 px to the side; see notes/preferences.md
notes/                 - The owner's preferences
```

## Configuration

This is a watchapp (`"watchface": false` in package.json). The name on the
watch is `displayName` when the app is sideloaded; installed from the store,
it is the store listing's App name (see "App names" below). The author is
`author`. The store listing's images are set on the Developer Dashboard.

## Architecture

1. **One window**: a stock `ActionBarLayer` beside the buttons, a custom layer
   that draws the dial (wedge, tick marks, four numbers), and two text layers:
   the time of day, and a line such as "20 min left | Ends 10:50".
2. **Four screens**: setting (plus / play / minus), running (restart / pause /
   stop), paused (restart / play / stop) and time's up (restart / stop).
   Plus and minus move 5 minutes and repeat while held. Range: 5 to 120
   minutes. Stop returns to the duration that was chosen.
3. **Dial scale**: one hour for timers up to 60 minutes, two hours above. It is
   fixed by the chosen duration, so it never changes while a timer runs.
4. **Battery**: the app never counts. It stores the end time and schedules one
   `Wakeup` for it, so the timer ends after the app is closed. While open, it
   redraws once a minute (`MINUTE_UNIT`), and an `AppTimer` ends the timer to
   the second. Do not add per-second updates or a background worker.
5. **Storage**: duration, state, end time, seconds left (paused) and the wakeup
   ID are kept with `persist_*`.
6. **Settings** (phone, Clay): dial numbers outside or inside the dial, and
   the wedge colour (red by default). Clay sends them as `NUMBERS_INSIDE` and
   `WEDGE_COLOR`; the watch keeps them with `persist_*`. Numbers outside sit
   on white and the dial is smaller; numbers inside give a larger dial, and
   the owner accepts lower contrast where the wedge passes under them.
7. **Colour choices**: the picker offers 21 of the 64 Pebble colours, those
   with at least 3:1 contrast against both the white dial and the black tick
   marks, measured on the colours as the watch displays them. Check any new
   colour the same way before adding it to the layout in `config.js`.

## Lessons from all PET Projects apps

This section is the same in every PET Projects Pebble repo (3 Tasks, Dial
Timer, Notes++, 7 Min Workout and Work It, Carbon Weather). When you learn
something that applies to every app, add it here and copy the section to the
other repos.

### Releasing

- Give every build you send to the owner a new `version` in package.json
  (and package-lock.json). The Pebble app keeps an installed app whose
  version hasn't changed, so the owner goes on testing the old build.
- The Release action (`.github/workflows/release.yml`, the same in every
  PET Projects app) builds the .pbw and publishes the GitHub release
  v<version> with it. A session can start it:
  `gh api -X POST repos/anna-filou/<repo>/actions/workflows/release.yml/dispatches -f ref=<default branch>`
  (main; master in Carbon Weather).
  (In a repo with several apps, add `-f "inputs[app]=<folder in apps>"`;
  the release is then <folder>-v<version>.)
  Run it when the owner asks. After a batch of requested changes is done
  (on the default branch, with a new `version` and a `CHANGELOG-<version>.md`, which
  becomes the release notes), propose running it. It stops if v<version>
  is already released. Afterwards check the run (`actions/runs`), its
  warnings (the job's annotations and log), and that the release has the
  .pbw.

### App names

- An app installed from the Pebble store shows the store listing's "App
  name" in the watch's launcher, not `displayName` from package.json. The
  Pebble app builds the watch's entry for the app from the store's locker
  (`appName = title` in libpebble3 `database/entity/LockerEntry.kt`, in
  github.com/coredevices/mobileapp). `displayName` is used only for a
  sideloaded .pbw (the emulator, `pebble install --phone`, a .pbw opened on
  the phone), so the emulator never shows the store name.
- So the two names are not independent: make the store App name the name
  you want on the watch (short, as `displayName`), and put search words in
  the short description and description. Notes++ was first listed as
  "Notes++: Dictated Notes & Reminders", and the launcher showed all of it.

### Permissions (Pebble app on the phone)

- SDK 4.44 builds every app with `manifestVersion` 2, so the Pebble app
  checks permissions. Declare each one the app uses in `usesPermissions` in
  the `pebble` block of package.json, with a `reason` (a short sentence
  about what the app does with it). Then the Pebble app asks when the app is
  installed. An undeclared permission is only asked about when the app
  first uses it, and that first use fails, often silently: Notes++ lost its
  first timeline pin this way while the watch said "Reminder set".
- Check the built app with `unzip -p build/*.pbw appinfo.json`.
- The rules are in the SDK docs' plugins guide:
  https://developer.repebble.com/guides/plugins/preview.md, "Permissions".
  `Pebble.permissions.query(name)` (a Promise of "granted", "denied" or
  "prompt") tells the phone side where it stands.
- The Pebble app's source is public: github.com/coredevices/mobileapp
  (permissions in `libpebble3/.../permissions/`).

### Timeline

- There is no timeline web API any more. The phone side adds pins with
  `Pebble.insertTimelinePin(pin)` (local pins; needs the `Timeline`
  permission) and removes them with `Pebble.deleteTimelinePin(id)`.
  https://developer.repebble.com/guides/pebble-timeline/timeline-local-pins.md

### Official icons and animations

- Action bar icons: the "App Assets" page (see notes/preferences.md).
- System animations (the smiling star on "Done", sent, deleted, alarm...):
  the `pdc-sequence` example, github.com/pebble-examples/pdc-sequence (MIT).
  They are the same files as the watch's own (PebbleOS
  `pebble/resources/normal/snowy/images/animated_pdcs/`): vector frames, not
  GIFs. Add a `.pdc` as a `raw` resource and play it with
  `gdraw_command_sequence_*`. They are black lines with a white fill.
- To look like the watch's own result screens ("Alarm Deleted", "Snooze
  delay set"): show the animation on a coloured background (the system uses
  green for confirmations; Notes++ uses the lighter `GColorScreaminGreen` for
  contrast; white on black-and-white watches), with the text in
  `FONT_KEY_GOTHIC_28` on emery and gabbro and `FONT_KEY_GOTHIC_24_BOLD`
  elsewhere, and the 80x80 box 42 px from the top on emery. The sparkles fly
  up to 15 px above and 26 px right of the 80x80 box, so draw the frames in a
  layer larger than the box, or they are cut off. Time the frames with an
  `Animation` (duration `gdraw_command_sequence_get_total_duration`, frame
  from `gdraw_command_sequence_get_frame_by_elapsed`), not by counting
  timer calls, which runs slow, nor with `time_ms`, which jumps in the
  emulator. The system closes the screen when the animation ends (at least
  1 s), so about 1.5 s for the star. The system's layout is in
  PebbleOS `pebble/src/ui/dialogs/simple_dialog.c` and
  `pebble/src/shell/system_theme_style.c`; its screens are in
  `pebble/tests/unit/support/test_images/test_simple_dialog__*`.
- The watch's own icons (bell, alarm clock, timeline icons) are SVGs in
  github.com/coredevices/PebbleOS, `pebble/resources/normal/base/images/`
  (Apache 2.0). The 25x25 ones are drawn on a pixel grid: rendered 1:1 in a
  browser and made black on transparent, they become clean PNGs. Credit them
  in the README.

### Clock bar

- The strip at the top with the time in bold and the date in regular: large
  type (Gothic 24, 28 pixels high) on emery only. Smaller type on every other
  platform (Gothic 18; 22 pixels high on basalt, diorite and flint, 26 on
  round screens), or it is as large as the text under it. The code is
  `clock_strip.c` in 7 Min Workout's `shared/c`, and `STRIP_*` in Notes++'s
  `main.c`. 3 Tasks has the large one and runs on emery only.

### Settings page (Clay)

- Start every Clay settings page from `src/pkjs/page-style.js` in 3 Tasks or
  Dial Timer (in Notes++ the same rules are part 1 and 3 of
  `page-script.js`). Pass it to Clay as the custom function:
  `new Clay(clayConfig, pageStyle)`. It is a template: copy it whole.
- What it fixes: Clay pads every item in a section 0.75rem on each side, and
  each component's own style removes that padding again (selects, toggles,
  inputs, colours, sliders) with a rule of the same strength. In the Pebble
  app on the phone, Clay's main stylesheet can end up after those rules, so
  they lose and the items look nested twice, with tap highlights that stop
  short of the section's edges (Carbon Weather has the same fault). The
  template's rules are one class (or the form's id) stronger, so they win in
  any order. It also gives primary buttons (Save) black text on a lighter
  orange, for contrast.
- A custom component (such as `textarea.js`) that should span its section
  needs the same strength: `.section > .component.component-<name>
  { padding: 0; }`.
- Desktop browsers show the page correctly either way, so test the phone's
  order: dump the page (see "The emulator in a headless cloud session"),
  open it with Playwright, move the longest `<style>` to the end of `<head>`
  and check that `getComputedStyle` gives each `.section > .component` the
  padding it had before.

### The emulator in a headless cloud session

- If `pebble install` ends with `[Errno 111] Connection refused`, pypkjs
  could not listen on IPv6. Change `pywsgi.WSGIServer(("", self.port)` to
  `("127.0.0.1", self.port)` in the installed `pypkjs/runner/websocket.py`.
  A tooling problem, not an app problem.
- If an install fails with "Failed to find an available port", an old
  `qemu-pebble` is still running that `pebble kill` didn't stop: stop it by
  its process id.
- Touches arrive at (0, 0) whatever is tapped, so touch layouts can't be
  tapped in the emulator.
- Fake dictation: run `pebble transcribe --emulator emery --vnc "some text"`
  in the background, then start dictation in the app. Stop any earlier
  `pebble transcribe` first, or the next dictation hangs.
- The settings page can be driven with Playwright: set `BROWSER` to a script
  that receives the page's URL, then run `pebble emu-app-config`. The
  emulator wraps Clay pages in an iframe; the page itself is the URL's `#`
  part, with `$$RETURN_TO$$` replaced by the `return_to` parameter.
- The emulator's phone (pypkjs) makes timeline pins (DOWN from the watchface
  shows them) but has no permissions: everything is allowed.
- `pebble emu-app-config` gives `BROWSER` a local file whose refresh address
  holds the page; undo its HTML escapes (`&#x27;`, `&amp;`) before using it.
- If an install on diorite fails, try again: the emulator's transfer fails about every
  second time, whatever the version of the app.
- Only one emulator can run with `--vnc` at a time: `pebble kill` before the
  next platform.
- `pebble emu-bt-connection --connected no` does not cut the app off from
  the emulator's phone. Killing pypkjs stops buttons and screenshots too.
  To test "no answer from the phone", use a temporary build whose phone
  side doesn't answer.

## SDK Documentation

The full Pebble SDK documentation is available at https://developer.repebble.com.

An index of every page is at https://developer.repebble.com/llms.txt. Use it to discover what's available. Every page also has a Markdown version: append `.md` to any documentation URL to fetch plain Markdown instead of HTML (e.g. `https://developer.repebble.com/guides/events-and-services/buttons.md`). Prefer the `.md` form when reading docs.

Main Categories:
- Tutorials - Step-by-step learning (C watchface tutorial in 5 parts, advanced topics)
- Developer Guides - Comprehensive reference organized by topic

Key Sections:
- App Resources - Images, fonts, vector graphics, 256 resource limit
- User Interfaces - Layer hierarchy, TextLayer, MenuLayer, round vs rectangular displays
- Events & Services - Buttons, accelerometer, compass, health data, background workers
- Communication - Bluetooth AppMessage, PebbleKit JS/Android/iOS integration
- Graphics & Animations - Drawing APIs, property animations, vector graphics
- Debugging - App logs, GDB, common errors and solutions
- Best Practices - Multi-platform support, battery conservation, modular architecture
- Design & Interaction - Glance-first design, one-click actions, platform guidelines
- App Store Publishing - Submission requirements, assets, analytics

Key Entry Points:
- https://developer.repebble.com/tutorials/watchface-tutorial/part1 - C development start
- https://developer.repebble.com/guides/events-and-services/buttons - Button handling
- https://developer.repebble.com/guides/user-interfaces/layers - UI foundations

## Development Best Practices

- Whenever making changes, run `pebble screenshot --scale 6 --no-open screenshot.png` and view the screenshot to make sure it's what the user requested. If not, make more changes until it does what it's supposed to.

## Emulator Button Control

Control emulator buttons programmatically with `pebble emu-button`:

```bash
# Click a button (press and release)
pebble emu-button click select

# Long press (e.g., 2 seconds to exit app)
pebble emu-button click back --duration 2000

# Repeat clicks (e.g., scroll down 5 times)
pebble emu-button click down --repeat 5

# Faster repeat interval
pebble emu-button click up --repeat 3 --interval 100
```

**Actions:**
- `click` - Press then release (use `--duration` for long press)
- `push` - Hold button down (use `release` to let go)
- `release` - Release all buttons

**Buttons:** `back`, `up`, `select`, `down`

**Best Practices:**
- Use `click` for normal navigation and selection
- Use `click --duration 2000` for long press (e.g., back button to exit)
- Use `--repeat` to scroll through menus instead of multiple commands
- After making UI changes, take a screenshot to verify the result

## AI Interaction Guidelines

- When given an image of a watchface to replicate, describe the target watchface in precise detail. Note every visual element present, as well as size, alignment, font weight, spacing, and location.

## AI Code Review Guidelines

- Once you think you've fulfilled the user's request, ask yourself if you see any issues with the current screenshot, and if there are any differences between the screenshot and the reference image or the user's description. If so, fix them.

## Store submission

Before submitting to the Pebble store or releasing an update, work through `STORE-CHECKLIST.md` and tick what is done.
