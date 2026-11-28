# auto-drr-win11
Minimal system tray app that saves battery by toggling Dynamic Refresh Rate settings upon plugging/unplugging a Windows 11 laptop.

## Usage

- runs in the system tray: green dot = DRR on, red dot = DRR off
- double-click the tray icon to toggle DRR manually
- right-click for the context menu ("Turn DRR on/off", "Auto-switch on plug/unplug", "Exit")
- auto-switching (on by default) turns DRR on when unplugged and off when plugged in; unchecking it leaves DRR as-is until toggled manually, and re-checking it immediately reapplies DRR for the current power state
- logs are written to `DRRTool.log` next to the executable
- `scripts/add-to-startup.bat [path\to\DRRTool.exe]` / `scripts/remove-from-startup.bat` add/remove a shortcut in the user's startup folder

## TODO:

- [x] implement DisplayConfig switch to functionally work as GUI DRR switch
	- currently limited to 60hz as base DRR refresh rate
- [x] implement systray
	- doubleclick - toggle DRR on command
	- rightclick brings up context menu with "Turn DRR on/off", "Exit" options
	- green/red icon depending on DRR state
- [x] add systray context menu toggle for auto-switching behavior
- [x] swap console logging to file logging
- [x] add scripts for adding to/removing from startup folder
- [ ] split up tray logic to different module (?)
- [ ] website for SEO with download page
