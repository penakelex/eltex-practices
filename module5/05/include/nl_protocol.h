#pragma once

#include <linux/netlink.h>

enum {
  NL_EXCHANGE_PROTOCOL = 31,
  NL_EXCHANGE_MAX_PAYLOAD = 1024,
  NL_EXCHANGE_MSG_TYPE = NLMSG_MIN_TYPE,
};
