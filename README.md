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