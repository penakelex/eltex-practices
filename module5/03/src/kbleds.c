#include <linux/err.h>
#include <linux/init.h>
#include <linux/kd.h>
#include <linux/kernel.h>
#include <linux/kobject.h>
#include <linux/kstrtox.h>
#include <linux/major.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/sysfs.h>
#include <linux/tty.h>
#include <linux/tty_driver.h>
#include <linux/tty_port.h>
#include <linux/vt.h>
#include <linux/vt_kern.h>
#include <linux/console_struct.h>
#include <linux/workqueue.h>

#define SYSFS_DIR_NAME "kbleds"

enum {
  LED_MASK_MIN = 0,
  LED_MASK_MAX = 7,
  RESTORE_LEDS = 0xFF,
  INITIAL_MASK = 0,
  BLINK_PERIOD_MS = 500,
  SYSFS_MASK_MODE = 0644,
  SYSFS_STATUS_MODE = 0444,
};

static struct kobject *kbleds_kobj;
static struct delayed_work blink_work;
static DEFINE_MUTEX(blink_lock);

static struct tty_struct *console_tty;
static bool tty_owned_by_kopen;
static unsigned int console_index;

static int current_mask = INITIAL_MASK;
static bool leds_on_phase = true;
static int last_ioctl_status;

static int set_console_leds(int value) {
  int result = -EIO;

  if (console_tty == NULL) {
    return -ENODEV;
  }

  tty_lock(console_tty);
  if (console_tty->driver != NULL && console_tty->driver->ops != NULL &&
      console_tty->driver->ops->ioctl != NULL) {
    result = console_tty->driver->ops->ioctl(console_tty, KDSETLED,
                                             (unsigned long)value);
  }
  tty_unlock(console_tty);

  return result;
}

static void blink_work_handler(struct work_struct *work) {
  int next_value;
  int result;

  mutex_lock(&blink_lock);
  if (current_mask != LED_MASK_MIN) {
    next_value = leds_on_phase ? current_mask : RESTORE_LEDS;
    leds_on_phase = !leds_on_phase;
    result = set_console_leds(next_value);
    last_ioctl_status = result;
    if (result < 0) {
      pr_warn_ratelimited("kbleds: KDSETLED(%d) failed: %d\n", next_value,
                          result);
    }
    queue_delayed_work(system_wq, &blink_work,
                       msecs_to_jiffies(BLINK_PERIOD_MS));
  }
  mutex_unlock(&blink_lock);
}

static ssize_t mask_show(struct kobject *kobj, struct kobj_attribute *attr,
                         char *buf) {
  int mask;

  mutex_lock(&blink_lock);
  mask = current_mask;
  mutex_unlock(&blink_lock);

  return sysfs_emit(buf, "%d\n", mask);
}

static ssize_t mask_store(struct kobject *kobj, struct kobj_attribute *attr,
                          const char *buf, size_t count) {
  int value;
  int result;

  result = kstrtoint(buf, 0, &value);
  if (result != 0) {
    return result;
  }
  if (value < LED_MASK_MIN || value > LED_MASK_MAX) {
    return -EINVAL;
  }

  cancel_delayed_work_sync(&blink_work);

  mutex_lock(&blink_lock);
  current_mask = value;
  if (value == LED_MASK_MIN) {
    last_ioctl_status = set_console_leds(RESTORE_LEDS);
    leds_on_phase = true;
  } else {
    last_ioctl_status = set_console_leds(value);
    leds_on_phase = false;
    queue_delayed_work(system_wq, &blink_work,
                       msecs_to_jiffies(BLINK_PERIOD_MS));
  }
  result = last_ioctl_status;
  mutex_unlock(&blink_lock);

  if (result < 0) {
    return result;
  }
  return (ssize_t)count;
}

static ssize_t ioctl_status_show(struct kobject *kobj,
                                 struct kobj_attribute *attr, char *buf) {
  int status;

  mutex_lock(&blink_lock);
  status = last_ioctl_status;
  mutex_unlock(&blink_lock);

  return sysfs_emit(buf, "%d\n", status);
}

static struct kobj_attribute mask_attribute =
    __ATTR(mask, SYSFS_MASK_MODE, mask_show, mask_store);
static struct kobj_attribute ioctl_status_attribute =
    __ATTR(ioctl_status, SYSFS_STATUS_MODE, ioctl_status_show, NULL);

static struct attribute *kbleds_attributes[] = {
    &mask_attribute.attr,
    &ioctl_status_attribute.attr,
    NULL,
};

static const struct attribute_group kbleds_attribute_group = {
    .attrs = kbleds_attributes,
};

static int acquire_console_tty(void) {
  console_index = (unsigned int)fg_console;
  if (console_index >= MAX_NR_CONSOLES || vc_cons[console_index].d == NULL) {
    return -ENODEV;
  }

  console_tty = tty_port_tty_get(&vc_cons[console_index].d->port);
  if (console_tty != NULL) {
    tty_owned_by_kopen = false;
    return 0;
  }

  console_tty = tty_kopen_exclusive(MKDEV(TTY_MAJOR, console_index + 1));
  if (IS_ERR(console_tty)) {
    int error = PTR_ERR(console_tty);

    console_tty = NULL;
    pr_err("kbleds: cannot open console tty: %d\n", error);
    return error;
  }

  tty_owned_by_kopen = true;
  tty_unlock(console_tty);
  return 0;
}

static void release_console_tty(void) {
  if (console_tty == NULL) {
    return;
  }

  set_console_leds(RESTORE_LEDS);
  if (tty_owned_by_kopen) {
    tty_kclose(console_tty);
  } else {
    tty_kref_put(console_tty);
  }
  console_tty = NULL;
}

static int __init kbleds_init(void) {
  int result;

  result = acquire_console_tty();
  if (result != 0) {
    return result;
  }

  INIT_DELAYED_WORK(&blink_work, blink_work_handler);

  kbleds_kobj = kobject_create_and_add(SYSFS_DIR_NAME, kernel_kobj);
  if (kbleds_kobj == NULL) {
    release_console_tty();
    return -ENOMEM;
  }

  result = sysfs_create_group(kbleds_kobj, &kbleds_attribute_group);
  if (result != 0) {
    kobject_put(kbleds_kobj);
    kbleds_kobj = NULL;
    release_console_tty();
    return result;
  }

  pr_info("kbleds: loaded, control via /sys/kernel/%s/mask\n", SYSFS_DIR_NAME);
  return 0;
}

static void __exit kbleds_exit(void) {
  sysfs_remove_group(kbleds_kobj, &kbleds_attribute_group);
  cancel_delayed_work_sync(&blink_work);
  kobject_put(kbleds_kobj);
  kbleds_kobj = NULL;
  release_console_tty();
  pr_info("kbleds: unloaded\n");
}

module_init(kbleds_init);
module_exit(kbleds_exit);

MODULE_AUTHOR("penakelex");
MODULE_DESCRIPTION("Module 5 task 3: keyboard LEDs blinking via ioctl "
                   "controlled by sysfs mask");
MODULE_LICENSE("GPL");
