#pragma once
#include <stdbool.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
const char *woplay_disc_load(const char *content);
unsigned woplay_disc_count(void);
unsigned woplay_disc_index(void);
const char *woplay_disc_label(unsigned index);
bool woplay_select_disc(unsigned index);
uint32_t woplay_disc_tag(void);
bool woplay_restore_disc(uint32_t tag);
bool woplay_mount_disc(const char *path);
#ifdef __cplusplus
}
#endif
