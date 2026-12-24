# Proposed independent upstream Zeal pull requests

Keep the consolidated beta for testing. Do not submit the combined zip as a PR.
Each PR should start from current upstream main, with focused tests/docs and no custom personal UI files or beta build scripts.

1. Wizard familiar dismissal: opt-in per character, login and zone callbacks,
   one-shot time window, ownership/type/name/buff validation. Files: familiar_dismiss*,
   service/callback/project integration, isolated policy tests.
2. Spell tooltip modifiers: worn, buff, AA, specialization estimates and user
   color command, class-aware critical chance estimates. Files: item_display.*, spell_focus_preview.h, corresponding
   tests and project file entry. Separate generic RGB utility from stat_caps.h
   so this PR does not require PR 3; avoid copying GPL server implementation.
3. Combined stat label enhancement: optional existing stat EQType 5–11
   cap coloring, plus EQTypes 150–186 for regen, FT, haste, ATK, DS, Mod2
   and class-aware row labels. Use existing native and Zeal data sources.
   Keep personal Actions XML and tab textures separate.
   Files: stat_caps.h, bonus_stats.h, labels.*, tests, project entries/docs.

4. Discipline timer window: isolated catalog, packet observer, persisted estimate,
   UI integration, persisted per-character size/position/visibility, and both XML variants plus shared texture, with unit tests.
   Verify timer group rule and live client behavior before submission.

Status: familiar, spell-focus and stat-label PRs submitted. Beta 12 follow-up
patches for direct crit damage (PR2) and haste cap color (PR3) are separate.
Discipline timer PR deferred. Rebase/verify independent Windows builds
and behavior before submitting. Do not submit the consolidated beta.

5. Independent generic ZT: tag-channel protocol envelope: existing tag filter and suppress settings, versioned feature callbacks and isolated tests. Submit separately before migrating raid tracker messages.
