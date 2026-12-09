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



# forme 

 Чтобы он заработал, недостаточно просто загрузить файл:

 - Образ нужно поместить в RAM с адреса 0x0000. BASIC изменяет собственные байты, поэтому текущая ROM-плата для этого не годится: запись в неё игнорируется.
 - Нужно настроить карту памяти. Сейчас main.cpp ставит ROM по адресу 0x0000, а RAM — начиная с 0x3000. Команда панели l 4kbas.bin 0000 не заменит ROM: шина
   направит запись туда, а ROM-карта её отбросит.
 - Нужно согласовать последовательный интерфейс. Этот BASIC ожидает MITS 88-SIO на портах 0x00/0x01 с активным низким уровнем сигнала. В проекте UART сейчас
   подключён к 0x50/0x51 и использует другую логику статуса.
 - Нужны правильные переключатели запуска. BASIC проверяет sense switches через IN 0xFF. Сейчас такого устройства нет, и шина возвращает 0xFF; с этим
   значением BASIC может зависнуть при старте.
 - Нужен безопасный порядок запуска. Сейчас отдельный поток CPU сразу начинает исполнять адрес 0x0000. Для загрузки образа потребуется сначала подготовить
   память, затем сбросить CPU и запустить его с нулевого адреса.

 Подробности о поведении именно этого образа — портах, переключателях и загрузке — описаны в разборе 4K BASIC
 (https://github.com/wixette/8800-simulator/blob/master/docs/ms-basic-4k.md).

