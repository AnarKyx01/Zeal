# Zeal 1.5.2 Beta 28 - Tester installation

This compiled beta does not require Visual Studio or compiling.

1. Completely exit EverQuest.
2. Back up your existing Zeal.asi, zeal.ini, and uifiles folder.
3. Extract the compiled Zeal_1.5.2_Beta28.zip directly into the EverQuest folder containing eqgame.exe. Allow matching files to be replaced and folders to merge. Do not delete unrelated UI files.
4. Custom-UI/NillipussUI_1440p is optional. Only if using this exact skin and wanting the customized Actions window, copy its contents into uifiles/NillipussUI_1440p after backing up your skin.
5. Start EverQuest normally. No /loadskin needed. Confirm /zeal version contains raidmain-beta28-e0063d2.

## Raid Main Tanks
- /tag filter on and /tag suppress on: hide tracker chat and retain existing tag support.
- /raiddef on: show and enable the tracker; default off.
- /raiddef local off: enable sharing; previous saved settings are respected.
- Raid chat is the only shared transport. No Zt channel required.
- If raid chat was explicitly disabled in an earlier beta, the upgrade preserves silence in local-only mode until /raiddef local off.
- /raiddef sync: manual refresh (automatic sync on join/reconnect/zone; or click Sync).
- Outside a raid, the window displays your local tank and timers only.
- For eligible Warriors in a raid, Zeal uses the native argument-free /disc status check on join, zone recovery or manual Sync, limited to once per 30 seconds. No discipline is activated.
- /raiddef sync legacy: temporary mixed Beta 25/28 request.
- /raiddef local on: stop sending/processing shared tracker messages.
- /raiddef debug on: diagnostic output only; default off.

The raid leader should run Beta 28 for efficient shared tank order synchronization.
Normal Zeal may suppress messages but does not participate in the tracker.
Report unexpected messages, timer accuracy, raid-order issues and zoning behavior.
