# TRS-80 Home Computer Emulator

Минимальный прототип TRS-80 style домашнего компьютера на базе Intel 8080.

## Возможности v0.1

✅ **BASIC интерпретатор** — встроенный с поддержкой:
- `PRINT` / `?` — вывод текста
- `LOAD "файл"` — загрузка программ в RAM (адрес 0x3000)
- `RUN` — запуск программы
- `RUN "файл"` — загрузка и запуск в одной команде
- `CLEAR` — очистка экрана
- `HELP` — справка
- `EXIT` — выход

✅ **Архитектура памяти TRS-80 style:**
- ROM (0x0000–0x2FFF): Bootstrap + BASIC
- RAM (0x3000–0xEFFF): Пользовательские программы
- Video RAM (0xF000–0xFFFF): Экран

✅ **Текстовый экран** — 64×16 символов ASCII

✅ **SDL2 окно** — интеграция для будущего (пока используется консоль)

## Сборка

```bash
cd /home/arsyhiy/retropc
mkdir -p build && cd build
cmake ..
make
```

Результат: `./build/8080-computer`

## Использование

```bash
./build/8080-computer
```

Вы попадёте в BASIC REPL:

```
TRS-80 HOME COMPUTER
READY

> _
```

## Примеры команд

```basic
> HELP
TRS-80 BASIC COMMANDS:
  PRINT text          - Print text
  LOAD "filename"     - Load program
  RUN                 - Run program
  ...

> PRINT "Hello, World!"
Hello, World!

> LOAD "programs/example.bin"
LOADING programs/example.bin
PROGRAM LOADED AT 0x3000

> RUN
RUNNING...
PROGRAM STOPPED

> EXIT
Goodbye!
```

## Структура проекта

```
src/
├── main.cpp                # SDL2 окно + главный loop
├── basic.cpp/hpp           # BASIC интерпретатор ★
├── text_screen.cpp/hpp     # Текстовый экран
├── bootstrap.cpp/hpp       # ROM инициализация
└── hardware/
    ├── machine.*           # Контроллер эмулятора
    ├── bus.*               # Шина памяти/портов
    ├── cpu/                # 8080 (заглушка)
    ├── video/              # Видеоконтроллер
    ├── memory/             # RAM/ROM
    └── ...                 # I/O, Sound, Storage, Timer, ...

firmware/
├── boot/                   # Bootstrap ROMs (пусто)
├── basic/                  # BASIC ROMs (пусто)
└── monitor/                # Monitor ROMs (пусто)

programs/
└── *.bin                   # Пользовательские программы
```

## Следующие шаги

### Обязательно
1. **Имплементировать 8080 CPU** (`src/hardware/cpu/cpu.cpp`)
   - Использовать `third_party/8080/i8080.h` (Superzazu 8080 эмулятор)
   - Инициализировать callbacks для памяти и портов

2. **Создать ROM образы**
   - `firmware/bootstrap.bin` — инициализация (100–200 байт кода 8080)
   - `firmware/basic.bin` — BASIC интерпретатор (или использовать встроенный)

### Опционально
- Текстовый рендеринг в пиксели (ASCII font → framebuffer)
- Расширение BASIC (циклы, переменные, функции)
- File picker GUI для загрузки программ
- Кассета/дисковод эмуляция
- Звук, таймеры

## Технические детали

### Память
| Адрес | Назначение | Размер |
|-------|-----------|--------|
| 0x0000–0x2FFF | ROM (Bootstrap + BASIC) | 12 KБ |
| 0x3000–0xEFFF | RAM (программы пользователя) | 48 KБ |
| 0xF000–0xFFFF | Video RAM | 4 KБ |

### Порты I/O
| Порт | Назначение |
|------|-----------|
| 0x00 | Клавиатура статус |
| 0x01 | Клавиатура данные |
| 0x10 | Видео контроль |
| 0x20 | Хранилище команды |
| 0x30 | Таймер |
| 0x40 | Звук |

## Лицензия

MIT License — смотрите `LICENSE`
