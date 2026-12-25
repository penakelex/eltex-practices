#include "chardev_internal.h"

#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/err.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/types.h>

#define DEVICE_NAME "chardev"
#define DEVICE_CLASS_NAME "eltex_char"

enum {
  DEVICE_FIRST_MINOR = 0,
  DEVICE_MINOR_COUNT = 1,
  DEVICE_NODE_MODE = 0666,
};

static dev_t char_devt;
static struct cdev char_cdev;
static struct class *char_class;

static char *chardev_devnode(const struct device *dev, umode_t *mode) {
  if (mode != NULL) {
    *mode = DEVICE_NODE_MODE;
  }

  return NULL;
}

static void remove_char_class(void) {
  if (char_class != NULL) {
    class_destroy(char_class);
    char_class = NULL;
  }
}

static void remove_char_cdev(void) {
  cdev_del(&char_cdev);
  unregister_chrdev_region(char_devt, DEVICE_MINOR_COUNT);
}

static int add_char_cdev(void) {
  int result = alloc_chrdev_region(&char_devt, DEVICE_FIRST_MINOR,
                                   DEVICE_MINOR_COUNT, DEVICE_NAME);

  if (result < 0) {
    return result;
  }

  cdev_init(&char_cdev, &chardev_operations);
  char_cdev.owner = THIS_MODULE;
  result = cdev_add(&char_cdev, char_devt, DEVICE_MINOR_COUNT);

  if (result < 0) {
    unregister_chrdev_region(char_devt, DEVICE_MINOR_COUNT);
  }

  return result;
}

static int add_char_class(void) {
  char_class = class_create(DEVICE_CLASS_NAME);

  if (IS_ERR(char_class)) {
    const int error = PTR_ERR(char_class);

    char_class = NULL;
    return error;
  }

  char_class->devnode = chardev_devnode;
  return 0;
}

static int create_char_node(void) {
  struct device *const node =
      device_create(char_class, NULL, char_devt, NULL, DEVICE_NAME);

  if (IS_ERR(node)) {
    return PTR_ERR(node);
  }

  return 0;
}

static int __init chardev_init(void) {
  chardev_ops_init();

  int result = add_char_cdev();

  if (result < 0) {
    return result;
  }

  result = add_char_class();

  if (result < 0) {
    remove_char_cdev();
    return result;
  }

  result = create_char_node();

  if (result < 0) {
    remove_char_class();
    remove_char_cdev();
    return result;
  }

  pr_info("chardev: created /dev/%s (major %u, minor %u)\n", DEVICE_NAME,
          MAJOR(char_devt), MINOR(char_devt));
  return 0;
}

static void __exit chardev_exit(void) {
  device_destroy(char_class, char_devt);
  remove_char_class();
  remove_char_cdev();
  pr_info("chardev: unloaded\n");
}

module_init(chardev_init);
module_exit(chardev_exit);

MODULE_AUTHOR("penakelex");
MODULE_DESCRIPTION(
    "Module 5 task 4: bidirectional read/write exchange via chardev");
MODULE_LICENSE("GPL");
