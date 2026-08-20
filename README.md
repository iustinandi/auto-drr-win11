# auto-drr-win11
Minimal system tray app that saves battery by toggling Dynamic Refresh Rate settings upon plugging/unplugging a Windows 11 laptop.

## TODO:

- [ ] implement DisplayConfig switch to functionally work as GUI DRR switch
	
    (am likely taking 60hz hardcoded base for this, i don't think DRR is usually used with another virtual RR value anyway)
	- this implies first checking to see if the current display mode is even above 60hz, if it's not, toggle will abort
	- if it is, i suppose i'd need to look for modes/set everything such that virtual RR is 60hz and physical is 120hz or max (will have to look into DRR 60-144 is practiced because it might not be)
- [ ] implement systray
	- leftclick - toggle DRR on command
	- rightclick brings up context menu with "Toggle DRR", "Exit" options
	- some sort of icon
- [ ] add systray context menu toggle for auto-switching behavior
- [ ] swap console logging to file logging maybe (or debug log window idk?)
- [ ] add scripts for adding to/removing from startup folder
- [ ] split up tray logic to different module (?)
