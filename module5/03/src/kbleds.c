#include "kbleds_internal.h"

#include <linux/kernel.h>
#include <linux/module.h>

static struct KbledsState kbleds_state;

static void blink_step(struct KbledsState *state) {
  mutex_lock(&state->lock);

  if (state->mask != LED_MASK_MIN) {
    const int next_value = state->on_phase ? (int)state->mask : RESTORE_LEDS;

    state->on_phase = !state->on_phase;
    state->last_status = kbleds_leds_set(state, next_value);

    if (state->last_status < 0) {
      pr_warn_ratelimited("kbleds: KDSETLED(%d) failed: %d\n", next_value,
                          state->last_status);
    }

    queue_delayed_work(system_wq, &state->work,
                       msecs_to_jiffies(BLINK_PERIOD_MS));
  }

  mutex_unlock(&state->lock);
}

static void blink_work_handler(struct work_struct *work) {
  struct delayed_work *const delayed = to_delayed_work(work);
  struct KbledsState *const state =
      container_of(delayed, struct KbledsState, work);

  blink_step(state);
}

static void kbleds_state_init(struct KbledsState *state) {
  mutex_init(&state->lock);
  state->mask = LED_MASK_MIN;
  state->on_phase = true;
  state->last_status = 0;
  state->tty = NULL;
  state->tty_kopened = false;
  state->kobj = NULL;
  INIT_DELAYED_WORK(&state->work, blink_work_handler);
}

static int __init kbleds_init(void) {
  kbleds_state_init(&kbleds_state);

  int result = kbleds_tty_acquire(&kbleds_state);

  if (result != 0) {
    return result;
  }

  result = kbleds_sysfs_register(&kbleds_state);

  if (result != 0) {
    kbleds_tty_release(&kbleds_state);
    return result;
  }

  pr_info("kbleds: loaded, control via /sys/kernel/kbleds/mask\n");
  return 0;
}

static void __exit kbleds_exit(void) {
  kbleds_sysfs_unregister(&kbleds_state);
  cancel_delayed_work_sync(&kbleds_state.work);
  kbleds_tty_release(&kbleds_state);
  pr_info("kbleds: unloaded\n");
}

module_init(kbleds_init);
module_exit(kbleds_exit);

MODULE_AUTHOR("penakelex");
MODULE_DESCRIPTION("Module 5 task 3: keyboard LEDs blinking via ioctl "
                   "controlled by sysfs mask");
MODULE_LICENSE("GPL");
