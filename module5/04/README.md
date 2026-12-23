# Задание 4 по модулю 5: обмен информацией с userspace через chardev

Модуль ядра `chardev` регистрирует символьное устройство `/dev/chardev` и
обеспечивает двусторонний обмен данными с пользовательским пространством
через операции чтения и записи.

## Адаптация под ядро 6.18 и исправления референса

За основу взят пример из LKMPG (`lab4/chardev.c`). По сравнению с ним:

- **Актуальное API ядра 6.18** — `class_create` принимает **один** аргумент
  (`class_create(DEVICE_CLASS_NAME)`), в референсе передавалось два
  (`THIS_MODULE` и имя) — такой код на современном ядре не компилируется.
  Используется `struct file_operations` с `.owner = THIS_MODULE`, поэтому
  ссылка на модуль удерживается VFS автоматически (не нужны ручные
  `try_module_get`/`module_put` в `.open`/`.release`). `cdev` привязывается
  через `cdev_init`/`cdev_add`, а диапазон номеров устройств выделяется
  динамически через `alloc_chrdev_region` вместо фиксированного major.
- **Работающая запись (`write`)** — в референсе `device_write` просто возвращал
  `-EINVAL` (`"operation is not supported"`). Здесь реализованы и `read`, и
  `write` с общим буфером `message_buffer` (4096 байт, последний байт зарезервирован
  под NUL-терминатор). Запись из userspace сохраняется в модуле, чтение
  возвращает актуальное содержимое.
- **Корректный конец файла и `loff_t`** — в референсе при достижении конца
  строки `*offset` сбрасывался в `0`, что ломает EOF и заставляет `cat`
  зацикливаться. Здесь используются `simple_read_from_buffer` и
  `simple_write_to_buffer`, которые корректно работают с `*offset` и проверяют
  указатели `copy_*_user`. Чтение после конца данных возвращает `0` (EOF),
  хвост старого сообщения после записи более короткого не остаётся.
- **Проверка ошибок и очистка в обратном порядке** — проверяются коды возврата
  `alloc_chrdev_region`, `cdev_add`, `class_create` (`IS_ERR`) и `device_create`
  (`IS_ERR`); при сбое на любом шаге уже выделенные ресурсы освобождаются в
  обратном порядке через `goto`-метки. При выгрузке выполняются `device_destroy`,
  `class_destroy`, `cdev_del` и `unregister_chrdev_region` — `/dev/chardev`
  исчезает сразу (в вариантах без `cdev_del` остаются осиротевшие записи).
- **Удобный доступ и синхронизация** — узел `/dev/chardev` получает права `0666`
  через callback `class->devnode`, поэтому `echo` и `cat` работают без `sudo`.
  Буфер и его длина защищены мьютексом `message_lock`, размер буфера и права
  вынесены в именованные константы, все функции и переменные модуля — `static`.
- **Лицензия `GPL`** — используемые `device_create`, `device_destroy` и
  `class_destroy` экспортированы ядром только для GPL-модулей
  (`EXPORT_SYMBOL_GPL`).

## Поведение

- При загрузке буфер содержит строку `Hello from char device!\n`.
- `cat /dev/chardev` читает текущее содержимое буфера до конца.
- `echo "..." > /dev/chardev` или `... | tee /dev/chardev` заменяет содержимое
  буфера текстом userspace; следующее чтение возвращает именно его.
- Ввод длиннее `4095` байт в одной операции записи безопасно обрезается до
  `4095` байт (запись в уже заполненный буфер с того же `offset` возвращает
  `-ENOSPC`).

## Сборка

```bash
make -C module5 04
# результат: module5/04/build/chardev.ko
```

## Ручная проверка (для скриншотов)

Из корня проекта (чтение и запись в `/dev/chardev` работают без `sudo`):

```bash
make load-04

# Устройство появилось в /dev и в /proc/devices
ls -l /dev/chardev
grep chardev /proc/devices
lsmod | grep chardev

# Начальное сообщение
cat /dev/chardev

# Запись и чтение обратно (через перенаправление и через tee)
echo "Hello from userspace" > /dev/chardev
cat /dev/chardev
echo "Second message via pipe" | tee /dev/chardev
cat /dev/chardev

sudo dmesg | tail -n 10

make unload-04
ls -l /dev/chardev   # устройства больше нет: No such file or directory
sudo dmesg | tail -n 5
```

## Автоматический интеграционный тест

Скрипт `tests/test_chardev.sh` проверяет создание символьного устройства и его
права (`0666`), начальное чтение, запись/чтение, запись от непривилегированного
пользователя (`setpriv` под UID/GID `65534`, если доступен `setpriv`), безопасную
обрезку записи в 5000 байт до `4095` и исчезновение `/dev/chardev` при выгрузке
модуля:

```bash
make -C module5/04 test-integration
```

## Тесты и очистка без root

```bash
make -C module5/04 test    # проверка сборки .ko, vermagic и метаданных modinfo
make -C module5/04 clean   # удаление build/
```

## Скриншоты работы

Загрузка модуля (`make load-04`), права `crw-rw-rw-` у `/dev/chardev` и запись с
major `239` в `/proc/devices`: начальное чтение, запись через `>` и `tee` с
чтением обратно без `sudo`, модуль в `lsmod` и запись о создании устройства в
`dmesg`:

![Загрузка chardev и обмен данными](screenshots/load_and_rw.png)

Выгрузка модуля (`make unload-04`), отсутствие `/dev/chardev` после выгрузки и
сообщение `chardev: unloaded` в `dmesg`:

![Выгрузка chardev и удаление узла устройства](screenshots/unload.png)
