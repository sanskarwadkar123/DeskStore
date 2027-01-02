#!/usr/bin/env bash
# Run as a normal user from the Linux Mint VM, not from the Windows host.
set -euo pipefail

build_only=false
case "${1:-}" in
    '') ;;
    --build-only) build_only=true ;;
    *) echo 'Usage: bash docs/install-mint-vm.sh [--build-only]' >&2; exit 2 ;;
esac
if (( $# > 1 )); then
    echo 'Usage: bash docs/install-mint-vm.sh [--build-only]' >&2
    exit 2
fi

if [[ $(uname -s) != Linux || $EUID -eq 0 ]]; then
    echo 'Run this script as a normal user inside the Linux Mint VM.' >&2
    exit 1
fi

if ! grep -Eq '^ID="?linuxmint"?$' /etc/os-release; then
    echo 'This installer is specifically for Linux Mint.' >&2
    exit 1
fi

source_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
for entry in CMakeLists.txt src qml data tests packaging; do
    if [[ ! -e "$source_dir/$entry" ]]; then
        echo "Missing source file or folder: $entry" >&2
        exit 1
    fi
done

echo 'This will install the build dependencies and DeskStore inside this Mint VM.'
sudo -v
sudo apt-get update

candidate=$(apt-cache policy qt6-base-dev | awk '/Candidate:/ {print $2; exit}')
if [[ -z "$candidate" || "$candidate" == '(none)' ]] || ! dpkg --compare-versions "${candidate#*:}" ge 6.5; then
    echo "DeskStore requires Qt 6.5+. Available Qt version: ${candidate:-unknown}" >&2
    exit 1
fi

sudo apt-get install --yes --no-remove \
    build-essential cmake ninja-build dpkg-dev qt6-base-dev qt6-declarative-dev \
    qml6-module-qtquick qml6-module-qtquick-controls \
    qml6-module-qtquick-layouts qml6-module-qtquick-templates \
    qml6-module-qtquick-window qml6-module-qtqml-workerscript \
    qml6-module-qtqml-models pkexec

# Build from a private copy, never from the shared Windows filesystem.
# A fresh directory prevents overwriting the user's existing source tree.
work_dir=$(mktemp -d "$HOME/DeskStore-vm.XXXXXX")
cp -r -- "$source_dir"/{CMakeLists.txt,src,qml,data,tests,docs,packaging} "$work_dir/"
cd "$work_dir"

cmake -S . -B build-linux -G Ninja \
    -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build-linux --parallel 2
ctest --test-dir build-linux --output-on-failure

# Package only after the native build and automated tests passed.
cpack --config build-linux/CPackConfig.cmake -G DEB -B "$work_dir/packages"
shopt -s nullglob
packages=("$work_dir"/packages/deskstore_*.deb)
if (( ${#packages[@]} != 1 )); then
    echo 'Expected exactly one DeskStore Debian package.' >&2
    exit 1
fi
package=${packages[0]}
echo "Installable Debian package: $package"
if $build_only; then
    echo 'Build-only mode: DeskStore has not been installed.'
    exit 0
fi

# Install with APT so dependencies and uninstall are managed by the OS.
# Development updates may keep the same package version. Reinstall the local
# artifact so the GUI and privileged helper are actually replaced together.
sudo apt-get install --yes --no-remove --reinstall "$package"

echo "DeskStore installed. Source and build directory: $work_dir"
echo 'DeskStore is now available from the application menu (System/Settings).'
echo 'Launching unprivileged DeskStore. No desktop environment will be installed automatically.'
exec /usr/bin/DeskStore
