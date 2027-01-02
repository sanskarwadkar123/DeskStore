# DeskStore core MVP (experimental)

The privileged execution path supports APT, Pacman, DNF and Zypper package profiles.
`/etc/os-release` ID and ID_LIKE are resolved by the same code in the GUI and
privileged helper. Ubuntu, Debian, Arch and Fedora are canonical profiles. Normal
Linux Mint and Zorin use Ubuntu, LMDE uses Debian, Manjaro/CachyOS/Omarchy use
Arch, and mutable Fedora derivatives such as Nobara use Fedora. Mutable openSUSE
Leap, Tumbleweed and Slowroll use Zypper (Leap 15 selects Plasma 5 packages).
Package availability
may differ by release or derivative. KDE Plasma, GNOME and XFCE have catalog entries
for each profile. Enterprise Linux and immutable/image-based deployments (including
Silverblue, Kinoite, OSTree-booted systems, Aeon and MicroOS) remain blocked.

## Build and install on a Linux test VM

Requirements: a supported Linux system with the native package manager, an existing
graphical session and Polkit authentication agent, C++20 compiler, Qt 6.5 or newer
(Core, GUI, QML, Quick, Quick Controls 2, and Test), CMake, and Ninja. Use a native
Linux build directory (do not copy the Windows build cache).

```sh
cmake -S . -B build-linux -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build-linux
ctest --test-dir build-linux --output-on-failure
```

On a disposable non-APT test VM, after reviewing the build and installing the
distribution's Qt6 development/runtime and Polkit packages, a native prefix
install is possible with `sudo cmake --install build-linux`. Run the application
as a normal user. This source install is not a native RPM or Arch package.

### Linux Mint installable package

Run the following from the extracted or cloned source directory on Mint:

```sh
bash docs/install-mint-vm.sh --build-only
```

The script installs build dependencies, compiles and tests DeskStore, then prints
the absolute path of the generated `deskstore_*.deb` package. Open this package
with Mint's graphical package installer, or install it with
`sudo apt install /absolute/path/to/deskstore_....deb`.
Running the script without `--build-only` builds, installs and launches the app.
The package adds a DeskStore application-menu entry and can be removed with
`sudo apt remove deskstore`. Removing DeskStore itself does not remove desktop
environments or their package ownership records.

For manual builds, run `cpack --config build-linux/CPackConfig.cmake -G DEB`
after the preceding build and tests on an APT-based host. CPack creates a native
package with inferred shared-library dependencies and explicit QML dependencies.
It is built for the host distribution/architecture, not a universal Linux binary.

After reviewing the source, only inside a disposable test VM, install the package
as administrator. The fixed helper location is
`/usr/libexec/deskstore-helper`, which must be root-owned and not writable by group
or other users. Then launch `DeskStore` **as a normal user**, not as root. If Polkit
or the helper is unavailable, the application stays in preview mode.

## Test workflow

The Install button on Explore or Details opens the package plan and requires
confirmation and Polkit authorization before executing. Apply opens a session
selector on Explore, Details and Installed only when all catalog packages are
installed and a matching usable login session is detected. The Sessions page
continues to list existing sessions. On LightDM only, a unique
installed X11 session can be selected for the current user's next login via
AccountsService. DeskStore verifies the stored XSession preference, never runs
the session's Exec command, and never logs out or terminates the current desktop.
Other display managers and Wayland sessions require manual selection at login.
This Apply implementation remains experimental until tested in a Mint VM.

1. Take a VM snapshot. Use another already-functional desktop session.
2. Select a catalog desktop and inspect the requested packages.
3. Confirm install, authorize via Polkit, and observe the real package output.
4. Confirm the installed state, log out, and choose the new session at the login screen.
5. Log back into the original session. Confirm removal and verify the remaining sessions.
6. Verify authorization dismissal, installation failure, duplicate operation rejection,
   pre-existing package protection, active desktop removal protection, and error output.

## Scope and safety limitations

- The helper accepts only a fixed install/remove verb and catalog ID. It generates
  its own allowlisted package request, never a command from the GUI.
- Root-owned records under `/var/lib/deskstore` track newly installed explicit
  targets and, on Arch, resolved group members. Removal never recursively purges
  dependencies and refuses unrecorded packages. Package managers enforce dependency
  checks; a refused removal is safer than automatically removing other software.
  The helper creates its state directory with private permissions, checks the
  owner and ancestors, and reports the exact unsafe path or filesystem error.
  It can recreate an empty root-owned group-writable directory left by older
  builds; non-empty unsafe directories require administrator inspection.
- The install request includes desktop/session core packages in addition to common
  meta packages so that removing newly managed targets is more useful than removing
  a meta package alone. Dependencies, configuration, and pre-existing packages
  are intentionally retained. The system may still show a session if part of the
  desktop was installed separately or depended upon by other packages.
- Arch uses noninteractive Pacman transactions; APT installation refuses package
  removals, and Debian/Ubuntu removal uses exact-target dpkg removal without force
  or autoremove. Fedora installation uses DNF without allowerasing and with obsoletes
  disabled; RPM removal is exact-target without dependency overrides. Keep the
  system's repositories and package database in a healthy state.
  openSUSE uses Zypper without forced resolution or vendor/name/architecture
  changes and exact-target RPM removal. The helper rechecks installed packages
  after every successful transaction; Zypper reboot/restart statuses are accepted
  only after that verification. Real openSUSE transactions still need VM testing.
- The helper refuses to remove a desktop when corresponding running processes are
  detected. This is a conservative guard, not a complete desktop/session audit.
- Do not force-close the application or interrupt the system while a transaction runs.
  Real transaction cancellation is deliberately not offered. Authorization dialogs
  may be dismissed before the helper starts.
- This is an experimental MVP, not a production-reviewed Linux installer. Live
  package installation/removal and distro-specific behavior require VM testing.
