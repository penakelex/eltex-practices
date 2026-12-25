# Задание 1 (модуль 5): Hello World

Модуль ядра Hello World для текущего ядра (`6.18.58.1-microsoft-standard-WSL2`).
Метаданные модуля отличаются от базового примера:

- `MODULE_DESCRIPTION("Custom Hello World kernel module for Eltex module 5 task 1")`
- `MODULE_AUTHOR("penakelex")`
- `MODULE_LICENSE("Custom Eltex Practice License")`

При загрузке в `dmesg` попадает строка `hello: module loaded`, при выгрузке -
`hello: module unloaded`.

## Сборка

Из корня репозитория (`eltex-practices`) выполняется `make module5`, из
каталога `module5/01` достаточно `make`. Готовый файл лежит в
`module5/01/build/hello.ko`.

## Загрузка и проверка

Из корня репозитория (`eltex-practices`):

```bash
make load-01
lsmod | grep hello
sudo dmesg | tail -n 5

make unload-01
sudo dmesg | tail -n 5

modinfo module5/01/build/hello.ko
```

Те же команды из каталога `module5/` выглядят как `make load-01` и
`make unload-01` (или `make -C module5 load-01` из корня репозитория).

## Тесты

Без `sudo` проверяется сборка, `vermagic` и наличие метаданных (`author`,
`description`, `license`):

Из корня репозитория:

```bash
make -C module5/01 test
make -C module5/01 clean
```

## Скриншоты работы

На первом скриншоте модуль в `lsmod`, строка `hello: module loaded` в `dmesg` и
метаданные из `modinfo` (`author`, `description`, `license`). На втором -
строка `hello: module unloaded` после выгрузки:

![Загрузка модуля hello](screenshots/load.png)

![Выгрузка модуля hello](screenshots/unload.png)

Строки про `taint kernel` и `module license 'Custom Eltex Practice License'
taints kernel` при загрузке нормальны: ядро ставит метку taint за сборку вне
своего дерева и за нестандартную строку лицензии. Работу и выгрузку модуля это
не мешает выполнять.
