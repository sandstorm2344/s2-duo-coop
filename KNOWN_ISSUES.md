# NOLA Sandstorm: Known issues

[← Back to the overview](README.md)

## Open NOLA reports we need a log for

These come from NOLA's issue tracker and could not be fixed from the code alone. If you hit one, press **Ctrl+F10** right away (both PCs save a report), then run `collect_logs.bat` on both PCs and send the zips. If you are stuck, **Ctrl+End** gives back control.

- **Stash items a joiner put in disappear, or the joiner's stash always matches the host's** ([#114](https://github.com/Joaovitor404silva/NOLA-Stalker2-Coop/issues/114)). May be fixed in 0.1.0: stash records now count the gear slots too. If you still see it, Ctrl+F10 right after closing the stash.
- **An item is duplicated when both players take it from the stash at the same time** ([#93](https://github.com/Joaovitor404silva/NOLA-Stalker2-Coop/issues/93)). May be fixed in 0.1.0: a take behind queued deposits now cancels them or records the debt.
- **A weapon dropped by one player and picked up by the other can be duplicated** ([#119](https://github.com/Joaovitor404silva/NOLA-Stalker2-Coop/issues/119)). The logs show two identical drops reported at once. May be fixed in 0.1.0: a drop is now capped at what is really on the ground. If you still see it, we need a fresh pair of reports.
- **Stuck while both players butcher the same mutant** ([#100](https://github.com/Joaovitor404silva/NOLA-Stalker2-Coop/issues/100)). Ctrl+End should free you.
- **No bolt for the joiner after the host loads a save past the prologue** ([#113](https://github.com/Joaovitor404silva/NOLA-Stalker2-Coop/issues/113)). We need the bolt's item id from a log of your game.
- **Psy effect stays on after leaving the area or after a revive** ([#73](https://github.com/Joaovitor404silva/NOLA-Stalker2-Coop/issues/73)).
- **Crashes** ([#105](https://github.com/Joaovitor404silva/NOLA-Stalker2-Coop/issues/105), [#110](https://github.com/Joaovitor404silva/NOLA-Stalker2-Coop/issues/110)). `collect_logs.bat` takes the game's crash reports. Both players should own the same DLC (#110 was a joiner without Cost of Hope).

## Older known issues (from NOLA)

- **Game patch:** v1.6.1 needs the STALKER 2 patch Update 2.1 (Steam build 26123434). On older game builds use v1.2.0; on newer builds the co-op entries may be missing until NOLA Sandstorm is updated.

- **Items a joiner picked up after the host's last save** come back as fresh items without their upgrades when the host reloads.
- **Weapon upgrades** carry over when items are put into a box or dropped (v1.1). A joiner's money and items are kept on rejoin (v1.3.0), but upgrades have not been verified after a join or reload.
- **NPC animations** on a joiner's screen sometimes reset or stutter (better in v1.3.0, not fixed).
- **Compass:** nearby enemies get no direction marker on the compass (not fixed yet).
- **One huge hit** (for example a grenade at close range) can kill a joiner outright, without the downed state.
- **The host going silent** is not tested in game, so what a joiner sees then may not be right yet.
- **Running enemies and mutants:** on a joiner's PC the legs now follow the body more often, but fast running can still slide a little, and dogs less well than humans.
- **An extra body** of another player can sometimes be seen after a very long jump (a long teleport).
- **Messages:** the NOLA Sandstorm message box borrows the game's tutorial box, so a game tutorial hint can replace a NOLA Sandstorm message.
- **Quitting the game while Steam is running** used to crash the game on exit (no data is lost). A fix has been included since v1.0 but has not been confirmed in game yet.
- **Dead bodies:** a body that was already emptied before the host reloaded can become lootable again after the reload.
- **Cover:** enemies in cover show the cover animation in most checks, but can stand up for a moment when they change cover.
- **Dead enemies:** about 1 in 8 dead enemies lay upright on a joiner's screen in a test.
- **First mission:** the cave fire, a few journal lines and a sound from the host's story do not reach the joiner.
- **Graphics settings:** if a joiner's hair or object detail setting is lower than the host's, enemies look coarser on that PC. Set them the same.
- **Dropped items:** after a host reload, an item restored on the ground can be removed again by a later save and load.
- **Not yet checked live in v1.3.0:** host-only story quests, neutral enemy copies, wounded enemy sync and the bar cutscene dialog (see the changelog).
- **No crouch-walk animation** on the partner: the game has none for other characters, so a crouched partner slides along with still legs.
- **Throwing the bolt** on the partner uses the rifle grenade-throw motion.
- **Movement smoothing over the Steam relay** is in, but the remaining delay there was not measured (testing used LAN).
- **Mixed versions:** v1.6.0 and v1.6.1 cannot play together; every player must install v1.6.1.
- **Vendors:** trades are local to each player (own money, own copy of the stock). Two players at one vendor at the same time has not been tested.
- **Team marks:** the opt-out has not been tested in a live session yet.
- **Escape from the Cage:** the joiner keeps their weapons when the host is disarmed (each player keeps their own gear in co-op). The black screen part of this report is fixed.
- **Four or five players and long play sessions** have not had proper testing yet.

If something breaks, please say what you were doing. Back up your saves before you try it.

---

[← Back to the overview](README.md)
