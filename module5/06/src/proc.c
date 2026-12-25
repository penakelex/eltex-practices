#include "blacklist_internal.h"

#include <linux/fs.h>
#include <linux/proc_fs.h>
#include <linux/uaccess.h>

enum {
  PROC_SNAPSHOT_SIZE = 1024,
  COMMAND_MAX_LENGTH = 128,
  PROC_FILE_MODE = 0664,
};

#define PROC_ENTRY_NAME "ip_blacklist"
static struct proc_dir_entry *proc_entry;

static ssize_t copy_command(const char __user *user_buffer, const size_t count,
                            char *output, const size_t capacity) {
  if (count >= capacity) {
    return -EINVAL;
  }

  if (copy_from_user(output, user_buffer, count) != 0) {
    return -EFAULT;
  }

  output[count] = '\0';
  return (ssize_t)count;
}

static ssize_t ip_blacklist_read(struct file *file, char __user *user_buffer,
                                 const size_t count, loff_t *offset) {
  char snapshot[PROC_SNAPSHOT_SIZE];
  const size_t snapshot_length = blacklist_format(snapshot, sizeof(snapshot));

  return simple_read_from_buffer(user_buffer, count, offset, snapshot,
                                 snapshot_length);
}

static ssize_t ip_blacklist_write(struct file *file,
                                  const char __user *user_buffer,
                                  const size_t count, loff_t *offset) {
  if (count == 0) {
    return 0;
  }

  char command[COMMAND_MAX_LENGTH];
  const ssize_t copied =
      copy_command(user_buffer, count, command, sizeof(command));

  if (copied < 0) {
    return copied;
  }

  const int result = blacklist_command_apply(command);

  return result < 0 ? (ssize_t)result : (ssize_t)count;
}

static const struct proc_ops ip_blacklist_operations = {
    .proc_read = ip_blacklist_read,
    .proc_write = ip_blacklist_write,
    .proc_lseek = default_llseek,
};

int blacklist_proc_register(void) {
  proc_entry = proc_create(PROC_ENTRY_NAME, PROC_FILE_MODE, NULL,
                           &ip_blacklist_operations);

  return proc_entry == NULL ? -ENOMEM : 0;
}

void blacklist_proc_unregister(void) {
  if (proc_entry != NULL) {
    proc_remove(proc_entry);
    proc_entry = NULL;
  }
}
