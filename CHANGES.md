% Spectral Suite
## Version 2.3.1
    * The plugins run on macOS 11 Big Sur and later again; 2.2.0 and 2.3.0
      needed macOS 15
    * Fixed Morph crashing when its graph is shown or changed, or when a
      project or preset is loaded after its window was closed
    * Frequency Shift's Scale now works when Shift is set. Shift or Scale on
      their own sound exactly as before
    * Fixed a crash when a plugin window was closed while it was checking
      for updates
    * Fixed a possible crash or glitch when changing the FFT window type
## Version 2.3.0
    * Fixed Phase Lock crashing when toggled quickly during playback
    * Fixed Bin Scrambler going silent or extremely loud when a project is
      loaded with a non-default FFT size
    * Changing FFT size, overlap, style or window during use is more reliable
    * New installers: macOS (Intel and Apple Silicon) and Windows, plus a
      Linux build
    * Removed a stray "C4" label from Frequency Magnet
## Version 2.2.0
    * Added 'Scale' parameter to Frequency Shift
## Version 2.1.12
    * Fix bug in phase lock where audio would continue playing even when
      playhead is stopped
## Version 2.1.11
    * Fix au validation so plugins should work better in Logic on Mac
    * Added max and min settings for frequency magnet
## Version 2.1.10
    * Contribution by a5632645 fixed spectral gate tilt checkbox issue
    * Fixed some memory leaks
## Version 2.1.9
    * Fixed issue with morph playing no audio when UI not shown
## Version 2.1.8
    * Added overlap count and window settings
## Version 2.1.7
	* Added 'tilt' parameter to Spectral Gate
## Version 2.1.6
	* Bug fixes
## Version 2.1.5
	* Fixed bugs with Phase Vocoder
## Version 2.1.4
	* Can enable/disable 'Phase Vocoder' style fft in the settings for each plugin
## Version 2.1.3
	* Descriptions on parameters
	* Fixed Morph muting audio when FFT size changed
	* Bin scrambler allows 0 scatter
## Version 2.1.2
	* Reopening morph UI restores graph
	* Removed dry signal from morph	
## Version 2.1.1
	* Improved morph efficiency
	* New package installer for Mac
## Version 2.1.0
	* Phase Lock plugin
	* Morph plugin    
## Version 2.0.3
	* Fixed issue with incorrect latency being reported to host
	* Frequency Magnet now has option to undo the previous bugfix in 2.0.1
	* Urls on about page are now clickable
	* About page now really ugly
## Version 2.0.2
	* With AU plugins
	* Plugins load correctly in REAPER
	* Should now be able to support more than 2 channels (untested)
	* Frequency Shift now increments in 1hz instead of 10hz
	* About page has contact details
	* Plugins load correctly on Max MSP
	* Can load multiple plugins on FL Studio
## Version 2.0.1
	* Fixed bug in frequency magnet producing incorrect bass frequencies

	* Can now specify the random seed in the bin scrambler making this deterministic. 
	0 is a seed based on time effectively making this non-deterministic.
	Can select this using the settings button.

	* Spectral Gate cut off is now shown in dB

	* Frequency shifter can now select the max and minimum frequency range. Can select this using the settings button.
## Version 2.0.0
	* Rewrote plugins using the JUCE framework. https://juce.com/
