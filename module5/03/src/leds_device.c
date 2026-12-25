#include "kbleds_internal.h"

#include <linux/err.h>
#include <linux/kd.h>
#include <linux/kernel.h>
#include <linux/major.h>
#include <linux/tty.h>
#include <linux/tty_driver.h>
#include <linux/tty_port.h>
#include <linux/vt.h>
#include <linux/vt_kern.h>
#include <linux/console_struct.h>

static struct tty_struct *open_console_exclusive(const uint32_t index) {
  struct tty_struct *tty = tty_kopen_exclusive(MKDEV(TTY_MAJOR, index + 1));

  if (IS_ERR(tty)) {
    const int error = PTR_ERR(tty);

    pr_err("kbleds: cannot open console tty: %d\n", error);
    return NULL;
  }

  tty_unlock(tty);
  return tty;
}

int kbleds_leds_set(struct KbledsState *state, const int value) {
  if (state == NULL || state->tty == NULL) {
    return -ENODEV;
  }

  struct tty_struct *const tty = state->tty;
  int result = -EIO;

  tty_lock(tty);

  if (tty->driver != NULL && tty->driver->ops != NULL &&
      tty->driver->ops->ioctl != NULL) {
    result = tty->driver->ops->ioctl(tty, KDSETLED, (unsigned long)value);
  }

  tty_unlock(tty);
  return result;
}

static int grab_existing_console(const uint32_t index,
                                 struct KbledsState *state) {
  struct tty_struct *const tty = tty_port_tty_get(&vc_cons[index].d->port);

  if (tty == NULL) {
    return -ENODEV;
  }

  state->tty = tty;
  state->tty_kopened = false;
  return 0;
}

int kbleds_tty_acquire(struct KbledsState *state) {
  if (state == NULL) {
    return -EINVAL;
  }

  const uint32_t console_index = (uint32_t)fg_console;

  if (console_index >= MAX_NR_CONSOLES || vc_cons[console_index].d == NULL) {
    return -ENODEV;
  }

  if (grab_existing_console(console_index, state) == 0) {
    return 0;
  }

  struct tty_struct *const tty = open_console_exclusive(console_index);

  if (tty == NULL) {
    return -ENODEV;
  }

  state->tty = tty;
  state->tty_kopened = true;
  return 0;
}

void kbleds_tty_release(struct KbledsState *state) {
  if (state == NULL || state->tty == NULL) {
    return;
  }

  kbleds_leds_set(state, RESTORE_LEDS);

  if (state->tty_kopened) {
    tty_kclose(state->tty);
  } else {
    tty_kref_put(state->tty);
  }

  state->tty = NULL;
}
