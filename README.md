# auto-drr-win11
Minimal system tray app that saves battery by toggling Dynamic Refresh Rate settings upon plugging/unplugging a Windows 11 laptop or turning Energy Saver on/off.

## Usage

- runs in the system tray: green dot = DRR on, red dot = DRR off
- double-click the tray icon to toggle DRR manually
- right-click for the context menu ("Turn DRR on/off", "Auto-switch DRR", "Follow Energy Saver", "Exit")
- auto-switching (on by default) never keeps DRR on while plugged in; on battery, DRR is on only while Energy Saver is on. unchecking it leaves DRR as-is until toggled manually, and re-checking it immediately reapplies DRR for the current power state
	- unchecking "Follow Energy Saver" (on by default) ignores Energy Saver: DRR is then on whenever unplugged
	- Energy Saver detection needs Windows 11 24H2 or newer; on older versions only plugging/unplugging is followed and "Follow Energy Saver" is grayed out
- after waking from sleep/hibernation the power source is re-checked, in case it changed while asleep
- logs are written to `DRRTool.log` next to the executable
- `scripts/add-to-startup.bat [path\to\DRRTool.exe]` / `scripts/remove-from-startup.bat` add/remove a shortcut in the user's startup folder

## TODO:

- [x] implement DisplayConfig switch to functionally work as GUI DRR switch
	- currently limited to 60hz as base DRR refresh rate
- [x] implement systray
	- doubleclick - toggle DRR on command
	- rightclick brings up context menu with "Turn DRR on/off", "Auto-switch DRR", "Follow Energy Saver", "Exit" options
	- green/red icon depending on DRR state
- [x] add systray context menu toggle for auto-switching behavior
- [x] re-check power source after waking from sleep/hibernation
- [x] switch DRR on Energy Saver on/off (Windows 11 24H2+)
	- toggleable via "Follow Energy Saver" in the context menu
- [x] swap console logging to file logging
- [x] add scripts for adding to/removing from startup folder
- [x] split up tray logic to different module (?)
- [ ] work with other refresh rates and monitor setups, not just mine
	- detect the panel's base DRR rate, or make it configurable, instead of hardcoding 60hz
- [ ] website for SEO with download page
