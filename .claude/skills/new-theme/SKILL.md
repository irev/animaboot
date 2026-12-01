---
name: new-theme
description: Scaffold a new built-in AnimaBoot theme the right way — copy the minimal template, register the name, and stub the matching Plymouth splash. Use when the user wants to add or start a new boot-menu theme.
---

# Scaffold a new AnimaBoot theme

Create a new built-in C theme named `$ARGUMENTS` (the theme name, kebab-case, e.g. `aurora`). If no name was given, ask for one first. Read `docs/THEMES.md` before writing code — it is the authoring guide and is authoritative over anything below.

A built-in theme **only draws**. The core handles config, entries, kernel lists, navigation, countdown, clock, animation, and booting, then hands the theme a `ThemeFrame` snapshot each frame plus a `ThemeContext` (screen, fonts). Draw with the `theme_kit` helper API (`kit_*`, `face_init`, etc.) from `include/animaboot/theme_kit.h`.

## Steps
1. **Read the template and the smallest example.** Open `docs/THEMES.md` and `src/themes/minimal/minimal.c`. `minimal` is the documented smallest theme — base the new one on it, not on a complex theme, unless the user asks otherwise.
2. **Create the source file** at `src/themes/<name>/<name>.c`. Use the directory/file naming already in `src/themes/` (note some dirs use underscores, e.g. `cyberpunk_hud`, while the registered theme name uses a hyphen, e.g. `cyberpunk-hud`). Match the existing registration/struct wiring exactly — read how `minimal` registers itself and mirror it for the new name.
3. **Register the theme name** in `hooks/bin/animaboot` — add it to the `THEMES="..."` list so `animaboot --theme <name>` and `make themes` know about it.
4. **Wire it into the build** the same way existing themes are picked up (check how the Makefile and the theme registry in `src/core/` enumerate `src/themes/*` — follow the existing mechanism; don't invent a new one).
5. **Matching Plymouth splash (optional but expected for a finished theme):** each theme has a matching Plymouth boot/restart/shutdown splash under `assets/plymouth/`. If the user wants the full set, stub one from the shared template; otherwise note it's still to do.
6. **Style:** 4-space indent, `ColumnLimit: 0` (no wrapping), Allman braces on functions, `char *p` pointer style — the format-on-edit hook runs clang-format, but write it clean.
7. **Build check:** run `make` to confirm it compiles. Offer `make qemu` to preview the menu with `--theme <name>`.
8. Keep the change minimal and self-contained. Don't change the default theme in `config/animaboot.conf` unless asked.

Report the files created/edited and the exact command to preview the theme.
