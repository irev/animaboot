#!/bin/bash
#
# Boot AnimaBoot in QEMU from a throwaway ESP image.
#
# The image contains fake loaders (copies of animaboot.efi) for Ubuntu and
# Fedora, which are listed in fixtures/animaboot.conf 
# which AnimaBoot finds on its own through autodetect.
#
# Usage: tests/qemu/run.sh [--no-kvm] [--secure-boot] [--dual] [--theme <name>] [--default <os>]
#
#   --theme        Theme to show, e.g. cinema (default: the one in the fixture)
#   --default      Entry selected at start: ubuntu, fedora a title or an index
#   --dual         Add a second disk with its own ESP holding only Windows
#                  (\EFI\Microsoft\Boot\bootmgfw.efi), to prove AnimaBoot
#                  autodetects loaders across every ESP, not just its own
#   --screenshot <file>  Boot headless, save a PNG of the menu to <file> and
#                  exit (SHOT_DELAY seconds after start, default 8); for
#                  automated checks instead of an interactive window
#   --secure-boot  Boot like a real PC with Secure Boot on: Microsoft keys,
#                  the distribution's shim, AnimaBoot signed with a throwaway
#                  key that is already enrolled in MOK

set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
TEST_DIR="$ROOT/tests/qemu"
WORK_DIR="$ROOT/build/qemu"
IMAGE="$WORK_DIR/esp.img"
WIN_IMAGE="$WORK_DIR/esp-windows.img"
VARS="$WORK_DIR/vars.fd"
OVMF_DIR="${OVMF_DIR:-/usr/share/OVMF}"
ESP_DIR="::/EFI/animaboot"
CONFIG="$WORK_DIR/animaboot.conf"
THEMES="accordion minimal glass-sidebar editorial editorial-dark cinema honeycomb constellation picker-wheel dial hud departures gallery pulse cyber console cyberpunk-hud"

export MTOOLS_SKIP_CHECK=1

ACCEL=(-enable-kvm -cpu host)
THEME=""
DEFAULT=""
SECURE_BOOT=0
DUAL=0
SHOT=""
SHOT_DELAY="${SHOT_DELAY:-8}"
# When >0, keep grabbing frames until the PNG reaches this size (the menu has
# drawn) or SHOT_TIMEOUT passes, instead of trusting a single fixed delay.
SHOT_MIN_BYTES="${SHOT_MIN_BYTES:-0}"
SHOT_TIMEOUT="${SHOT_TIMEOUT:-600}"
KEY_DIR="$WORK_DIR/keys"
SHIM_LOCK_GUID=605dab50-e046-4300-abb6-3dd810dd8b23

usage() {
    sed -n '9,21p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'
    exit "${1:-0}"
}

while [ "$#" -gt 0 ]; do
    case "$1" in
        --no-kvm) ACCEL=() ;;
        --secure-boot) SECURE_BOOT=1 ;;
        --dual) DUAL=1 ;;
        --screenshot)
            SHOT="${2:-}"
            shift
            ;;
        --theme)
            THEME="${2:-}"
            shift
            ;;
        --default)
            DEFAULT="${2:-}"
            shift
            ;;
        -h|--help) usage 0 ;;
        *) usage 1 ;;
    esac
    shift
done

if [ -n "$THEME" ] && [[ " $THEMES " != *" $THEME "* ]]; then
    echo "Unknown theme '$THEME'. Available: $THEMES" >&2
    exit 1
fi

require() {
    if ! command -v "$1" >/dev/null; then
        echo "Missing '$1'. Install it with: sudo apt install $2" >&2
        exit 1
    fi
}

build() {
    make -C "$ROOT"

    if [ ! -d "$ROOT/assets/fonts" ]; then
        "$ROOT/scripts/make-assets.sh"
    fi
}

create_image() {
    mkdir -p "$WORK_DIR"
    rm -f "$IMAGE"

    dd if=/dev/zero of="$IMAGE" bs=1M count=64 status=none
    mkfs.vfat -F 32 "$IMAGE" >/dev/null

    mmd -i "$IMAGE" ::/EFI ::/EFI/BOOT ::/EFI/ubuntu ::/EFI/fedora "$ESP_DIR"
}

write_config() {
    cp "$TEST_DIR/fixtures/animaboot.conf" "$CONFIG"

    if [ -n "$THEME" ]; then
        sed -i "s/^theme .*/theme $THEME/" "$CONFIG"
    fi

    if [ -n "$DEFAULT" ]; then
        sed -i "s/^default .*/default $DEFAULT/" "$CONFIG"
    fi

    grep -E '^(theme|default) ' "$CONFIG"
}

# find_file <candidate...>: the first one that exists (the ESP may need root).
find_file() {
    local file

    for file in "$@"; do
        if [ -f "$file" ] || sudo test -f "$file" 2>/dev/null; then
            echo "$file"
            return 0
        fi
    done

    return 1
}

read_file() {
    if [ -r "$1" ]; then
        cat "$1"
    else
        sudo cat "$1"
    fi
}

prepare_secure_boot() {
    local shim
    local manager

    shim=${SHIM:-$(find_file /usr/lib/shim/shimx64.efi.signed.latest /usr/lib/shim/shimx64.efi.signed \
        /boot/efi/EFI/*/shimx64.efi /efi/EFI/*/shimx64.efi)} \
        || { echo "No signed shim found. Install shim-signed (Ubuntu, Debian) or shim-x64 (Fedora), or pass SHIM=<file>" >&2; exit 1; }
    manager=${MOK_MANAGER:-$(find_file /usr/lib/shim/mmx64.efi.signed /usr/lib/shim/mmx64.efi \
        "$(dirname "$shim")/mmx64.efi")} \
        || { echo "No MokManager (mmx64.efi) found next to $shim, pass MOK_MANAGER=<file>" >&2; exit 1; }

    mkdir -p "$KEY_DIR"
    if [ ! -f "$KEY_DIR/test.key" ]; then
        openssl req -new -x509 -newkey rsa:2048 -nodes -sha256 -days 3650 -subj "/CN=AnimaBoot QEMU test/" \
            -keyout "$KEY_DIR/test.key" -out "$KEY_DIR/test.crt" 2>/dev/null
    fi

    sbsign --key "$KEY_DIR/test.key" --cert "$KEY_DIR/test.crt" \
        --output "$WORK_DIR/animaboot.signed.efi" "$ROOT/build/animaboot.efi" 2>/dev/null
    read_file "$shim" > "$WORK_DIR/shimx64.efi"
    read_file "$manager" > "$WORK_DIR/mmx64.efi"
}

copy_boot_files() {
    local efi=$1

    if [ "$SECURE_BOOT" = 1 ]; then
        mcopy -i "$IMAGE" "$WORK_DIR/shimx64.efi" ::/EFI/BOOT/BOOTX64.EFI
        mcopy -i "$IMAGE" "$WORK_DIR/mmx64.efi" ::/EFI/BOOT/mmx64.efi
        mcopy -i "$IMAGE" "$efi" ::/EFI/BOOT/grubx64.efi
    else
        mcopy -i "$IMAGE" "$efi" ::/EFI/BOOT/BOOTX64.EFI
    fi
}

copy_files() {
    local efi="$ROOT/build/animaboot.efi"
    local folder

    if [ "$SECURE_BOOT" = 1 ]; then
        efi="$WORK_DIR/animaboot.signed.efi"
    fi

    copy_boot_files "$efi"
    mcopy -i "$IMAGE" "$efi" ::/EFI/ubuntu/shimx64.efi
    mcopy -i "$IMAGE" "$efi" ::/EFI/fedora/shimx64.efi
    # mcopy -i "$IMAGE" "$efi" ::/EFI/debian/grubx64.efi
    # mcopy -i "$IMAGE" "$efi" ::/EFI/Microsoft/Boot/bootmgfw.efi

    mcopy -i "$IMAGE" "$CONFIG" "$ESP_DIR/"
    mcopy -i "$IMAGE" "$TEST_DIR/fixtures/ubuntu.kernels" "$ESP_DIR/"

    for folder in fonts logos backgrounds; do
        mcopy -s -i "$IMAGE" "$ROOT/assets/$folder" "$ESP_DIR/"
    done
}

# A second disk whose ESP holds only Windows. It is deliberately NOT on the
# primary ESP, so it is found only if autodetect scans every ESP.
create_windows_image() {
    local efi="$ROOT/build/animaboot.efi"

    if [ "$SECURE_BOOT" = 1 ]; then
        efi="$WORK_DIR/animaboot.signed.efi"
    fi

    rm -f "$WIN_IMAGE"
    dd if=/dev/zero of="$WIN_IMAGE" bs=1M count=48 status=none
    mkfs.vfat -F 32 "$WIN_IMAGE" >/dev/null

    mmd -i "$WIN_IMAGE" ::/EFI ::/EFI/Microsoft ::/EFI/Microsoft/Boot
    mcopy -i "$WIN_IMAGE" "$efi" ::/EFI/Microsoft/Boot/bootmgfw.efi
}

run_qemu() {
    local code="$OVMF_DIR/OVMF_CODE_4M.fd"
    local machine=q35
    local secure=()
    local disks=()

    cp "$OVMF_DIR/OVMF_VARS_4M.fd" "$VARS"

    if [ "$SECURE_BOOT" = 1 ]; then
        code="$OVMF_DIR/OVMF_CODE_4M.secboot.fd"
        machine=q35,smm=on
        # shellcheck disable=SC2054
        secure=(-global driver=cfi.pflash01,property=secure,value=on)
        virt-fw-vars -i "$OVMF_DIR/OVMF_VARS_4M.ms.fd" -o "$VARS" \
            --add-mok "$SHIM_LOCK_GUID" "$KEY_DIR/test.crt" >/dev/null
    fi

    # bootindex pins the order: AnimaBoot's disk boots first. Without it the
    # firmware may boot the second disk's \EFI\Microsoft\Boot\bootmgfw.efi
    # (only present with --dual) instead of AnimaBoot, which then never draws.
    # Each disk needs its own AHCI port (one unit per bus on q35).
    disks=(-device ahci,id=ahci
           -drive if=none,id=esp0,format=raw,file="$IMAGE"
           -device ide-hd,drive=esp0,bus=ahci.0,bootindex=1)
    if [ "$DUAL" = 1 ]; then
        disks+=(-drive if=none,id=esp1,format=raw,file="$WIN_IMAGE"
                -device ide-hd,drive=esp1,bus=ahci.1,bootindex=2)
    fi

    # Headless: boot, grab one frame of the rendered menu, quit. No window.
    if [ -n "$SHOT" ]; then
        local qmp="$WORK_DIR/qmp.sock"

        rm -f "$qmp"
        qemu-system-x86_64 "${ACCEL[@]}" \
            -machine "$machine" \
            "${secure[@]}" \
            -m 1024 \
            -drive if=pflash,format=raw,readonly=on,file="$code" \
            -drive if=pflash,format=raw,file="$VARS" \
            "${disks[@]}" \
            -net none \
            -display none \
            -qmp "unix:$qmp,server,nowait" &
        local pid=$!
        local shot_status=0

        python3 "$TEST_DIR/screendump.py" "$qmp" "$SHOT" "$SHOT_DELAY" \
            "$SHOT_MIN_BYTES" "$SHOT_TIMEOUT" || shot_status=$?

        kill "$pid" 2>/dev/null || true
        wait "$pid" 2>/dev/null || true
        return "$shot_status"
    fi

    qemu-system-x86_64 "${ACCEL[@]}" \
        -machine "$machine" \
        "${secure[@]}" \
        -m 1024 \
        -drive if=pflash,format=raw,readonly=on,file="$code" \
        -drive if=pflash,format=raw,file="$VARS" \
        "${disks[@]}" \
        -net none \
        ${QEMU_DISPLAY:--display gtk}
}

require qemu-system-x86_64 qemu-system-x86
require mcopy mtools
require mkfs.vfat dosfstools

build

if [ "$SECURE_BOOT" = 1 ]; then
    require sbsign sbsigntool
    require openssl openssl
    require virt-fw-vars python3-virt-firmware
    prepare_secure_boot
fi

create_image
write_config
copy_files
if [ "$DUAL" = 1 ]; then
    create_windows_image
fi
run_qemu