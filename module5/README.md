# Модуль 5: модули ядра Linux

Задания модуля по разработке модулей ядра Linux. Каждое задание лежит в своём
каталоге со своим `Makefile` и `README.md` (внутри есть команды проверки и
скриншоты запуска). Сборка всех заданий подключена к корневому `Makefile`
проекта, а общие правила сборки модулей ядра вынесены в `mk/kernel.mk` и
`mk/kmod.mk`.

| Задание | Что делает |
| ------- | ---------- |
| [`01/`](01/README.md) | Hello World с изменёнными метаданными |
| [`02/`](02/README.md) | Обмен с userspace через `proc` (`proc_comm`) |
| [`03/`](03/README.md) | Клавиатурные LED через ioctl с управлением из sysfs (`kbleds`) |
| [`04/`](04/README.md) | Обмен с userspace через символьное устройство (`chardev`) |
| [`05/`](05/README.md) | Обмен с userspace через netlink (`nl_exchange` и клиент `nl_client`) |
| [`06/`](06/README.md) | Фильтр исходящих пакетов по IPv4 через netfilter с чёрным списком в `proc` (доп. задание) |

## Сборка и инструменты

Сборка вызывает стандартный kbuild с выводом в каталог `build/` подмодуля
(`MO=...`), поэтому в `src/` не остаётся `.o` и прочих временных файлов.

При первой сборке Makefile сам скачивает в `third_party/` всё необходимое для
сборки модулей ядра (root не требуется). После клонирования репозитория сборка
работает сразу, без ручной установки пакетов:

- исходники ядра WSL2 под версию из `uname -r` с GitHub
  (`microsoft/WSL2-Linux-Kernel`), распакованные в
  `third_party/linux-wsl2-6.18.58.1/` (для другой версии ядра имя каталога
  отличается). Конфигурация берётся из `/proc/config.gz`, после чего выполняются
  `olddefconfig` и `modules_prepare`;
- утилиты `flex`, `bison`, `m4`, `libelf-dev` и `pahole` с библиотеками:
  пакеты скачиваются через `apt-get download` и распаковываются `dpkg -x` в
  `third_party/kbuild-tools/`.

`pahole` здесь критичен. Без него `olddefconfig` молча выключает
`CONFIG_DEBUG_INFO_BTF_MODULES`, в `struct module` пропадают четыре поля, и
`insmod` падает с `Invalid module format`: секция `.gnu.linkonce.this_module`
перестаёт совпадать по размеру с ядром.

При `CONFIG_MODVERSIONS=y` при загрузке проверяются CRC символов. Файл
`Module.symvers` генерируется скриптом `scripts/gen_module_symvers.py` из секций
`__versions` установленных модулей `/lib/modules/$(uname -r)/kernel/`.

Если `/lib/modules/$(uname -r)/build` содержит готовое дерево с `Makefile`,
используется оно. Путь можно переопределить вручную, например:
`make KDIR=/lib/modules/$(uname -r)/build`.

## Команды

Из корня репозитория:

```bash
make # собрать все модули проекта, включая module5
make module5 # собрать только module5
make test # тесты (для module5 - проверка .ko и vermagic без root)
make clean # очистить build/ всех модулей
```

Внутри `module5/`:

```bash
make # собрать все задания
make -C 01 # собрать задание 1 -> 01/build/hello.ko
make test # проверить собранные .ko (modinfo, vermagic, без root)
make load-01 # загрузить модуль (через sudo insmod)
make unload-01 # выгрузить модуль (через sudo rmmod)
```
