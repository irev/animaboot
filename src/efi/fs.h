#ifndef ANIMABOOT_EFI_FS_H
#define ANIMABOOT_EFI_FS_H

#include <efi.h>
#include <efilib.h>

#define FS_BASE_DIR L"\\EFI\\animaboot\\"
#define FS_PATH_MAX 300

typedef void (*FsProgressCallback)(void);

EFI_STATUS fs_init(EFI_HANDLE device);

void fs_make_path(CHAR16 *output, int capacity, const char *name);
int fs_exists(const CHAR16 *path);

typedef int (*FsDirectoryCallback)(const CHAR16 *name, int is_directory, void *context);

void *fs_read(const char *name, UINTN *size);
void *fs_read_path(const CHAR16 *path, UINTN *size);
int fs_size(const char *name, UINTN *size);
int fs_read_into(const char *name, UINT8 *buffer, UINTN size, FsProgressCallback progress);
int fs_write(const char *name, const char *data);
int fs_write_data(const char *name, const void *data, UINTN size);
int fs_make_directory(const char *name);

void fs_list_directory(const CHAR16 *path, FsDirectoryCallback callback, void *context);

/*
 * Multi-volume support. All functions above act on the volume animaboot.efi
 * was loaded from (its own ESP); the ones below reach any FAT volume by its
 * device handle, so loaders on a second ESP (e.g. Windows on another disk)
 * can be detected and booted. A `device` of NULL means the own volume.
 */
typedef void (*FsVolumeCallback)(EFI_HANDLE device, void *context);

/* Opens every Simple File System volume except the own one and reports its
 * device handle, so later fs_*_on calls and FileDevicePath can reach it. */
void fs_enumerate_volumes(FsVolumeCallback callback, void *context);

int fs_exists_on(EFI_HANDLE device, const CHAR16 *path);
void *fs_read_path_on(EFI_HANDLE device, const CHAR16 *path, UINTN *size);
void fs_list_directory_on(EFI_HANDLE device, const CHAR16 *path, FsDirectoryCallback callback,
                          void *context);

#endif