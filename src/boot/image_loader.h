#ifndef ANIMABOOT_BOOT_IMAGE_LOADER_H
#define ANIMABOOT_BOOT_IMAGE_LOADER_H

#include <efi.h>

EFI_STATUS image_loader_load(const CHAR16 *path, EFI_HANDLE *child);
EFI_STATUS image_loader_start(const CHAR16 *path);

#endif
