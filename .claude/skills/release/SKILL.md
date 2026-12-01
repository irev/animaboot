---
name: release
description: Prepare an AnimaBoot release — add the CHANGELOG.md entry that drives the build version and SBAT, then make the Conventional chore(release) commit. User-triggered only.
disable-model-invocation: true
---

# Prepare an AnimaBoot release

Prepare the release for version `$ARGUMENTS` (e.g. `1.2.0`). If no version was given, ask for the target version and stop until you have it.

**Why this matters:** the build version is *derived* from `CHANGELOG.md` — the Makefile `sed`-extracts the first `## [x.y.z]` heading into `-DANIMABOOT_VERSION`, and `src/sbat.o` depends on `CHANGELOG.md`. The changelog is the source of truth; there is no separate version constant to bump.

## Steps
1. **Confirm the version** and that it's ahead of the current top `## [x.y.z]` heading in `CHANGELOG.md`. Follow semver and match the existing changelog format exactly (read the file first).
2. **Write the changelog entry.** Add a new `## [$ARGUMENTS]` section at the top (below any header/unreleased section, matching the file's existing layout). Summarize the changes since the last release — derive them from `git log <last-tag-or-release-commit>..HEAD`, grouped by Conventional Commit type (Added/Changed/Fixed). Confirm the summary with the user before committing.
3. **Check for other references** to the version that need updating (grep the repo for the previous version string: docs, README badges, config). Update any that are real; don't touch generated/build artifacts.
4. **Build to verify** the version propagates: `make` and confirm `-DANIMABOOT_VERSION` reflects `$ARGUMENTS` (e.g. check `make debug` output or the built binary). Run `make test`.
5. **Commit** with a Conventional message: `chore(release): prepare AnimaBoot $ARGUMENTS`. Follow the user's commit rules in CLAUDE.local.md (no `Co-Authored-By: ... noreply@anthropic.com` line).
6. **Do not** tag, push, or create a GitHub release unless the user explicitly asks. Report what changed and the suggested next steps (tag/push).
