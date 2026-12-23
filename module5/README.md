# Module 5: Модули ядра Linux

Практики по разработке модулей ядра Linux. Каждое задание — независимый
подмодуль со своим `Makefile`, `src/` и `README.md`. Подмодули подключают
общие фрагменты `mk/kernel.mk` и `mk/kmod.mk`, корневой Makefile проекта
собирает `module5` вместе с остальными модулями.

| Подмодуль | Тема | Статус |
| --------- | ---- | ------ |
| [`01/`](01/README.md) | Модуль ядра Hello World (со скриншотами запуска) | готово |
| [`02/`](02/README.md) | Обмен данными с userspace через `proc` (`proc_comm`, со скриншотами) | готово |
| [`03/`](03/README.md) | Мигание клавиатурными LED через ioctl с управлением из sysfs (`kbleds`, со скриншотами) | готово |
| [`04/`](04/README.md) | Обмен данными с userspace через символьное устройство (`chardev`, со скриншотами) | готово |
| [`05/`](05/README.md) | Обмен данными с userspace через `netlink` (`nl_exchange` + клиент, со скриншотами) | готово |
| [`06/`](06/README.md) | Фильтр исходящих пакетов по IPv4 через netfilter с чёрным списком в `proc` (доп. задание, со скриншотами) | готово |

## Сборка и инструменты

Сборка идёт через стандартный kbuild (`make -C $(KDIR) M=$(CURDIR) MO=$(abspath build) modules`),
все артефакты (`.o`, `.ko`, `Module.symvers`, `modules.order`) складываются
в `build/` внутри каталога подмодуля и не засоряют `src/`.

По аналогии с автоматической загрузкой Unity в `third_party/Unity`, при
первой сборке автоматически скачиваются (root не нужен):

- **Исходники ядра WSL2** под текущую версию `uname -r` с GitHub
  `microsoft/WSL2-Linux-Kernel` — в `third_party/linux-wsl2-6.18.58.1/`
  (суффикс каталога зависит от `uname -r` вашего ядра). Дерево настраивается
  конфигурацией `/proc/config.gz` (`olddefconfig`, `modules_prepare`).
- **Инструменты сборки kbuild** (`flex`, `bison`, `m4`, `libelf-dev`,
  `pahole`, `libdwarves1`, `libdw1t64`) — скачиваются через `apt-get download`
  и распаковываются `dpkg -x` в `third_party/kbuild-tools/` без
  `sudo apt install`. Утилита `pahole` обязательна: без неё `olddefconfig`
  отключает `CONFIG_DEBUG_INFO_BTF_MODULES`, из-за чего меняется размер
  `struct module` и `insmod` отказывается загружать модуль (`Invalid module format`).
- **`Module.symvers`** — при `CONFIG_MODVERSIONS=y` генерируется скриптом
  `scripts/gen_module_symvers.py` из секций `__versions` уже установленных
  модулей `/lib/modules/$(uname -r)/kernel/*.ko`, поэтому CRC символов и
  `vermagic` совпадают с запущенным ядром.

Если в `/lib/modules/$(uname -r)/build` есть готовое дерево заголовков
(`Makefile`), используется оно. Путь можно переопределить вручную, например:
`make KDIR=/lib/modules/$(uname -r)/build`.

## Команды

Из корня репозитория:

```bash
make                    # собрать все модули проекта, включая module5
make module5            # собрать только module5
make test               # тесты (для module5 — проверка .ko и vermagic без root)
make clean              # очистить build/ всех модулей
```

Внутри `module5/`:

```bash
make                    # собрать все задания
make -C 01              # собрать задание 1 -> 01/build/hello.ko
make test               # проверить собранные .ko (modinfo, vermagic, без root)
make load-01            # загрузить модуль (через sudo insmod)
make unload-01          # выгрузить модуль (через sudo rmmod)
```
