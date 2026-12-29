#!/usr/bin/env bash
# Run as a normal user from the Linux Mint VM, not from the Windows host.
set -euo pipefail

if [[ $(uname -s) != Linux || $EUID -eq 0 ]]; then
    echo 'Run this script as a normal user inside the Linux Mint VM.' >&2
    exit 1
fi

if ! grep -Eq '^ID="?linuxmint"?$' /etc/os-release; then
    echo 'This installer is specifically for Linux Mint.' >&2
    exit 1
fi

source_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
for entry in CMakeLists.txt src qml data tests; do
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
    build-essential cmake ninja-build qt6-base-dev qt6-declarative-dev \
    qml6-module-qtquick qml6-module-qtquick-controls \
    qml6-module-qtquick-layouts qml6-module-qtquick-templates \
    qml6-module-qtquick-window qml6-module-qtqml-workerscript \
    qml6-module-qtqml-models pkexec

# Build from a private copy, never from the shared Windows filesystem.
# A fresh directory prevents overwriting the user's existing source tree.
work_dir=$(mktemp -d "$HOME/DeskStore-vm.XXXXXX")
cp -r -- "$source_dir"/{CMakeLists.txt,src,qml,data,tests,docs} "$work_dir/"
cd "$work_dir"

cmake -S . -B build-linux -G Ninja \
    -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build-linux --parallel 2
ctest --test-dir build-linux --output-on-failure

# Do not install if the native build or automated tests failed.
sudo cmake --install build-linux

echo "DeskStore installed. Source and build directory: $work_dir"
echo 'Launching unprivileged DeskStore. No desktop environment will be installed automatically.'
exec /usr/bin/DeskStore
