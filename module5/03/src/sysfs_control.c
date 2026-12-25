#include "kbleds_internal.h"

#include <linux/kobject.h>
#include <linux/kstrtox.h>
#include <linux/sysfs.h>

enum {
  SYSFS_MASK_MODE = 0644,
  SYSFS_STATUS_MODE = 0444,
};

#define SYSFS_DIR_NAME "kbleds"
static struct KbledsState *sysfs_state;

static int parse_mask(const char *input, int *out_mask) {
  if (input == NULL || out_mask == NULL) {
    return -EINVAL;
  }

  int mask = 0;
  const int result = kstrtoint(input, 0, &mask);

  if (result != 0) {
    return result;
  }

  if (mask < LED_MASK_MIN || mask > LED_MASK_MAX) {
    return -EINVAL;
  }

  *out_mask = mask;
  return 0;
}

static int apply_mask(struct KbledsState *state, const int mask) {
  mutex_lock(&state->lock);
  state->mask = (uint32_t)mask;

  if (mask == LED_MASK_MIN) {
    state->last_status = kbleds_leds_set(state, RESTORE_LEDS);
    state->on_phase = true;
  } else {
    state->last_status = kbleds_leds_set(state, mask);
    state->on_phase = false;
    queue_delayed_work(system_wq, &state->work,
                       msecs_to_jiffies(BLINK_PERIOD_MS));
  }

  const int status = state->last_status;

  mutex_unlock(&state->lock);
  return status;
}

static ssize_t mask_show(struct kobject *kobj, struct kobj_attribute *attribute,
                         char *output) {
  struct KbledsState *const state = sysfs_state;

  mutex_lock(&state->lock);
  const uint32_t mask = state->mask;

  mutex_unlock(&state->lock);
  return sysfs_emit(output, "%u\n", mask);
}

static ssize_t mask_store(struct kobject *kobj,
                          struct kobj_attribute *attribute, const char *input,
                          const size_t count) {
  int mask = 0;
  const int parse_result = parse_mask(input, &mask);

  if (parse_result != 0) {
    return (ssize_t)parse_result;
  }

  cancel_delayed_work_sync(&sysfs_state->work);
  const int status = apply_mask(sysfs_state, mask);

  return status < 0 ? (ssize_t)status : (ssize_t)count;
}

static int read_last_status(struct KbledsState *state) {
  mutex_lock(&state->lock);
  const int status = state->last_status;

  mutex_unlock(&state->lock);
  return status;
}

static ssize_t ioctl_status_show(struct kobject *kobj,
                                 struct kobj_attribute *attribute,
                                 char *output) {
  return sysfs_emit(output, "%d\n", read_last_status(sysfs_state));
}

static struct kobj_attribute mask_attribute =
    __ATTR(mask, SYSFS_MASK_MODE, mask_show, mask_store);
static struct kobj_attribute ioctl_status_attribute =
    __ATTR(ioctl_status, SYSFS_STATUS_MODE, ioctl_status_show, NULL);

static struct attribute *sysfs_attributes[] = {
    &mask_attribute.attr,
    &ioctl_status_attribute.attr,
    NULL,
};

static const struct attribute_group sysfs_group = {
    .attrs = sysfs_attributes,
};

int kbleds_sysfs_register(struct KbledsState *state) {
  if (state == NULL) {
    return -EINVAL;
  }

  state->kobj = kobject_create_and_add(SYSFS_DIR_NAME, kernel_kobj);

  if (state->kobj == NULL) {
    return -ENOMEM;
  }

  sysfs_state = state;
  const int result = sysfs_create_group(state->kobj, &sysfs_group);

  if (result != 0) {
    kobject_put(state->kobj);
    state->kobj = NULL;
    sysfs_state = NULL;
    return result;
  }

  return 0;
}

void kbleds_sysfs_unregister(struct KbledsState *state) {
  if (state == NULL || state->kobj == NULL) {
    return;
  }

  sysfs_remove_group(state->kobj, &sysfs_group);
  kobject_put(state->kobj);
  state->kobj = NULL;
  sysfs_state = NULL;
}
