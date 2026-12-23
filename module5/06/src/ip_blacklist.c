#include <linux/init.h>
#include <linux/inet.h>
#include <linux/ip.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/netfilter.h>
#include <linux/netfilter_ipv4.h>
#include <linux/proc_fs.h>
#include <linux/skbuff.h>
#include <linux/spinlock.h>
#include <linux/string.h>
#include <linux/uaccess.h>
#include <net/net_namespace.h>

#define PROC_ENTRY_NAME "ip_blacklist"

enum {
  BLACKLIST_MAX_ENTRIES = 32,
  PROC_SNAPSHOT_SIZE = 1024,
  COMMAND_MAX_LENGTH = 128,
  TOKEN_MAX_LENGTH = 16,
  PROC_FILE_MODE = 0664,
};

static __be32 blacklist_addresses[BLACKLIST_MAX_ENTRIES];
static size_t blacklist_count;
static DEFINE_SPINLOCK(blacklist_lock);
static struct proc_dir_entry *proc_entry;

static bool blacklist_contains(__be32 address) {
  for (size_t index = 0; index < blacklist_count; ++index) {
    if (blacklist_addresses[index] == address) {
      return true;
    }
  }
  return false;
}

static unsigned int blacklist_out_hook(void *priv, struct sk_buff *skb,
                                       const struct nf_hook_state *state) {
  const struct iphdr *ip_header;
  __be32 dest_address;
  bool blocked;

  if (skb == NULL) {
    return NF_ACCEPT;
  }

  ip_header = ip_hdr(skb);
  if (ip_header == NULL) {
    return NF_ACCEPT;
  }

  dest_address = ip_header->daddr;

  spin_lock(&blacklist_lock);
  blocked = blacklist_contains(dest_address);
  spin_unlock(&blacklist_lock);

  if (blocked) {
    pr_info_ratelimited("ip_blacklist: dropped outgoing packet to %pI4\n",
                        &dest_address);
    return NF_DROP;
  }

  return NF_ACCEPT;
}

static struct nf_hook_ops blacklist_hooks[] = {
    {
        .hook = blacklist_out_hook,
        .pf = NFPROTO_IPV4,
        .hooknum = NF_INET_LOCAL_OUT,
        .priority = NF_IP_PRI_FILTER,
    },
};

static ssize_t ip_blacklist_read(struct file *file, char __user *user_buffer,
                                 size_t count, loff_t *offset) {
  char snapshot[PROC_SNAPSHOT_SIZE];
  size_t used = 0;

  spin_lock(&blacklist_lock);
  for (size_t index = 0; index < blacklist_count; ++index) {
    int written = scnprintf(snapshot + used, sizeof(snapshot) - used, "%pI4\n",
                            &blacklist_addresses[index]);

    used += (size_t)written;
  }
  spin_unlock(&blacklist_lock);

  return simple_read_from_buffer(user_buffer, count, offset, snapshot, used);
}

static int blacklist_add_entry(__be32 address) {
  int result = 0;

  spin_lock(&blacklist_lock);
  if (blacklist_contains(address)) {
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

static int blacklist_remove_entry(__be32 address) {
  int result = -ENOENT;

  spin_lock(&blacklist_lock);
  for (size_t index = 0; index < blacklist_count; ++index) {
    if (blacklist_addresses[index] == address) {
      blacklist_count--;
      if (index < blacklist_count) {
        blacklist_addresses[index] = blacklist_addresses[blacklist_count];
      }
      blacklist_addresses[blacklist_count] = 0;
      result = 0;
      break;
    }
  }
  spin_unlock(&blacklist_lock);

  return result;
}

static ssize_t ip_blacklist_write(struct file *file,
                                  const char __user *user_buffer, size_t count,
                                  loff_t *offset) {
  char command_buffer[COMMAND_MAX_LENGTH];
  char operation[TOKEN_MAX_LENGTH];
  char ip_text[TOKEN_MAX_LENGTH];
  char extra[TOKEN_MAX_LENGTH];
  __be32 address;
  int result;

  if (count == 0) {
    return 0;
  }
  if (count >= sizeof(command_buffer)) {
    return -EINVAL;
  }
  if (copy_from_user(command_buffer, user_buffer, count) != 0) {
    return -EFAULT;
  }
  command_buffer[count] = '\0';

  int matched =
      sscanf(command_buffer, "%15s %15s %15s", operation, ip_text, extra);
  if (matched != 2) {
    return -EINVAL;
  }
  if (in4_pton(ip_text, -1, (u8 *)&address, -1, NULL) != 1) {
    return -EINVAL;
  }

  if (strcmp(operation, "add") == 0) {
    result = blacklist_add_entry(address);
  } else if (strcmp(operation, "del") == 0 ||
             strcmp(operation, "remove") == 0 ||
             strcmp(operation, "delete") == 0) {
    result = blacklist_remove_entry(address);
  } else {
    return -EINVAL;
  }

  if (result < 0) {
    return result;
  }
  return (ssize_t)count;
}

static const struct proc_ops ip_blacklist_operations = {
    .proc_read = ip_blacklist_read,
    .proc_write = ip_blacklist_write,
    .proc_lseek = default_llseek,
};

static int __init ip_blacklist_init(void) {
  int result;

  proc_entry = proc_create(PROC_ENTRY_NAME, PROC_FILE_MODE, NULL,
                           &ip_blacklist_operations);
  if (proc_entry == NULL) {
    return -ENOMEM;
  }

  result = nf_register_net_hooks(&init_net, blacklist_hooks,
                                 ARRAY_SIZE(blacklist_hooks));
  if (result < 0) {
    proc_remove(proc_entry);
    proc_entry = NULL;
    return result;
  }

  pr_info("ip_blacklist: loaded, manage via /proc/%s\n", PROC_ENTRY_NAME);
  return 0;
}

static void __exit ip_blacklist_exit(void) {
  nf_unregister_net_hooks(&init_net, blacklist_hooks,
                          ARRAY_SIZE(blacklist_hooks));
  proc_remove(proc_entry);
  proc_entry = NULL;
  pr_info("ip_blacklist: unloaded\n");
}

module_init(ip_blacklist_init);
module_exit(ip_blacklist_exit);

MODULE_AUTHOR("penakelex");
MODULE_DESCRIPTION(
    "Module 5 task 6: outgoing IPv4 packet filter with procfs blacklist");
MODULE_LICENSE("GPL");
