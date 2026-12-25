#include "chardev_internal.h"

#include <linux/string.h>

#define DEFAULT_MESSAGE "Hello from char device!\n"

void chardev_buffer_init(struct ChardevBuffer *buffer) {
  if (buffer == NULL) {
    return;
  }

  mutex_init(&buffer->lock);
  memcpy(buffer->data, DEFAULT_MESSAGE, sizeof(DEFAULT_MESSAGE));
  buffer->length = sizeof(DEFAULT_MESSAGE) - 1;
}

ssize_t chardev_buffer_read(struct ChardevBuffer *buffer,
                            char __user *user_buffer, const size_t count,
                            loff_t *offset) {
  if (buffer == NULL) {
    return -EINVAL;
  }

  mutex_lock(&buffer->lock);
  const ssize_t bytes_read = simple_read_from_buffer(
      user_buffer, count, offset, buffer->data, buffer->length);

  mutex_unlock(&buffer->lock);
  return bytes_read;
}

static ssize_t write_buffer_locked(struct ChardevBuffer *buffer,
                                   const char __user *user_buffer,
                                   const size_t count, loff_t *offset) {
  if (*offset < 0 || *offset >= DEVICE_MAX_TEXT) {
    return -ENOSPC;
  }

  const ssize_t bytes_written = simple_write_to_buffer(
      buffer->data, DEVICE_MAX_TEXT, offset, user_buffer, count);

  if (bytes_written < 0) {
    return bytes_written;
  }

  buffer->data[*offset] = '\0';
  buffer->length = (size_t)(*offset);
  return bytes_written;
}

ssize_t chardev_buffer_write(struct ChardevBuffer *buffer,
                             const char __user *user_buffer, const size_t count,
                             loff_t *offset) {
  if (buffer == NULL) {
    return -EINVAL;
  }

  if (count == 0) {
    return 0;
  }

  mutex_lock(&buffer->lock);
  const ssize_t bytes_written =
      write_buffer_locked(buffer, user_buffer, count, offset);

  mutex_unlock(&buffer->lock);
  return bytes_written;
}
