# Install the refresh trigger wherever this distribution runs kernel hooks.
# Sourced by setup.sh.

install_triggers() {
    local trigger="$HOOK_DIR/triggers/animaboot-refresh"

    if [ "$BOOTLOADER" = grub ]; then
        install_file 755 "$HOOK_DIR/grub/01_animaboot" "$ROOT/etc/grub.d/01_animaboot"
    fi

    if [ "$INITRAMFS_TOOL" = initramfs-tools ]; then
        install_file 755 "$trigger" "$ROOT/etc/initramfs/post-update.d/zz-animaboot"
    fi

    if [ "$INITRAMFS_TOOL" = mkinitcpio ]; then
        install_file 755 "$trigger" "$ROOT/etc/initcpio/post/animaboot"
    fi

    if has_command kernel-install; then
        install_file 755 "$trigger" "$ROOT/etc/kernel/install.d/99-animaboot.install"
    fi

    if [ -d "$ROOT/etc/kernel/postinst.d" ]; then
        install_file 755 "$trigger" "$ROOT/etc/kernel/postinst.d/zzz-animaboot"
        install_file 755 "$trigger" "$ROOT/etc/kernel/postrm.d/zzz-animaboot"
    fi

    if [ -d "$ROOT/etc/kernel.d/post-install" ]; then
        install_file 755 "$trigger" "$ROOT/etc/kernel.d/post-install/99-animaboot"
    fi

    install_shim_triggers
}

# Copy a shim update next to AnimaBoot right away; on other package managers
# animaboot-sign does it at the next start.
install_shim_triggers() {
    if [ "$SIGN_MODE" != mok ]; then
        return 0
    fi

    if [ -d "$ROOT/etc/apt/apt.conf.d" ]; then
        install_file 644 "$HOOK_DIR/apt/99animaboot" "$ROOT/etc/apt/apt.conf.d/99animaboot"
    fi

    if has_command pacman; then
        install_file 644 "$HOOK_DIR/pacman/animaboot-shim.hook" "$ROOT/etc/pacman.d/hooks/animaboot-shim.hook"
    fi
}

install_clear_service() {
    if [ ! -d "$ROOT/run/systemd/system" ] || ! has_command systemctl; then
        log "no systemd: the one-time kernel choice is reset by AnimaBoot itself"
        return 0
    fi

    install_file 644 "$HOOK_DIR/systemd/animaboot-clear.service" \
        "$ROOT/etc/systemd/system/animaboot-clear.service"
    install_file 644 "$HOOK_DIR/systemd/animaboot-shutdown-splash.service" \
        "$ROOT/etc/systemd/system/animaboot-shutdown-splash.service"

    run systemctl daemon-reload
    run systemctl enable animaboot-clear.service animaboot-shutdown-splash.service
}
