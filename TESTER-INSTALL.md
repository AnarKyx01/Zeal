# Zeal 1.5.2 Beta 27 - Tester installation

This compiled beta does not require Visual Studio or compiling.

1. Completely exit EverQuest.
2. Back up your existing Zeal.asi, zeal.ini, and uifiles folder.
3. Extract the compiled Zeal_1.5.2_Beta27.zip directly into the EverQuest folder containing eqgame.exe. Allow matching files to be replaced and folders to merge. Do not delete unrelated UI files.
4. Custom-UI/NillipussUI_1440p is optional. Only if using this exact skin and wanting the customized Actions window, copy its contents into uifiles/NillipussUI_1440p after backing up your skin.
5. Start EverQuest normally. No /loadskin needed. Confirm /zeal version contains raidmain-beta27-e0063d2.

## Raid Main Tanks
- /tag filter on and /tag suppress on: hide tracker chat and retain existing tag support.
- /raiddef on: show and enable the tracker; default off.
- /raiddef local off: enable sharing; previous saved settings are respected.
- /raiddef rsay on: default raid-chat transport.
- /raiddef channel off: default Zt transport disabled.
- /raiddef sync: efficient Beta 27 status request (or click Sync).
- /raiddef sync legacy: temporary mixed Beta 25/27 request.
- /raiddef local on: stop sending/processing shared tracker messages.
- /raiddef debug on: diagnostic output only; default off.

The raid leader should run Beta 27 for efficient shared tank order synchronization.
Normal Zeal may suppress messages but does not participate in the tracker.
Report unexpected messages, timer accuracy, raid-order issues and zoning behavior.
