# TRS-80 Style Emulator with BASIC

## Архитектура памяти

```
0x0000–0x2FFF: ROM
  ├── 0x0000–0x0FFF: Monitor/Bootstrap
  └── 0x1000–0x2FFF: BASIC интерпретатор

0x3000–0x7FFF: RAM (пользовательские программы)

0xF000–0xFFFF: Видеопамять (экран)
```

## Использование

```bash
./build/8080-computer
```

Эмулятор запускается в режиме BASIC интерпретатора:

```
TRS-80 HOME COMPUTER
READY

> _
```

## BASIC команды

| Команда | Описание |
|---------|---------|
| `PRINT text` | Вывести текст на экран |
| `? text` | Сокращение для PRINT |
| `LOAD "файл"` | Загрузить программу (адрес 0x3000) |
| `RUN` | Запустить загруженную программу |
| `RUN "файл"` | Загрузить и запустить |
| `SYSTEM` или `SYS` | Прыжок на машинный код (0x3000) |
| `CLEAR` или `CLS` | Очистить экран |
| `HELP` | Показать справку |
| `EXIT` или `QUIT` | Выход из эмулятора |

## Примеры

### Простой вывод текста
```basic
> PRINT "Hello, World!"
Hello, World!

> PRINT "TRS-80 Computer"
TRS-80 Computer
```

### Загрузка программы
```basic
> LOAD "programs/example.bin"
LOADING programs/example.bin
PROGRAM LOADED AT 0x3000

> RUN
RUNNING...
PROGRAM STOPPED
```

### Быстрая загрузка и запуск
```basic
> RUN "programs/example.bin"
LOADING programs/example.bin
PROGRAM LOADED AT 0x3000
RUNNING...
PROGRAM STOPPED
```

## Файловая структура

```
src/
├── bootstrap.cpp/hpp       # ROM инициализация
├── basic.cpp/hpp           # BASIC интерпретатор
├── text_screen.cpp/hpp     # Текстовый экран (ASCII)
├── main.cpp                # SDL2 UI + главный цикл
└── hardware/
    ├── machine.*           # Виртуальный компьютер (контроллер)
    ├── bus.*               # Шина памяти/портов
    ├── video/              # Видеоконтроллер
    ├── cpu/                # 8080 процессор (заглушка)
    └── ...                 # Остальные компоненты

firmware/
├── boot/                   # Bootstrap ROMs
├── basic/                  # BASIC ROMs
└── monitor/                # Monitor ROMs

programs/
└── *.bin                   # Пользовательские программы
```

## ROM загрузка (будущее)

После имплементации CPU эмуляции:

```cpp
// В main.cpp:
machine.loadROM("firmware/bootstrap.rom", 0x0000);
machine.loadROM("firmware/basic.rom", 0x1000);
machine.powerOn();  // Начнёт выполняться код из 0x0000
```

## Следующие этапы

- [ ] 8080 CPU эмуляция (пока заглушка)
- [ ] Загрузка ROMs из файлов
- [ ] Текстовый рендеринг (ASCII → пиксели)
- [ ] Расширение BASIC команд (циклы, условия, функции)
- [ ] File picker GUI
- [ ] Кассета и дисковод эмуляция
