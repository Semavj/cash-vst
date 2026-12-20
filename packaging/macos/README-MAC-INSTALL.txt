Cash VST Suite — macOS Universal installer
==========================================

This test build is a universal (Apple Silicon + Intel) package for macOS 11 or later.
It is ad-hoc signed for local testing and is not notarized.

Install
-------
1. Double-click Cash-VST-Suite-macOS-Universal.pkg and follow the installer.
2. The package installs:
   - VST3 plugins to /Library/Audio/Plug-Ins/VST3
   - Audio Unit plugins to /Library/Audio/Plug-Ins/Components
   - Standalone apps to /Applications/Cash Audio
3. Restart the host, or rescan plugins, after installing.

If macOS blocks the unsigned test build
--------------------------------------
Gatekeeper may quarantine a downloaded package or plugin. Clear the quarantine
flag, then open the installer again:

  sudo xattr -cr Cash-VST-Suite-macOS-Universal.pkg

If a plugin or app is still blocked after install:

  sudo xattr -cr /Library/Audio/Plug-Ins/VST3
  sudo xattr -cr /Library/Audio/Plug-Ins/Components
  sudo xattr -cr "/Applications/Cash Audio"

You can also Control-click the .pkg and choose Open.

Raw bundles
-----------
The zip also contains a Plugins folder with the .vst3 and .component bundles.
Copy those into the same system folders if you prefer a manual install.

Pro Tools on Mac
----------------
Pro Tools loads AAX plugins. Native AAX builds need Avid's private AAX SDK, which
is not included in this package. To use these VST3 or AU plugins inside Pro Tools
on a Mac, host them in an AAX wrapper such as:

  - Blue Cat's PatchWork
  - DDMF Metaplugin
  - Kushview Element

Insert the wrapper as an AAX plugin on the track, then load the Cash VST3 or AU
plugin inside the wrapper.
