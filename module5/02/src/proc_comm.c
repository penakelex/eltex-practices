#include <linux/fs.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/proc_fs.h>
#include <linux/string.h>
#include <linux/uaccess.h>

#define PROC_ENTRY_NAME "eltex_proc"

enum {
  PROC_BUFFER_SIZE = 4096,
  PROC_MODE = 0666,
};

static const char default_message[] = "Hello from module5 proc!\n";

static char message_buffer[PROC_BUFFER_SIZE];
static size_t message_length;
static DEFINE_MUTEX(message_lock);
static struct proc_dir_entry *proc_entry;

static ssize_t proc_comm_read(struct file *file, char __user *user_buffer,
                              size_t count, loff_t *offset) {
  ssize_t bytes_read;

  mutex_lock(&message_lock);
  bytes_read = simple_read_from_buffer(user_buffer, count, offset,
                                       message_buffer, message_length);
  mutex_unlock(&message_lock);

  return bytes_read;
}

static ssize_t proc_comm_write(struct file *file,
                               const char __user *user_buffer, size_t count,
                               loff_t *offset) {
  ssize_t bytes_written;

  if (count == 0) {
    return 0;
  }

  mutex_lock(&message_lock);
  if (*offset < 0 || *offset >= PROC_BUFFER_SIZE - 1) {
    mutex_unlock(&message_lock);
    return -ENOSPC;
  }

  bytes_written = simple_write_to_buffer(message_buffer, PROC_BUFFER_SIZE - 1,
                                         offset, user_buffer, count);
  if (bytes_written >= 0) {
    message_buffer[*offset] = '\0';
    message_length = (size_t)(*offset);
  }

  mutex_unlock(&message_lock);

  return bytes_written;
}

static const struct proc_ops proc_comm_operations = {
    .proc_read = proc_comm_read,
    .proc_write = proc_comm_write,
    .proc_lseek = default_llseek,
};

static int __init proc_comm_init(void) {
  memcpy(message_buffer, default_message, sizeof(default_message));
  message_length = sizeof(default_message) - 1;

  proc_entry =
      proc_create(PROC_ENTRY_NAME, PROC_MODE, NULL, &proc_comm_operations);
  if (proc_entry == NULL) {
    return -ENOMEM;
  }

  pr_info("proc_comm: created /proc/%s\n", PROC_ENTRY_NAME);
  return 0;
}

static void __exit proc_comm_exit(void) {
  proc_remove(proc_entry);
  proc_entry = NULL;
  pr_info("proc_comm: removed /proc/%s\n", PROC_ENTRY_NAME);
}

module_init(proc_comm_init);
module_exit(proc_comm_exit);

MODULE_AUTHOR("penakelex");
MODULE_DESCRIPTION(
    "Module 5 task 2: read/write exchange with userspace via procfs");
MODULE_LICENSE("Custom Eltex Practice License");
