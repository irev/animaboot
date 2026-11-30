#ifndef ANIMABOOT_EFI_VIDEO_H
#define ANIMABOOT_EFI_VIDEO_H

#include "animaboot/gfx/image.h"

EFI_STATUS video_init(Image *screen);
void video_present(const Image *screen);
void video_clear(Image *screen);
void video_restore_mode(void);
void video_enable_write_combining(int allowed);
void video_release(void);

#endif
