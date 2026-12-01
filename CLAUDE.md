# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

AnimaBoot is a graphical UEFI boot menu for Linux, written in freestanding C (gnu-efi) and compiled to `animaboot.efi`. Fork of Aarambh (GPL-3.0).

## Build / test / run
- `make` — build `build/animaboot.efi`. **x86_64 only** (hard-errors on other arches); **gnu-efi required**. First build downloads `stb_*.h` into `third_party/stb/` via curl (needs network).
- `make test` — hooks, failure-path, and unit suites. Fully sandboxed; never touches the host ESP. Use `UPDATE=1 make test` to rewrite expected fixtures after an intended change.
- `make qemu` — boot the menu in QEMU with a throwaway ESP. `make qemu SECURE_BOOT=1` for the Secure Boot path. `tests/qemu/run.sh --no-kvm` works without KVM.
- `make assets` — regenerate logos/backgrounds/Plymouth themes (needs imagemagick, dejavu fonts, librsvg).
- `make install` / `make themes` (list themes) / `make debug` / `make clean`.

## Versioning (important)
The build version is **derived from `CHANGELOG.md`** — the Makefile `sed`-extracts the first `## [x.y.z]` heading into `-DANIMABOOT_VERSION`, and `src/sbat.o` depends on `CHANGELOG.md`. There is no separate version constant; editing the changelog changes the build. Release = new top changelog entry + `chore(release): prepare AnimaBoot X.Y.Z` commit.

## Code style
- Formatter is **clang-format** (`.clang-format` at root). No make target — run `clang-format -i <files>`.
- Key deviations from defaults: 4-space indent, **`ColumnLimit: 0`** (no auto-wrap), Allman braces on functions / K&R on statements, `char *p` pointer style, `SortIncludes: false`.
- `.editorconfig`: LF, final newline, trim trailing whitespace; 4-space everywhere **except Makefile (tabs)**.

## Architecture
- `src/core/` config, entries, autodetect, theme registry, input, navigation, countdown. `src/boot/` launcher, linux, initrd, secure_boot, plymouth. `src/efi/` UEFI service wrappers. `src/gfx/` software renderer (png, font, blit). `src/ui/` widgets. `src/lib/` freestanding mem/str/math. `main.c` is the UEFI entry point.
- `include/animaboot/` is the public theme API (`theme.h`, `theme_kit.h`, `widgets.h`).
- **Themes only draw.** The core builds each frame and hands the theme a `ThemeFrame` snapshot + `ThemeContext` (screen, fonts); themes render via the `theme_kit` API. Each built-in theme is one C file at `src/themes/<name>/<name>.c`, registered in `hooks/bin/animaboot` (`THEMES=...`), with a matching Plymouth splash under `assets/plymouth/`. `minimal` is the smallest example; authoring guide is `docs/THEMES.md`. Use `/new-theme <name>` to scaffold one.
- `hooks/` holds the bash distro-integration layer (grub/systemd/apt/pacman triggers).

## Conventions
- **Conventional Commits** with scopes like `themes`, `qemu`, `release` (e.g. `feat(themes):`, `fix(themes):`, `test(qemu):`, `chore(release):`).
