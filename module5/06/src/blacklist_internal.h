#pragma once

#include <linux/types.h>

enum {
  BLACKLIST_MAX_ENTRIES = 32,
};

bool blacklist_contains(const __be32 address);
int blacklist_add(const __be32 address);
int blacklist_remove(const __be32 address);
size_t blacklist_format(char *output, const size_t capacity);

int blacklist_hook_register(void);
void blacklist_hook_unregister(void);

int blacklist_command_apply(const char *command);

int blacklist_proc_register(void);
void blacklist_proc_unregister(void);
