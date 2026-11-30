/*
 * Multi-volume dispatch in fs.c: fs_enumerate_volumes must register every
 * Simple File System volume except the own one, and the fs_*_on functions must
 * then reach a loader by the device handle it lives on. This is what lets
 * autodetect find and boot Windows on a second ESP.
 */

#include <stdlib.h>
#include <string.h>

#include "efi/fs.h"
#include "support/efi_mock.h"
#include "support/test.h"

EFI_GUID gEfiFileInfoGuid;

/* Two mocked volumes, each with one known file. */
#define DEVICE_SELF ((EFI_HANDLE)0x1000)
#define DEVICE_OTHER ((EFI_HANDLE)0x2000)

static const CHAR16 *self_file = L"\\EFI\\animaboot\\animaboot.conf";
static const CHAR16 *other_file = L"\\EFI\\Microsoft\\Boot\\bootmgfw.efi";
static const char other_content[] = "MZ-bootmgfw";

static struct _EFI_FILE_HANDLE self_root, other_root;
static struct _EFI_FILE_HANDLE self_fh, other_fh;
static EFI_SIMPLE_FILE_SYSTEM_PROTOCOL self_fs, other_fs;

static int utf16_equals(const CHAR16 *a, const CHAR16 *b)
{
    while (*a != 0 && *b != 0) {
        if (*a != *b) {
            return 0;
        }
        a++;
        b++;
    }
    return *a == *b;
}

/* Each root only knows its own one file. */
static EFI_STATUS EFIAPI open_self(struct _EFI_FILE_HANDLE *self, struct _EFI_FILE_HANDLE **opened,
                                   CHAR16 *name, UINT64 mode, UINT64 attributes)
{
    if (!utf16_equals(name, self_file)) {
        return EFI_NOT_FOUND;
    }
    *opened = &self_fh;
    return EFI_SUCCESS;
}

static EFI_STATUS EFIAPI open_other(struct _EFI_FILE_HANDLE *self, struct _EFI_FILE_HANDLE **opened,
                                    CHAR16 *name, UINT64 mode, UINT64 attributes)
{
    if (!utf16_equals(name, other_file)) {
        return EFI_NOT_FOUND;
    }
    *opened = &other_fh;
    return EFI_SUCCESS;
}

static EFI_STATUS EFIAPI file_close(struct _EFI_FILE_HANDLE *self)
{
    return EFI_SUCCESS;
}

static int other_read_done;

static EFI_STATUS EFIAPI other_file_read(struct _EFI_FILE_HANDLE *self, UINTN *size, VOID *buffer)
{
    if (other_read_done) {
        *size = 0;
        return EFI_SUCCESS;
    }
    memcpy(buffer, other_content, sizeof(other_content) - 1);
    *size = sizeof(other_content) - 1;
    other_read_done = 1;
    return EFI_SUCCESS;
}

static EFI_STATUS EFIAPI volume_open_self(struct _EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *self,
                                          struct _EFI_FILE_HANDLE **root)
{
    *root = &self_root;
    return EFI_SUCCESS;
}

static EFI_STATUS EFIAPI volume_open_other(struct _EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *self,
                                           struct _EFI_FILE_HANDLE **root)
{
    *root = &other_root;
    return EFI_SUCCESS;
}

static EFI_STATUS EFIAPI mock_locate_handle_buffer(EFI_LOCATE_SEARCH_TYPE type, EFI_GUID *protocol,
                                                   VOID *key, UINTN *count, EFI_HANDLE **buffer)
{
    EFI_HANDLE *handles = malloc(sizeof(EFI_HANDLE) * 2);

    handles[0] = DEVICE_SELF;
    handles[1] = DEVICE_OTHER;
    *count = 2;
    *buffer = handles;
    return EFI_SUCCESS;
}

static EFI_STATUS EFIAPI mock_handle_protocol(EFI_HANDLE handle, EFI_GUID *protocol,
                                              VOID **interface)
{
    if (handle == DEVICE_SELF) {
        *interface = &self_fs;
    } else if (handle == DEVICE_OTHER) {
        *interface = &other_fs;
    } else {
        return EFI_UNSUPPORTED;
    }
    return EFI_SUCCESS;
}

EFI_FILE_HANDLE LibOpenRoot(EFI_HANDLE device)
{
    return device == DEVICE_SELF ? &self_root : NULL;
}

EFI_FILE_INFO *LibFileInfo(EFI_FILE_HANDLE handle)
{
    EFI_FILE_INFO *info = calloc(1, SIZE_OF_EFI_FILE_INFO + 64);

    info->Size = SIZE_OF_EFI_FILE_INFO + 64;
    info->FileSize = sizeof(other_content) - 1;
    return info;
}

VOID FreePool(VOID *buffer)
{
    free(buffer);
}

static int enumerated_other;
static int enumerated_self;

static void on_volume(EFI_HANDLE device, void *context)
{
    if (device == DEVICE_OTHER) {
        enumerated_other++;
    } else if (device == DEVICE_SELF) {
        enumerated_self++;
    }
}

int main(void)
{
    void *data;
    UINTN size = 0;

    mock_efi_init();
    BS->LocateHandleBuffer = mock_locate_handle_buffer;
    BS->HandleProtocol = mock_handle_protocol;

    self_root.Open = open_self;
    other_root.Open = open_other;
    self_fh.Close = file_close;
    other_fh.Close = file_close;
    other_fh.Read = other_file_read;
    self_fs.OpenVolume = volume_open_self;
    other_fs.OpenVolume = volume_open_other;

    fs_init(DEVICE_SELF);

    /* Before enumeration only the own volume is reachable. */
    CHECK(fs_exists_on(NULL, self_file), "own file is found on the own ESP");
    CHECK(!fs_exists_on(DEVICE_OTHER, other_file),
          "a second ESP is not reachable until it is enumerated");

    fs_enumerate_volumes(on_volume, NULL);

    CHECK(enumerated_other == 1, "the second ESP is reported once");
    CHECK(enumerated_self == 0, "the own ESP is never enumerated again");

    CHECK(fs_exists_on(DEVICE_OTHER, other_file), "the Windows loader is found on the second ESP");
    CHECK(!fs_exists_on(DEVICE_SELF, other_file),
          "the Windows loader is not reported on the own ESP");

    other_read_done = 0;
    data = fs_read_path_on(DEVICE_OTHER, other_file, &size);
    CHECK(data != NULL && size == sizeof(other_content) - 1
              && memcmp(data, other_content, size) == 0,
          "the loader is read from the second ESP");

    CHECK(fs_read_path_on((EFI_HANDLE)0x9999, other_file, &size) == NULL,
          "an unknown device reads nothing");

    return test_result();
}
