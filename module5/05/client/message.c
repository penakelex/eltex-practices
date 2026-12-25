#include "client_internal.h"

#include <stdio.h>
#include <string.h>

static constexpr char default_message[] = "Hello from userspace";

static bool write_default_message(char *output, const size_t capacity) {
  if (sizeof(default_message) > capacity) {
    return false;
  }

  memcpy(output, default_message, sizeof(default_message));
  return true;
}

static bool append_part(char *output, const size_t capacity, size_t *inout_used,
                        const char *part, const bool with_space) {
  const size_t remaining = capacity - *inout_used;
  const char *const format = with_space ? " %s" : "%s";
  const int written = snprintf(output + *inout_used, remaining, format, part);

  if (written < 0 || (size_t)written >= remaining) {
    return false;
  }

  *inout_used += (size_t)written;
  return true;
}

bool client_message_build(const int argc, const char **argv, char *output,
                          const size_t capacity) {
  if (output == nullptr || capacity == 0) {
    return false;
  }

  if (argc <= 1) {
    return write_default_message(output, capacity);
  }

  output[0] = '\0';
  size_t used = 0;

  for (int index = 1; index < argc; ++index) {
    if (!append_part(output, capacity, &used, argv[index], index > 1)) {
      return false;
    }
  }

  return true;
}
