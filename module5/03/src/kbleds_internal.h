#pragma once

#include <linux/mutex.h>
#include <linux/types.h>
#include <linux/workqueue.h>

struct kobject;
struct tty_struct;

enum {
  LED_MASK_MIN = 0,
  LED_MASK_MAX = 7,
  RESTORE_LEDS = 0xFF,
  BLINK_PERIOD_MS = 500,
};

struct KbledsState {
  struct mutex lock;
  struct delayed_work work;
  struct tty_struct *tty;
  bool tty_kopened;
  uint32_t mask;
  bool on_phase;
  int last_status;
  struct kobject *kobj;
};

int kbleds_leds_set(struct KbledsState *state, const int value);
int kbleds_tty_acquire(struct KbledsState *state);
void kbleds_tty_release(struct KbledsState *state);
int kbleds_sysfs_register(struct KbledsState *state);
void kbleds_sysfs_unregister(struct KbledsState *state);
