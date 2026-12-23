# Eltex Practices

Репозиторий с практическими заданиями по Eltex.

## Структура проекта

- `module1/` — практики по Linux (работа с командной строкой, bash-скрипты, системные утилиты).
- `module2/` — практики по программированию на C под Linux (модули, Makefile-фрагменты, CLI-приложения).
- `module3/` — практики по системному программированию: процессы, IPC, сокеты.
- `module5/` — практики по разработке модулей ядра Linux (kbuild, исходники и
  инструменты загружаются автоматически в `third_party/`).
- `scripts/` — общие Git-хуки (pre-commit, pre-push).
- `.github/workflows/` — конфигурация CI.

## Сборка

```sh
make          # собрать все модули
make test     # запустить все тесты
make clean    # очистить артефакты сборки
```

## Запуск приложений

```sh
make run-calculator
make run-phonebook
make run-phonebook-static
make run-permissions
make run-packet_router
make run-priority_queue

make run-01              ARGS="file1.txt file2.txt"
```

Полный список целей `run-*` — в корневом `Makefile`.

Для модулей ядра (`module5`) сборка идёт в `build/` через kbuild, а загрузка
и выгрузка выполняются через `sudo` (подробности в `module5/README.md`):

```sh
make module5          # собрать модули ядра пятого модуля
make -C module5 test  # проверить собранные .ko без root
make load-01          # загрузить модуль задания 1
make unload-01        # выгрузить модуль задания 1
make load-02          # загрузить модуль задания 2 (proc)
make unload-02        # выгрузить модуль задания 2
make load-03          # загрузить модуль задания 3 (LED)
make unload-03        # выгрузить модуль задания 3
make load-04          # загрузить модуль задания 4 (chardev)
make unload-04        # выгрузить модуль задания 4
make load-05          # загрузить модуль задания 5 (netlink)
make unload-05        # выгрузить модуль задания 5
make load-06          # загрузить доп. модуль 6 (netfilter IPv4)
make unload-06        # выгрузить доп. модуль 6
```

Скриншоты загрузки и выгрузки модуля задания 1 приведены в
[`module5/01/README.md`](module5/01/README.md#скриншоты-работы).

## Форматирование

```sh
make format         # переформатировать все .c/.h
make format-check   # проверить форматирование (для CI)
```

Стиль задан `.clang-format`. Компилятор — `clang`, стандарт — C23.
