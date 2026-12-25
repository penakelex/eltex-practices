# Задание 3 (модуль 5): мигание лампочками клавиатуры через ioctl и sysfs

Модуль `kbleds` переключает светодиоды клавиатуры через ioctl `KDSETLED`, как в
примере `kbleds.c`, а маску мигания принимает через sysfs, по мотивам `sysfs.c`.

## Управление через sysfs

В `/sys/kernel/kbleds/` два файла:

- `mask` (права `0644`) - маска мигания от `0` до `7`. Биты совпадают с маской
  `KDSETLED`: `1` включает NumLock (первая лампочка), `2` - CapsLock (вторая),
  `4` - ScrollLock (третья), `7` - все три. Комбинации работают по битам
  (`3` - первые две, и так далее). Значение `0` останавливает мигание и
  возвращает лампочкам штатный режим отображения клавиш. Читать `mask` может
  любой пользователь, записывать - только root (через `sudo` или `tee`).
- `ioctl_status` (права `0444`, только чтение) - код возврата последнего вызова
  `KDSETLED`. Если там `0`, ядро приняло ioctl без ошибки.

Пока маска не равна `0`, раз в 500 мс (`BLINK_PERIOD_MS`) модуль по очереди
передаёт в `KDSETLED` саму маску и значение `RESTORE_LEDS` (`0xFF`). Числа больше
`7` переключают консоль в режим `LED_SHOW_FLAGS` (обычный режим индикаторов), а
маски `0..7` - в `LED_SHOW_IOCTL`. Из-за этого лампочки вспыхивают и гаснут, а
не светятся постоянно. Ввод, который не парсится как число или не входит в
`0..7`, отклоняется с `-EINVAL`.

## Отличия от примеров

В исходном примере `kbleds.c` мигание делалось внутри обработчика таймера, а
консольное устройство брались напрямую через `vc_cons[fg_console].d->port.tty`.
Обе конструкции заменены.

Во-первых, `vt_ioctl` для `KDSETLED` проверяет право через
`capable(CAP_SYS_TTY_CONFIG)` в контексте того, кто вызвал ioctl. Когда обработчик
таймера исполняется в softirq, `current` - это случайно прерванный процесс, у
которого может не быть этого права, и ioctl начинает сбоить с `-EPERM`.
Поэтому вместо `timer_list` используется `delayed_work`: он крутится в потоке
ядра с полными правами. Заодно `cancel_delayed_work_sync` безопасно останавливает
работу при выгрузке (в примере был небезопасный `del_timer`). Вызов ioctl
обёрнут в `tty_lock`/`tty_unlock`.

Во-вторых, в WSL2 виртуальная консоль `tty1` обычно никем не открыта, и указатель
`port.tty` равен `NULL` - пример упал бы при загрузке по NULL-указателю. Сначала
модуль пробует взять уже открытый tty через `tty_port_tty_get`, а если он не
открыт - открывает его сам через `tty_kopen_exclusive` и при выгрузке закрывает
через `tty_kclose` (для `tty_port_tty_get` ссылка отдаётся через `tty_kref_put`).
Функции `tty_kopen_exclusive` и `tty_kclose` помечены в ядре как
`EXPORT_SYMBOL_GPL`, поэтому лицензия модуля здесь `GPL`, а не своя.

В `sysfs.c` из примера файл при выгрузке не удалялся (`sysfs_remove_file` не
вызывался), а парсинг шёл через `sscanf(buf, "%du", ...)` - формат `%du` ищет в
строке букву `u` после числа. Здесь число читается через `kstrtoint`, строка
формируется через `sysfs_emit`, а атрибуты создаются и удаляются целиком группой
(`sysfs_create_group` и `sysfs_remove_group`). У `mask` права `0644`, а не
`0666`: ядро при компиляции запрещает файлы sysfs с правом записи для всех
(`VERIFY_OCTAL_PERMISSIONS`).

## Ограничение WSL2

В WSL2 нет физической клавиатуры как устройства ввода ядра:
`/proc/bus/input/devices` пуст, `/sys/class/leds` нет. Поэтому `KDSETLED`
выполняется и меняет внутреннее состояние индикаторов виртуального терминала, но
лампочки на клавиатуре ноутбука при этом видимо не моргают. На скриншотах это
подтверждается через `ioctl_status` (равен `0`) и интеграционный тест. Увидеть
мигание физически можно только на обычном Linux с реальной клавиатурой.

## Сборка

```bash
make -C module5 03 # результат: module5/03/build/kbleds.ko
```

## Проверка вручную

Из корня репозитория (`eltex-practices`). Запись в sysfs требует root, поэтому
используется `sudo tee`:

```bash
make load-03

echo 1 | sudo tee /sys/kernel/kbleds/mask
sleep 2
cat /sys/kernel/kbleds/mask /sys/kernel/kbleds/ioctl_status

echo 2 | sudo tee /sys/kernel/kbleds/mask
echo 4 | sudo tee /sys/kernel/kbleds/mask
echo 7 | sudo tee /sys/kernel/kbleds/mask
cat /sys/kernel/kbleds/mask

echo 9 | sudo tee /sys/kernel/kbleds/mask

echo 0 | sudo tee /sys/kernel/kbleds/mask
lsmod | grep kbleds
sudo dmesg | tail -n 10

make unload-03
sudo dmesg | tail -n 5
```

## Тесты

`make test` работает без `sudo` и проверяет собранный `.ko`. Скрипт
`tests/test_kbleds.sh` (цель `test-integration`) загружает модуль под `sudo`,
прогоняет маски `1, 2, 4, 7, 3, 6, 5` и после каждой проверяет чтение `mask` и
`ioctl_status == 0`, затем проверяет остановку через `0`, отказ на значениях
`-1`, `8`, `99` и строке `notanumber` и удаление `/sys/kernel/kbleds` при
выгрузке. На ядре `6.18.58.1-microsoft-standard-WSL2` все проверки проходят.

Из корня репозитория:

```bash
make -C module5/03 test
make -C module5/03 test-integration
make -C module5/03 clean
```

## Скриншоты работы

Загрузка модуля и запись масок `1`, `2`, `4`, `7`, а затем `0`. Значения
`mask` и `ioctl_status` читаются без `sudo`, а `9` вызывает ошибку
`Invalid argument`:

![Управление маской светодиодов через sysfs](screenshots/masks.png)

Модуль в `lsmod` и строки его загрузки в `dmesg`:

![Модуль в lsmod и записи загрузки в dmesg](screenshots/dmesg.png)

Выгрузка (`make unload-03`) и строка `kbleds: unloaded` в `dmesg`:

![Выгрузка модуля kbleds](screenshots/unload.png)
