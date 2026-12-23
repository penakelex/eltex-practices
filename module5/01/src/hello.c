#include <linux/init.h>
#include <linux/module.h>
#include <linux/printk.h>

static int __init hello_init(void) {
  pr_info("hello: module loaded\n");
  return 0;
}

static void __exit hello_exit(void) {
  pr_info("hello: module unloaded\n");
}

module_init(hello_init);
module_exit(hello_exit);

MODULE_AUTHOR("penakelex");
MODULE_DESCRIPTION(
    "Custom Hello World kernel module for Eltex module 5 task 1");
MODULE_LICENSE("Custom Eltex Practice License");
