#include "blacklist_internal.h"

#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>

static int __init ip_blacklist_init(void) {
  int result = blacklist_proc_register();

  if (result != 0) {
    return result;
  }

  result = blacklist_hook_register();

  if (result < 0) {
    blacklist_proc_unregister();
    return result;
  }

  pr_info("ip_blacklist: loaded, manage via /proc/ip_blacklist\n");
  return 0;
}

static void __exit ip_blacklist_exit(void) {
  blacklist_hook_unregister();
  blacklist_proc_unregister();
  pr_info("ip_blacklist: unloaded\n");
}

module_init(ip_blacklist_init);
module_exit(ip_blacklist_exit);

MODULE_AUTHOR("penakelex");
MODULE_DESCRIPTION(
    "Module 5 task 6: outgoing IPv4 packet filter with procfs blacklist");
MODULE_LICENSE("GPL");
