#pragma once

#include <linux/fs.h>
#include <linux/mutex.h>

enum {
  DEVICE_BUFFER_SIZE = 4096,
  DEVICE_MAX_TEXT = DEVICE_BUFFER_SIZE - 1,
};

struct ChardevBuffer {
  struct mutex lock;
  char data[DEVICE_BUFFER_SIZE];
  size_t length;
};

extern const struct file_operations chardev_operations;

void chardev_buffer_init(struct ChardevBuffer *buffer);
ssize_t chardev_buffer_read(struct ChardevBuffer *buffer,
                            char __user *user_buffer, const size_t count,
                            loff_t *offset);
ssize_t chardev_buffer_write(struct ChardevBuffer *buffer,
                             const char __user *user_buffer, const size_t count,
                             loff_t *offset);
void chardev_ops_init(void);
