# My preferences for Pebble apps

This file stands on its own. It should make sense without my repositories or earlier conversations. My apps so far are 3 Tasks and Dial Timer, both for the Pebble Time 2 (platform name `emery`, 200×228 pixels).

## Look

- It should look like a stock Pebble app, at home on the watch.
- System fonts, stock components and official system icons.
- Black and white by default, because it is usually the most readable. Colour is fine, but use it sparingly and for a reason.
- Readability beats stock. If a stock component's text is too small to read (the status bar's clock, for example), replace it with a larger one that still looks stock.
- The clock bar (the time and date at the top) must never be as large as the text under it. On the Pebble Time 2: 24-point type, 28 pixels high. On the older, smaller rectangular watches: 18-point type, 22 pixels high. On round watches: 18-point type, 26 pixels high.
- No empty black bands at the top or edges of the screen.
- Bold for the main text, regular weight for secondary text.
- Make text quieter with weight and size, not with grey.
- Typographic apostrophes and quotes in text the user reads: ’ not ', “ ” not " (couldn’t, note’s, “Call mum tomorrow”).
- Line things up: text on a shared left edge, rows and icons level with the physical buttons.
- A custom icon only if it matches the system icon style exactly.
- Short name on the watch, so the launcher never cuts it off.

## Code

- As little custom code as possible.
- Native, documented ways only. If the SDK has no setting for something, tell me; don't hack around it.
- No one-off fixes. A style change applies to every component of that kind.
- Keep version 1 simple. Park extra ideas for version 2.

## Settings page

- Stock Clay. Custom pieces must look like stock Clay.
- Main buttons (Save and the like) always use these colours:
  - Resting: black text on `#FF7E4D`.
  - Pressed: black text on `#FF5F5F`.
- Why: stock Clay uses white text on `#FF4700`, which is hard to read (contrast 3.41:1). Black on this lighter orange is 8.34:1 and still reads as Pebble orange. A darker orange looked disabled, and a lighter one stopped looking like Pebble.
- Set them once for every main button, not button by button. In Clay, a custom function can add one style rule like this:

```css
.button.primary, .button[type=submit], button.primary, button[type=submit] {
  background-color: #FF7E4D; color: #000000;
}
.button.primary:active, .button[type=submit]:active, button.primary:active, button[type=submit]:active {
  background-color: #FF5F5F;
}
```

## Working with me

- Ask before you do anything. Don't assume how the app should behave.
- Explain in plain language, and explain every file you add.
- Show me before I decide: screenshots, before and after, a few candidates.
- Make experiments easy to undo.
- Check the docs before answering questions about how Pebble works.
- Tell me what was only tested in the emulator.

## Publishing

- Author name: PET Projects.
- Credit the app that inspired mine.

## Action bar icons

The action bar is the black strip of icons beside the watch's right-hand buttons.

### Where the icons come from

- Pebble publishes a small set of ready-made action bar icons on its developer site, on the "App Assets" page: https://developer.repebble.com/guides/app-resources/app-assets/
- Each icon is a PNG at `https://developer.repebble.com/assets/images/guides/design-and-interaction/icons/NAME.png`, with one of these names:

| NAME | Size | Shows |
| --- | --- | --- |
| `action_bar_icon_check` | 17×14 | Tick |
| `action_bar_icon_dismiss` | 14×14 | X |
| `action_bar_icon_up` | 12×7 | Up arrow |
| `action_bar_icon_down` | 12×7 | Down arrow |
| `action_bar_icon_edit` | 14×14 | Pencil |
| `action_bar_icon_delete` | 14×14 | Bin |
| `action_bar_icon_snooze` | 14×14 | Zzz |
| `music_icon_ellipsis` | 16×4 | Three dots |
| `music_icon_play` | 10×14 | Play |
| `music_icon_pause` | 12×14 | Pause |
| `music_icon_skip_forward` | 14×14 | Skip forward |
| `music_icon_skip_backward` | 14×14 | Skip backward |
| `music_icon_volume_up` | 20×13 | Speaker with a plus |
| `music_icon_volume_down` | 20×13 | Speaker with a minus |

- That is the whole set. It has no plain plus, minus, stop or restart. Anything missing has to be drawn.
- Pebble's files are black shapes on white. The action bar is black, so the app needs white shapes on a transparent background, with every pixel either fully white or fully transparent.
- The SDK allows icons up to 28 wide and 18 tall.
- In a project the icons live in `resources/images/` and are listed under `resources` in `package.json`.

### What my apps use

- 3 Tasks: the tick and the X are Pebble's own files, pixel for pixel, turned white on transparent.
- Dial Timer: pause is Pebble's shape pixel for pixel. Play is Pebble's triangle with its grey edge pixels made solid white. Plus, minus, stop and restart are not in Pebble's set, so they are drawn to match: 14 pixels tall, solid shapes, lines 3 to 4 pixels thick.

### Rules

- Use Pebble's own icon shapes where they exist, and draw the rest to match.
- The stock action bar draws every icon 1 pixel to the right of the bar's centre. That is how Pebble works: the watch's software starts each icon's box 1 pixel in from the bar's left edge (PebbleOS, `pebble/applib/ui/action_bar_layer.c` in github.com/coredevices/PebbleOS). Leave it; I don't want stock components tweaked.
- The icons must be centred in relation to each other. Give every action bar icon in an app the same canvas size (14×16 in Dial Timer) and centre each shape in it. Pebble's own files differ in size, and the X has 2 empty pixels on its left and 1 on its right, so re-centre them too.
- The icons must look the same size. A ring or circle looks smaller than a square of the same width, so draw it wider: in Dial Timer the restart ring is 14 wide and the stop square is 12.
- Before showing me icons, check them: enlarge the action bar and draw a line 1 pixel right of the bar's centre. Every icon must sit evenly on that line. On the Pebble Time 2 the bar covers x 166 to 199, so the line is at x = 184.

## Screenshots

- Take them in the emulator at the watch's exact size: `pebble install --emulator emery`, then `pebble screenshot --no-open FILE.png` (200×228 on the Pebble Time 2).
- `pebble emu-set-time --emulator emery "10:30:00"` sets the emulator's clock, so the times in a screenshot read cleanly.
- Never set the emulator's clock backwards and then take a screenshot without restarting the app (run `pebble install --emulator emery` again). The action bar times its "button pressed" nudge by the clock, so a backward change leaves icons stuck 5 pixels to the side. This put crooked icons in the first Dial Timer banner.
- Check every screenshot before using it anywhere: all action bar icons must sit on the same line. A banner or store picture is only as good as the screenshots in it.

## Store banner

- 720×320, on a flat colour that matches the store icon.
- Three real screenshots at full size (200×228 on the Pebble Time 2), never shrunk or stretched.
- Dial Timer shows the screens in plain borders, with no drawn watch around them.
- Each screenshot has rounded corners and sits in a border. Use these sizes:
  - Screenshot corner radius: 14.
  - Border width: 8.
  - Outer corner radius: 22. It is always the inner radius plus the border width, so the two curves run parallel.
- The border is a darker shade of the background (dark red `#AA0000` on `#FF5555`), never black. Black looks like part of the screenshot.
- Make the three screens differ so the banner looks balanced. In Dial Timer the outer two have the dial numbers outside and the middle one has them inside, in three colours.
