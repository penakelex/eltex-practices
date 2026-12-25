#include "blacklist_internal.h"

#include <linux/kernel.h>
#include <linux/spinlock.h>

static __be32 blacklist_addresses[BLACKLIST_MAX_ENTRIES];
static size_t blacklist_count;
static DEFINE_SPINLOCK(blacklist_lock);

static int find_index_locked(const __be32 address) {
  for (size_t index = 0; index < blacklist_count; ++index) {
    if (blacklist_addresses[index] == address) {
      return (int)index;
    }
  }

  return -1;
}

bool blacklist_contains(const __be32 address) {
  spin_lock(&blacklist_lock);
  const bool found = find_index_locked(address) >= 0;

  spin_unlock(&blacklist_lock);
  return found;
}

int blacklist_add(const __be32 address) {
  int result = 0;

  spin_lock(&blacklist_lock);

  if (find_index_locked(address) >= 0) {
    result = -EEXIST;
  } else if (blacklist_count >= BLACKLIST_MAX_ENTRIES) {
    result = -ENOSPC;
  } else {
    blacklist_addresses[blacklist_count] = address;
    blacklist_count++;
  }

  spin_unlock(&blacklist_lock);
  return result;
}

int blacklist_remove(const __be32 address) {
  int result = 0;

  spin_lock(&blacklist_lock);
  const int index = find_index_locked(address);

  if (index < 0) {
    result = -ENOENT;
  } else {
    blacklist_count--;
    blacklist_addresses[index] = blacklist_addresses[blacklist_count];
    blacklist_addresses[blacklist_count] = 0;
  }

  spin_unlock(&blacklist_lock);
  return result;
}

size_t blacklist_format(char *output, const size_t capacity) {
  if (output == NULL || capacity == 0) {
    return 0;
  }

  size_t used = 0;

  spin_lock(&blacklist_lock);

  for (size_t index = 0; index < blacklist_count; ++index) {
    if (used >= capacity - 1) {
      break;
    }

    const int written = scnprintf(output + used, capacity - used, "%pI4\n",
                                  &blacklist_addresses[index]);

    used += (size_t)written;
  }

  spin_unlock(&blacklist_lock);
  return used;
}
