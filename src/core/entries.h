#ifndef ANIMABOOT_CORE_ENTRIES_H
#define ANIMABOOT_CORE_ENTRIES_H

#include "animaboot/entry.h"

#define ENTRY_FIELD_COUNT 6

typedef struct {
    Entry items[ANIMABOOT_MAX_ENTRIES];
    int count;
} EntryList;

void entries_add(EntryList *list, char **fields, int field_count);
void entries_add_line(EntryList *list, char *line);
void entries_add_actions(EntryList *list);

int entries_has_system(const EntryList *list);
int entries_uses_directory(const EntryList *list, const char *directory);
void entries_move_actions_last(EntryList *list);

#endif
