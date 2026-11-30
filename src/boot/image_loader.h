#ifndef ANIMABOOT_BOOT_IMAGE_LOADER_H
#define ANIMABOOT_BOOT_IMAGE_LOADER_H

#include <efi.h>

/* `device` is the volume the loader lives on; NULL means the own ESP. */
EFI_STATUS image_loader_load(const CHAR16 *path, EFI_HANDLE device, EFI_HANDLE *child);
EFI_STATUS image_loader_start(const CHAR16 *path, EFI_HANDLE device);

#endif
