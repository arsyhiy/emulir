
## Цель совместимости

Цель проекта — поддерживать растущий, проверяемый набор программ Altair 8800 через явные профили оборудования. Совместимость зависит не только от CPU: нужны подходящие RAM, serial-плата, загрузчик и для CP/M — именно тот дисковый контроллер и формат, под которые собран BIOS. Поэтому «большинство программ» будем оценивать по опубликованной матрице «программа + профиль + проверенный сценарий запуска», а не по наличию эмулятора 8080.

Текущий статус: Altair BASIC direct boot и serial bridge доступны; Burcon CP/M остаётся экспериментальным прототипом без подтверждённого CP/M prompt. План этапов и критерии: `plan.md`.

# Архитектура машины

```mermaid
flowchart LR
    Main["main.cpp"] --> Machine["altair::Machine"]

    subgraph Core["Системный блок"]
        Machine --> CPU["Intel 8080 CPU"]
        Machine --> Clock["SystemClock\n2 MHz"]
        Machine --> Power["PowerSupply"]
        Machine --> Panel["FrontPanel"]
        CPU <--> Bus["S-100 Bus\n8 slots"]
        Bus --> RAM["RAMCard\n0x3000–0xFFFF"]
        Bus --> ROM["ROMCard\nопционально\n0x0000–0x0FFF"]
        Bus --> UART["UARTCard\nports 0x50–0x51"]
    end

    subgraph Terminal["Терминальный контур"]
        UART <--> Bridge["SerialBridge\nTCP 127.0.0.1:8765"]
        Bridge <--> Teletyper["teletyper\nGUI"]
    end

    CLI["CLIFrontPanel"] <--> Bus
    Main --> CLI
    Main --> Bridge
```

Потоки данных:

- CPU обращается к памяти и портам через S-100 Bus.
- RAM и ROM обслуживают адресные циклы; UART обслуживает порты `0x50–0x51`.
- `SerialBridge` передаёт байты между UART эмулятора и `teletyper` по TCP.
- `CLIFrontPanel` выполняет команды examine/deposit/load/status через ту же шину.



## Замечание о запуске BASIC

Загрузка 4K BASIC через команду панели `l` в уже работающую legacy-конфигурацию не эквивалентна запуску Altair-профиля: процессор уже исполняет код, а legacy ROM/RAM и UART имеют другую карту. Для образа `4kbas32.bin` используйте `--bootwith` при старте — это загружает его в RAM до запуска CPU, выбирает 88-SIO на `0x00/0x01` и устанавливает sense switches в `0x00`.

Поведение образа 4K BASIC и его serial status описаны в [разборе 4K BASIC](https://github.com/wixette/8800-simulator/blob/master/docs/ms-basic-4k.md).

## Запуск Altair BASIC напрямую из RAM

Профиль `--bootwith` загружает образ в RAM по `0x0000` до запуска CPU. Для 4K-образа он использует 4 КБ RAM и MITS 88-SIO на `0x00/0x01`; для 8K-образа — 8 КБ RAM и 88-2SIO на `0x10/0x11`. Sense switches установлены в `0x00` для 4K и `0x38` для 8K.

```sh
./build/8080-computer --bootwith altsw/4kbas32.bin
```

Подключите teletyper к `127.0.0.1:8765`. На startup BASIC последовательно задаёт `MEMORY SIZE?`, `TERMINAL WIDTH?`, `WANT SIN?`; нажмите Enter, Enter, затем `Y` или `N`. Терминал передаёт строки в верхнем регистре с CR; 88-SIO очищает bit 7 у входных и выходных символов.

Без `--bootwith` сохраняется прежний профиль: RAM `0x3000–0xFFFF`, ROM firmware BASIC `0x0000–0x0FFF`, UART `0x50/0x51`.

## Запуск 8K BASIC

```sh
./build/8080-computer --bootwith altairbasic/8kbas.bin
```

Для этого профиля автоматически включаются 8 КБ RAM, 88-2SIO на `0x10/0x11` и sense switch `0x38`, как ожидает образ 8K. Подключите `teletyper` к `127.0.0.1:8765` после старта.

## Burcon CP/M prototype

Есть экспериментальный запуск bootstrap и простая функциональная модель одного 88-DISK-привода:

```sh
cp burcon/cpm.dsk /tmp/cpm-burcon.dsk
./build/8080-computer --burcon /tmp/cpm-burcon.dsk
```

Профиль загружает `burcon/dbl.bin` (ровно 256 байт) по адресу `0xFF00`, запускает 8080 с этого адреса, выделяет 64 КБ RAM, подключает диск и UART 2SIO на I/O `0x10/0x11`. Контроллер диска использует порты 8080 `0x08`–`0x0A` (документация MITS/SIMH называет их octal 10–12) и принимает raw-образ не меньше 77×32×137 = 337 568 байт. Исходный `burcon/cpm.dsk` имеет 337 664 байта; хвост образа не обрезается. Запись ведётся непосредственно в файл образа, поэтому для опытов используйте его копию.

Для TCP-консоли подключите предоставленный teletyper:

```sh
~/teletyper/altair-teletyper -h 127.0.0.1 -p 8765
```

`altair-teletyper` отправляет печатный ввод заглавными ASCII-символами с CR и передаёт `/send FILE` как сырые байты UART. Такое raw-передавание не является загрузчиком paper tape. Для телетайпера на Python можно использовать `python3 ~/teletyper/teletyper.py`.

Проверка с `altair-teletyper`: TCP-подключение к bridge успешно, но вывод CP/M не появился. Также проверка TCP bridge после исправления UART не получила ни одного байта; следовательно, причина может быть раньше передачи в телетайпер (bootstrap/BIOS/88-DISK), а не только в окне teletyper. Запуск профиля сам по себе не доказывает загрузку CP/M. 88-LPC на `0x02` не реализован.

**Это прототип, не подтверждённая совместимость Burcon CP/M.** Нужно сначала добиться контрольного вывода из тестовой 8080-программы через `OUT 0x11`, затем проверить boot bootstrap и только после этого диагностировать CP/M BIOS. Дисковая модель остаётся упрощённой; 88-LPC отсутствует. `sysgen.dsk` не проверялся.

Узкий тест контроллера:

```sh
ctest --test-dir build -R burcon-dcd-test --output-on-failure
```

Детали известных ограничений и оставшихся проверок: `plan.md` → **Целевой сценарий: Burcon CP/M 2.2**.


