# My preferences for Pebble apps

## Look

- It should look like a stock Pebble app, at home on the watch.
- System fonts, stock components and official system icons.
- Black and white by default, because it is usually the most readable. Colour is fine, but use it sparingly and for a reason.
- Readability beats stock. If a stock component's text is too small to read (the status bar's clock, for example), replace it with a larger one that still looks stock.
- No empty black bands at the top or edges of the screen.
- Bold for the main text, regular weight for secondary text.
- Make text quieter with weight and size, not with grey.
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

- The stock action bar draws every icon 1 pixel to the right of the bar's centre. That is how Pebble works. Leave it; I don't want stock components tweaked.
- The icons must be centred in relation to each other. Draw all of an app's action bar icons on the same canvas (14×16 in Visual Timer), with each shape centred in it.
- The icons must look the same size. A ring or circle looks smaller than a square of the same width, so draw it wider: in Visual Timer the restart ring is 14 wide and the stop square is 12.
- Use Pebble's own icon shapes where they exist, and draw the rest to match.
- Before showing me icons, check them: enlarge the action bar and draw a line 1 pixel right of the bar's centre. Every icon must sit evenly on that line.

## Screenshots

- Check every screenshot before using it anywhere: all action bar icons must sit on the same line. A banner or store picture is only as good as the screenshots in it.
- Never set the emulator's clock backwards and then take a screenshot without restarting the app. The action bar times its "button pressed" nudge by the clock, so a backward change leaves icons stuck 5 pixels to the side. This put crooked icons in the first Visual Timer banner.

## Store banner

- 720×320, on a flat colour that matches the store icon.
- Three real screenshots at full size (200×228 on the Pebble Time 2), never shrunk or stretched.
- Visual Timer shows the screens in plain borders, with no drawn watch around them.
- Each screenshot has rounded corners and sits in a border. Use these sizes:
  - Screenshot corner radius: 14.
  - Border width: 8.
  - Outer corner radius: 22. It is always the inner radius plus the border width, so the two curves run parallel.
- The border is a darker shade of the background (dark red `#AA0000` on `#FF5555`), never black. Black looks like part of the screenshot.
- Make the three screens differ so the banner looks balanced. In Visual Timer the outer two have the dial numbers outside and the middle one has them inside, in three colours.
