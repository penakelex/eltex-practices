# Задание 1 по модулю 5: Hello World

Модуль ядра Hello World для текущей версии ядра
(`6.18.58.1-microsoft-standard-WSL2`). По сравнению с базовым примером
изменены метаданные модуля:

- `MODULE_DESCRIPTION("Custom Hello World kernel module for Eltex module 5 task 1")`
- `MODULE_AUTHOR("penakelex")`
- `MODULE_LICENSE("Custom Eltex Practice License")` — собственная лицензия
  (нестандартная строка лицензии помечает ядро флагом taint при загрузке,
  на загрузку и работу модуля это не влияет).

При загрузке модуль пишет в кольцевой буфер ядра `hello: module loaded`,
при выгрузке — `hello: module unloaded`.

## Сборка

Из корня проекта или из директории `module5/01`:

```bash
make
# или из корня: make module5
```

Результат: `module5/01/build/hello.ko`.

## Загрузка, проверка и выгрузка

Из корня проекта (или через `make -C module5 load-01` / `make -C module5 unload-01`):

```bash
# Загрузить модуль и проверить, что он появился в списке
make load-01
lsmod | grep hello
sudo dmesg | tail -n 5

# Выгрузить модуль и посмотреть сообщение об выгрузке
make unload-01
sudo dmesg | tail -n 5

# Метаданные собранного модуля
modinfo module5/01/build/hello.ko
```

## Скриншоты работы

Загрузка модуля (видны запись `hello` в `lsmod` и сообщение `hello: module loaded`
в `dmesg`):

![Загрузка модуля hello](screenshots/load.png)

Выгрузка модуля (сообщение `hello: module unloaded`):

![Выгрузка модуля hello](screenshots/unload.png)

Строки `taint kernel` и `module license 'Custom Eltex Practice License' taints kernel`
в `dmesg` ожидаемы: ядро помечает флагом taint модули, собранные вне дерева ядра
и имеющие нестандартную строку лицензии. На загрузку и выгрузку это не влияет.

## Тесты и очистка

```bash
make -C module5/01 test    # без root: проверяет сборку, vermagic, author/description/license
make -C module5/01 clean   # удаляет build/
```
