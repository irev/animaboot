#ifndef ANIMABOOT_CORE_ENTRIES_H
#define ANIMABOOT_CORE_ENTRIES_H

#include "animaboot/entry.h"

#define ENTRY_FIELD_COUNT 6

typedef struct {
    Entry items[ANIMABOOT_MAX_ENTRIES];
    int count;
} EntryList;

void entries_add(EntryList *list, char **fields, int field_count);
/* Like entries_add, but the loader lives on `device` (NULL = own ESP). */
void entries_add_on(EntryList *list, char **fields, int field_count, EFI_HANDLE device);
void entries_add_line(EntryList *list, char *line);
void entries_add_actions(EntryList *list);

int entries_has_system(const EntryList *list);
int entries_uses_directory(const EntryList *list, const char *directory);
int entries_uses_key(const EntryList *list, const char *key);
void entries_move_actions_last(EntryList *list);

#endif
