# auto-drr-win11
Minimal system tray app that saves battery by toggling Dynamic Refresh Rate settings upon plugging/unplugging a Windows 11 laptop.

## TODO:

- [x] implement DisplayConfig switch to functionally work as GUI DRR switch
	- currently limited to 60hz as base DRR refresh rate
- [ ] implement systray
	- leftclick - toggle DRR on command
	- rightclick brings up context menu with "Toggle DRR", "Exit" options
	- some sort of icon
- [ ] add systray context menu toggle for auto-switching behavior
- [ ] swap console logging to file logging maybe (or debug log window idk?)
- [ ] add scripts for adding to/removing from startup folder
- [ ] split up tray logic to different module (?)
