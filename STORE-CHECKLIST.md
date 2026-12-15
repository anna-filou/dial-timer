# Store submission checklist

Everything the Pebble store needs, so nothing is forgotten. Agents: work through this before any store submission or update, and tick items here as they are done.

Submit on the Developer Dashboard: https://developer.repebble.com/dashboard

## App

- [x] `package.json`: `displayName` (name on the watch when sideloaded; the store App name must match it), `author`, a new `version` (a version can never be reused), `targetPlatforms` (emery)
- [x] Launcher icon: 25×25 PNG, `resources/images/menu_icon.png`, `"menuIcon": true` in `package.json`. Must look right in the watch's app list, selected and not
- [x] Only the capabilities the app uses (location, internet domains, etc.)
- [x] Release build: `pebble build`, tested on the watch

## Images

- [x] Small store icon, 80×80 (design/icons/store-icon-80.png). Required, shown beside the name in lists
- [x] Large store icon, 144×144 (design/icons/store-icon-144.png)
- Store icon style, shared by all PET Projects apps: the app's icon as pixel art on a 23×23 grid, 2 px black outline, white fill, black 2 px strokes, at most one accent colour; scaled ×2 (80) and ×4 (144) in whole pixels, centred on one flat light colour from the Pebble palette (3 Tasks: Picton Blue, Dial Timer: Sunset Orange, Carbon Weather: Tiffany Blue)
- [x] Screenshots in `screenshots/`: exact screen size (200×228 on Pebble Time 2), no watch frame, up to 5 per platform, GIFs allowed, named `<platform>_<n>.png`. **The first one is the app's picture in store lists**, so make it the best
- [x] Banner, 720×320 (optional): design/banner-720x320.png, recipe in notes/preferences.md

## Text

- [x] Short description: one line
- [x] Description: plain text (no formatting), a short overview of why the app is useful, then a `Features:` list with `- ` bullets
- [x] Credits: if the app is a fork, say what it started from and who made it
- [x] Category (watchapps): Daily, Tools & Utilities, Notifications, Remotes, Health & Fitness or Games
- [x] Source code link: the GitHub repository

## Release

- [x] Upload the `.pbw` on the dashboard (new apps: create the listing; updates: the app → **New Release**)

## After publishing

- [x] Store badge at the top of `README.md`, linking to the store page. Use the app's link from the store (`https://apps.repebble.com/<name>_<id>`) and the hex of the store icon's background (`FF5555`):

  ```markdown
  [![Get it on the Pebble App Store](https://img.shields.io/badge/Get_it_on-Pebble_App_Store-COLOUR)](STORE_LINK)
  ```

  Pebble has no official store badge; this is a shields.io badge (an image built from its URL: `Get_it_on` is the left text, `Pebble_App_Store` the right text, `_` is a space, the last part is the colour).
