# Задание 4 (модуль 5): обмен информацией с userspace через chardev

Модуль `chardev` создаёт символьное устройство `/dev/chardev`. Через него можно
читать данные из буфера модуля и записывать туда свой текст.

## Что изменено по сравнению с LKMPG

Основа взята из примера LKMPG (`lab4/chardev.c`). На ядре 6.18 его код пришлось
доработать по нескольким пунктам.

Самое заметное - пример не скомпилировался бы как есть: в нём вызывается
`class_create(THIS_MODULE, DEVICE_NAME)`, а в современных ядрах у `class_create`
один аргумент. Здесь используется `class_create(DEVICE_CLASS_NAME)` и проверка
его результата через `IS_ERR`, то же самое для `device_create`.

В референсе `device_write` просто возвращал `-EINVAL` с сообщением
`"operation is not supported"`. Здесь реализована запись в общий с чтением
буфер размером 4096 байт в структуре `ChardevBuffer` (последний байт под
`\0`). Если записать строку короче предыдущей, старый хвост не остаётся -
длина данных сбрасывается до фактически записанного размера. Запись длиннее
4095 байт обрезается, и `write` возвращает фактически записанное число байт.
Одновременный доступ к буферу из разных процессов защищён мьютексом `lock`
в этой структуре.

В примере при чтении после конца текста выполнялось `*offset = 0`. На практике
это заставляет `cat` читать одно и то же сообщение по кругу. Чтение и запись
здесь сделаны через `simple_read_from_buffer` и `simple_write_to_buffer`: они
сами следят за `*offset` и ошибками `copy_*_user`, а в конце данных чтение
возвращает `0` (обычный EOF).

Устройство регистрируется через `alloc_chrdev_region` (major выделяется ядром
динамически) и `cdev_init`/`cdev_add`. В `struct file_operations` указано
`.owner = THIS_MODULE`, поэтому ручные `try_module_get`/`module_put` в
`open`/`release` не нужны. Права на `/dev/chardev` выставляются в `0666` через
callback `class->devnode`, чтобы читать и писать устройство можно было без
`sudo`. При загрузке проверяются все коды возврата, при сбое уже созданные
части освобождаются через вспомогательные функции очистки. При выгрузке
вызываются `device_destroy`, `class_destroy`, `cdev_del` и
`unregister_chrdev_region` - после этого файла `/dev/chardev` больше нет.

Лицензия модуля `GPL`, потому что `device_create`, `device_destroy` и
`class_destroy` экспортируются как `EXPORT_SYMBOL_GPL`.

## Сборка

```bash
make -C module5 04 # результат: module5/04/build/chardev.ko
```

## Проверка вручную

Из корня репозитория (`eltex-practices`). Читать и писать `/dev/chardev` можно
без `sudo`:

```bash
make load-04

ls -l /dev/chardev
grep chardev /proc/devices
lsmod | grep chardev

cat /dev/chardev

echo "Hello from userspace" > /dev/chardev
cat /dev/chardev
echo "Second message via pipe" | tee /dev/chardev
cat /dev/chardev

sudo dmesg | tail -n 10

make unload-04
ls -l /dev/chardev # устройства больше нет: No such file or directory
sudo dmesg | tail -n 5
```

## Тесты

Без root `make test` проверяет сборку, `vermagic` и метаданные `modinfo`.
Интеграционный тест (`tests/test_chardev.sh`, запуск с `sudo`) проверяет права
узла, начальное сообщение и запись/чтение, запись от обычного пользователя
(`setpriv` с UID/GID `65534`), обрезку записи в 5000 байт до 4095 и удаление
`/dev/chardev` после `rmmod`.

Из корня репозитория:

```bash
make -C module5/04 test
make -C module5/04 test-integration
make -C module5/04 clean
```

## Скриншоты работы

На первом скриншоте загрузка модуля, узел `/dev/chardev` с правами `crw-rw-rw-`,
запись в `/proc/devices` (major 239 выделился ядром автоматически), чтение
начального текста и обмен своими строками без `sudo`:

![Загрузка chardev и обмен данными](screenshots/load_and_rw.png)

На втором - модуль в `lsmod` и выгрузка (`make unload-04`): после `rmmod` файл
`/dev/chardev` больше не существует, а в `dmesg` появляется `chardev: unloaded`:

![Выгрузка chardev и удаление узла устройства](screenshots/unload.png)
