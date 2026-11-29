# Changelog

All notable changes to this project will be documented in this file.

## [0.5.2] 2026-11-28
- Added Auto Cooler Boost, which turns Cooler Boost on by itself when the laptop gets hot
  - It turns on when the CPU or GPU temperature goes above a threshold: 90 °C by default, adjustable from 50 to 99 °C
  - It turns off again once both temperatures are 10 °C below the threshold, but only if the app turned it on
  - It works while the app is running, including when it's minimized to the tray (the app checks every 2 seconds). Add MControlCenter to autostart to keep it working
  - The option is on the Fan control tab ("Auto Cooler Boost above"). It's on by default, and both settings are saved
  - Unchecking the option, or quitting the app, also turns off a Cooler Boost that the app turned on
  - If you turn Cooler Boost off by hand while it's still hot, the app turns it back on at the next check. Uncheck the option to keep it off
  - The option's text isn't translated yet
- Added an RPM package for Fedora and Nobara: `packaging/mcontrolcenter.spec`, built with `scripts/build_rpm.sh` (see "RPM package (Fedora, Nobara)" in the README)
  - It installs over the generic installer's files and over the official package from the teackot/msi COPR, with no need to uninstall first
  - Updates from the COPR don't replace it (the package has epoch 1)
- Fixed building from source, which stopped with `No rule to make target 'src/i18n/MControlCenter_zh_CN.qm'` after the build cleanups (https://github.com/MControlSuite/MControlCenter/pull/331)
- Fixed the Finnish, Portuguese (Brazilian and European) and Chinese translations not loading
- Fixed "Quit" in the tray menu only hiding the window while it's open, with Qt 6.5 and newer
- Fixed the Cooler Boost checkbox on the Overview tab and the "Cooler Boost" item in the tray menu getting out of sync when only the msi-ec driver is available (for example with Secure Boot on)
- Fixed a background read of the embedded controller (through `ec_sys` or `acpi_ec`) bringing back the old value of a setting that was changed while the read was running. During testing, this made Auto Cooler Boost leave Cooler Boost on after a short temperature spike

## [0.4.1] 2023-08-09
- Fixed UI lags when resizing the window (issue https://github.com/dmitry-s93/MControlCenter/issues/97)
- Updated Norwegian Bokmål (Thanks [msigurdsen](https://github.com/msigurdsen))
- Added support for German language (Thanks [EchterAlsFake](https://github.com/EchterAlsFake))
- Added support for Hungarian language (Thanks [BiRo96](https://github.com/BiRo96))

## [0.4.0] 2023-03-06
- Added fan control support
- Updated Norwegian Bokmål (Thanks [msigurdsen](https://github.com/msigurdsen))
- Updated Spanish translation (Thanks [rottenpants466](https://www.github.com/rottenpants466))
- Updated Italian translation (Thanks [rottenpants466](https://www.github.com/rottenpants466))
- Updated Portuguese translation (Thanks [rottenpants466](https://www.github.com/rottenpants466))

## [0.3.2] 2022-11-28
- Added fan mode display
- Added description on mode tab
- Added "Cooler Boost" item to tray menu
- Added support for [acpi_ec](https://github.com/musikid/acpi_ec) kernel module
- Added support for Italian language (Thanks [marraviglioso](https://github.com/marraviglioso))
- Added support for Portuguese (Brazilian) language (Thanks [rottenpants466](https://www.github.com/rottenpants466))
- Updated Spanish translation (Thanks [rottenpants466](https://www.github.com/rottenpants466))
- Updated Portuguese translation (Thanks [rottenpants466](https://www.github.com/rottenpants466))
- Fixed display of the window when clicking the tray icon if the application was minimized

## [0.3.1] 2022-11-04
- Added support for Norwegian Bokmål (Thanks [msigurdsen](https://github.com/msigurdsen))
- Added support for Turkish language (Thanks [emrgncr](https://github.com/emrgncr))
- Corrected display of the current battery level
- Fixed fan 1 speed display for some devices
- Fixed "FN <-> Super" for some devices (Issue https://github.com/dmitry-s93/MControlCenter/issues/53)

## [0.3.0] 2022-10-28
- Added support for Spanish language (Thanks [ssergio-ll](https://www.github.com/ssergio-ll))
- Ability to set the battery charge limit from 30% to 100% in steps of 1
- Prevent launching more than one instance
- Added application icon to system tray
- Added saving and restoring settings
- Some optimizations
- Fixed turning on/off webcam

## [0.2.0] 2022-10-16
- Added mode change (High Performance, Balanced, Silent, Super Battery)
- Added support for Portuguese language (Thanks [rottenpants466](https://www.github.com/rottenpants466))
- Run helper as D-BUS service
- Some optimizations
- Fixed typos

## [0.1.2] 2022-10-02

- GUI improvements
- Some optimizations
- Added link to bug tracker
- Added "Fully charged" battery status
- Added "Fully charged (Discharging)" battery status

## [0.1.1] 2022-09-21

- Added charging status display
- Added localization support
- Added support for Russian language
- Some optimizations

## [0.1.0 alpha] 2022-09-12

- First release
