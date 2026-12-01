Name:           mcontrolcenter
# The official package (teackot/msi COPR) has no epoch, so its updates can't replace this build
Epoch:          1
Version:        0.5.3
Release:        1%{?dist}
Summary:        Application for changing the settings of MSI laptops
License:        GPL-3.0-or-later
URL:            https://github.com/BezShkvark0/MControlCenter-personal-tweeks
# Made from the git checkout by scripts/build_rpm.sh
Source0:        %{name}-%{version}.tar.gz

BuildRequires:  cmake >= 3.25
BuildRequires:  gcc-c++
BuildRequires:  cmake(Qt6Widgets) >= 6.4
BuildRequires:  cmake(Qt6DBus)
BuildRequires:  cmake(Qt6LinguistTools)
BuildRequires:  desktop-file-utils
BuildRequires:  libappstream-glib

Requires:       dbus-common
Requires:       hicolor-icon-theme
# The helper loads ec_sys with modprobe
Requires:       kmod

%description
MControlCenter changes the settings of MSI laptops: performance mode, battery
charge limit, fan curves, Cooler Boost, keyboard backlight and more. It uses
the msi-ec driver, or the embedded controller directly through ec_sys.

This build also turns Cooler Boost on by itself when the average CPU or GPU
temperature gets above a chosen value (90 °C by default), optionally only while
the CPU or GPU is busy, and off again once both have cooled down by 10 °C and
the load is over.

%prep
%autosetup

%build
%cmake
%cmake_build

%install
install -Dpm 0755 %{__cmake_builddir}/mcontrolcenter %{buildroot}%{_bindir}/mcontrolcenter
install -Dpm 0755 %{__cmake_builddir}/helper/mcontrolcenter-helper %{buildroot}%{_libexecdir}/mcontrolcenter-helper
install -Dpm 0644 src/helper/mcontrolcenter-helper.conf %{buildroot}%{_datadir}/dbus-1/system.d/mcontrolcenter-helper.conf
install -Dpm 0644 src/helper/mcontrolcenter.helper.service %{buildroot}%{_datadir}/dbus-1/system-services/mcontrolcenter.helper.service
install -Dpm 0644 resources/mcontrolcenter.desktop %{buildroot}%{_datadir}/applications/mcontrolcenter.desktop
install -Dpm 0644 resources/mcontrolcenter.svg %{buildroot}%{_datadir}/icons/hicolor/scalable/apps/mcontrolcenter.svg
install -Dpm 0644 resources/mcontrolcenter.appdata.xml %{buildroot}%{_metainfodir}/mcontrolcenter.appdata.xml

%check
desktop-file-validate %{buildroot}%{_datadir}/applications/mcontrolcenter.desktop
appstream-util validate-relax --nonet %{buildroot}%{_metainfodir}/mcontrolcenter.appdata.xml

%files
%license LICENSE
%doc README.md
%{_bindir}/mcontrolcenter
%{_libexecdir}/mcontrolcenter-helper
%{_datadir}/dbus-1/system.d/mcontrolcenter-helper.conf
%{_datadir}/dbus-1/system-services/mcontrolcenter.helper.service
%{_datadir}/applications/mcontrolcenter.desktop
%{_datadir}/icons/hicolor/scalable/apps/mcontrolcenter.svg
%{_metainfodir}/mcontrolcenter.appdata.xml

%changelog
* Mon Nov 30 2026 Cursor Agent <cursoragent@cursor.com> - 1:0.5.3-1
- Auto Cooler Boost: average the temperatures, use the average of the Intel CPU cores
- Auto Cooler Boost: optional CPU and GPU usage conditions
- Taller window for the new settings, wrap long tooltips

* Sat Nov 28 2026 Cursor Agent <cursoragent@cursor.com> - 1:0.5.2-1
- Turn Cooler Boost on automatically when the CPU or GPU gets too hot
- Ignore EC data that was read before a later write
- Fix the build of the translations
- Show Cooler Boost changes when only msi-ec is loaded
- Make Quit work while the window is open with Qt 6.5+
