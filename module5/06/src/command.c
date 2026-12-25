#include "blacklist_internal.h"

#include <linux/inet.h>
#include <linux/kernel.h>
#include <linux/string.h>

enum {
  TOKEN_MAX_LENGTH = 16,
};

enum BlacklistAction {
  BLACKLIST_ACTION_ADD,
  BLACKLIST_ACTION_REMOVE,
  BLACKLIST_ACTION_INVALID,
};

static enum BlacklistAction parse_action(const char *text) {
  if (strcmp(text, "add") == 0) {
    return BLACKLIST_ACTION_ADD;
  }

  if (strcmp(text, "del") == 0 || strcmp(text, "remove") == 0 ||
      strcmp(text, "delete") == 0) {
    return BLACKLIST_ACTION_REMOVE;
  }

  return BLACKLIST_ACTION_INVALID;
}

static int parse_command(const char *command, enum BlacklistAction *out_action,
                         __be32 *out_address) {
  char operation[TOKEN_MAX_LENGTH];
  char ip_text[TOKEN_MAX_LENGTH];
  char extra[TOKEN_MAX_LENGTH];

  const int matched =
      sscanf(command, "%15s %15s %15s", operation, ip_text, extra);

  if (matched != 2) {
    return -EINVAL;
  }

  const enum BlacklistAction action = parse_action(operation);

  if (action == BLACKLIST_ACTION_INVALID) {
    return -EINVAL;
  }

  __be32 address;

  if (in4_pton(ip_text, -1, (u8 *)&address, -1, NULL) != 1) {
    return -EINVAL;
  }

  *out_action = action;
  *out_address = address;
  return 0;
}

static int apply_action(const enum BlacklistAction action,
                        const __be32 address) {
  switch (action) {
  case BLACKLIST_ACTION_ADD: {
    return blacklist_add(address);
  }
  case BLACKLIST_ACTION_REMOVE: {
    return blacklist_remove(address);
  }
  default: {
    return -EINVAL;
  }
  }
}

int blacklist_command_apply(const char *command) {
  if (command == NULL) {
    return -EINVAL;
  }

  enum BlacklistAction action = BLACKLIST_ACTION_INVALID;
  __be32 address;

  if (parse_command(command, &action, &address) != 0) {
    return -EINVAL;
  }

  return apply_action(action, address);
}
