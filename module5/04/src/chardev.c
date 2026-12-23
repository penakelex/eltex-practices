#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/err.h>
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/string.h>
#include <linux/types.h>

#define DEVICE_NAME "chardev"
#define DEVICE_CLASS_NAME "eltex_char"

enum {
  DEVICE_BUFFER_SIZE = 4096,
  DEVICE_FIRST_MINOR = 0,
  DEVICE_MINOR_COUNT = 1,
  DEVICE_NODE_MODE = 0666,
};

static const char default_message[] = "Hello from char device!\n";

static dev_t char_devt;
static struct cdev char_cdev;
static struct class *char_class;
static struct device *char_device;

static char message_buffer[DEVICE_BUFFER_SIZE];
static size_t message_length;
static DEFINE_MUTEX(message_lock);

static ssize_t chardev_read(struct file *file, char __user *user_buffer,
                            size_t count, loff_t *offset) {
  ssize_t bytes_read;

  mutex_lock(&message_lock);
  bytes_read = simple_read_from_buffer(user_buffer, count, offset,
                                       message_buffer, message_length);
  mutex_unlock(&message_lock);

  return bytes_read;
}

static ssize_t chardev_write(struct file *file, const char __user *user_buffer,
                             size_t count, loff_t *offset) {
  ssize_t bytes_written;

  if (count == 0) {
    return 0;
  }

  mutex_lock(&message_lock);
  if (*offset < 0 || *offset >= DEVICE_BUFFER_SIZE - 1) {
    mutex_unlock(&message_lock);
    return -ENOSPC;
  }

  bytes_written = simple_write_to_buffer(message_buffer, DEVICE_BUFFER_SIZE - 1,
                                         offset, user_buffer, count);
  if (bytes_written >= 0) {
    message_buffer[*offset] = '\0';
    message_length = (size_t)(*offset);
  }

  mutex_unlock(&message_lock);

  return bytes_written;
}

static int chardev_open(struct inode *inode, struct file *file) {
  return 0;
}

static int chardev_release(struct inode *inode, struct file *file) {
  return 0;
}

static const struct file_operations chardev_operations = {
    .owner = THIS_MODULE,
    .read = chardev_read,
    .write = chardev_write,
    .open = chardev_open,
    .release = chardev_release,
    .llseek = default_llseek,
};

static char *chardev_devnode(const struct device *dev, umode_t *mode) {
  if (mode != NULL) {
    *mode = DEVICE_NODE_MODE;
  }
  return NULL;
}

static int __init chardev_init(void) {
  int result;

  memcpy(message_buffer, default_message, sizeof(default_message));
  message_length = sizeof(default_message) - 1;

  result = alloc_chrdev_region(&char_devt, DEVICE_FIRST_MINOR,
                               DEVICE_MINOR_COUNT, DEVICE_NAME);
  if (result < 0) {
    return result;
  }

  cdev_init(&char_cdev, &chardev_operations);
  char_cdev.owner = THIS_MODULE;
  result = cdev_add(&char_cdev, char_devt, DEVICE_MINOR_COUNT);
  if (result < 0) {
    goto out_unregister_region;
  }

  char_class = class_create(DEVICE_CLASS_NAME);
  if (IS_ERR(char_class)) {
    result = PTR_ERR(char_class);
    char_class = NULL;
    goto out_cdev_del;
  }
  char_class->devnode = chardev_devnode;

  char_device = device_create(char_class, NULL, char_devt, NULL, DEVICE_NAME);
  if (IS_ERR(char_device)) {
    result = PTR_ERR(char_device);
    char_device = NULL;
    goto out_class_destroy;
  }

  pr_info("chardev: created /dev/%s (major %u, minor %u)\n", DEVICE_NAME,
          MAJOR(char_devt), MINOR(char_devt));
  return 0;

out_class_destroy:
  class_destroy(char_class);
out_cdev_del:
  cdev_del(&char_cdev);
out_unregister_region:
  unregister_chrdev_region(char_devt, DEVICE_MINOR_COUNT);
  return result;
}

static void __exit chardev_exit(void) {
  device_destroy(char_class, char_devt);
  class_destroy(char_class);
  cdev_del(&char_cdev);
  unregister_chrdev_region(char_devt, DEVICE_MINOR_COUNT);
  pr_info("chardev: unloaded\n");
}

module_init(chardev_init);
module_exit(chardev_exit);

MODULE_AUTHOR("penakelex");
MODULE_DESCRIPTION(
    "Module 5 task 4: bidirectional read/write exchange via chardev");
MODULE_LICENSE("GPL");
