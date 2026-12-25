#include "chardev_internal.h"

static struct ChardevBuffer device_buffer;

void chardev_ops_init(void) {
  chardev_buffer_init(&device_buffer);
}

static ssize_t chardev_read(struct file *file, char __user *user_buffer,
                            const size_t count, loff_t *offset) {
  return chardev_buffer_read(&device_buffer, user_buffer, count, offset);
}

static ssize_t chardev_write(struct file *file, const char __user *user_buffer,
                             const size_t count, loff_t *offset) {
  return chardev_buffer_write(&device_buffer, user_buffer, count, offset);
}

static int chardev_open(struct inode *inode, struct file *file) {
  return 0;
}

static int chardev_release(struct inode *inode, struct file *file) {
  return 0;
}

const struct file_operations chardev_operations = {
    .owner = THIS_MODULE,
    .read = chardev_read,
    .write = chardev_write,
    .open = chardev_open,
    .release = chardev_release,
    .llseek = default_llseek,
};
