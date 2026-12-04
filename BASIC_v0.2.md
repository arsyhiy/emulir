# 🎮 TRS-80 Emulator v0.2 — Расширенный BASIC интерпретатор

## ✨ Что нового в v0.2

Переделал BASIC интерпретатор с полноценной поддержкой работы с файлами:

✅ **Улучшенная работа с файлами**
- `LIST` — показывает все доступные программы в `programs/` папке
- Автоматический поиск файлов (.bin расширение опционально)
- Поддержка абсолютных путей и файлов в `programs/` папке
- Показывает размер файлов

✅ **Переменные**
- `LET VAR = "value"` — присваивание
- `PRINT $VAR` — использование (используй префикс $)

✅ **Удобный интерфейс**
- `HELP` — подробная справка с примерами
- Лучше обработка ошибок
- Поддержка сокращений команд

---

## 🚀 Быстрый старт

### Запуск
```bash
./build/8080-computer
```

### Первые шаги

```
> LIST
AVAILABLE PROGRAMS:

  1. example.bin (16 bytes)
  2. hello.txt (43 bytes)

> LOAD "hello.txt"
LOADING programs/hello.txt
PROGRAM LOADED AT 0x3000

> RUN
RUNNING (programs/hello.txt)
PROGRAM STOPPED
```

---

## 📖 Команды BASIC v0.2

### 📂 Работа с файлами

#### `LIST` — Список программ
```
> LIST
AVAILABLE PROGRAMS:

  1. example.bin (16 bytes)
  2. hello.txt (43 bytes)
  3. program.bin (1024 bytes)

Usage: LOAD "filename"
```

Показывает все файлы в папке `programs/` с размерами.

#### `LOAD "filename"` — Загрузить программу
```
> LOAD "hello.txt"
LOADING programs/hello.txt
PROGRAM LOADED AT 0x3000
FILE SIZE: 43 bytes
```

Поиск файлов работает так:
1. Точно как есть (`programs/hello.txt`)
2. В папке `programs/` с именем (`hello.txt` → `programs/hello.txt`)
3. С расширением `.bin` автоматически (`test` → `test.bin` → `programs/test.bin`)

#### `RUN [filename]` — Запустить программу

Без аргумента — запускает загруженную:
```
> RUN
RUNNING (programs/hello.txt)
PROGRAM STOPPED
```

С аргументом — загружает и запускает:
```
> RUN "example.bin"
LOADING programs/example.bin
PROGRAM LOADED AT 0x3000
RUNNING (programs/example.bin)
PROGRAM STOPPED
```

---

### 🖨️ Вывод

#### `PRINT "text"` — Вывести текст
```
> PRINT "Hello, World!"
Hello, World!
```

Выводит на экран и в видеопамять (0xF000).

#### `?` — Сокращение для PRINT
```
> ? "Quick print"
Quick print
```

#### `CLEAR` или `CLS` — Очистить экран
```
> CLEAR
SCREEN CLEARED
```

---

### 💾 Переменные

#### `LET VAR = "value"` — Присвоить переменную
```
> LET FILE = "hello.txt"
LET FILE = hello.txt

> LET NAME = "World"
LET NAME = World
```

#### `PRINT $VAR` — Использовать переменную
```
> LET FILE = "hello.txt"
> PRINT "Loading $FILE"
Loading hello.txt

> RUN $FILE
LOADING programs/hello.txt
...
```

**Важно:** используй префикс `$` для переменных в команде PRINT и RUN.

---

### 🔧 Система

#### `SYSTEM [address]` — Прыжок на машинный код
```
> SYSTEM
JUMPING TO 0x3000...
CPU RAN 100 STEPS

> SYSTEM 0x3000
JUMPING TO 0x3000...
```

#### `CPU STEP` — Выполнить одну инструкцию
```
> CPU STEP
CPU STEP EXECUTED
```

#### `CPU RUN N` — Выполнить N инструкций
```
> CPU RUN 50
CPU RAN 50 STEPS
```

---

### ℹ️ Справка

#### `HELP` или `H` — Полная справка
```
> HELP

╔════════════════════════════════════════╗
║  TRS-80 BASIC COMMANDS (v0.2)         ║
╚════════════════════════════════════════╝

FILE OPERATIONS:
  LIST                    - List available programs
  LOAD "filename"         - Load program from disk
  RUN                     - Run loaded program
  RUN "filename"          - Load and run program
  SYSTEM [address]        - Jump to machine code

OUTPUT:
  PRINT "text"            - Print text to screen
  ?                       - Shortcut for PRINT
  CLEAR                   - Clear screen

VARIABLES:
  LET VAR = "value"       - Assign variable
  PRINT $VAR              - Print variable (use $VAR)

DEBUG:
  CPU STEP                - Execute one CPU instruction
  CPU RUN N               - Execute N instructions

OTHER:
  HELP                    - Show this help
  EXIT                    - Exit emulator

EXAMPLES:
  > LIST
  > LOAD "hello.txt"
  > RUN
  > LET FILE = "programs/test.bin"
  > RUN $FILE
```

---

## 📚 Примеры использования

### Пример 1: Просмотр доступных программ
```
> LIST
AVAILABLE PROGRAMS:

  1. example.bin (16 bytes)
  2. hello.txt (43 bytes)

> LOAD "hello.txt"
LOADING programs/hello.txt
PROGRAM LOADED AT 0x3000
FILE SIZE: 43 bytes

> RUN
RUNNING (programs/hello.txt)
PROGRAM STOPPED
```

### Пример 2: Работа с переменными
```
> LET PROGRAM = "hello.txt"
LET PROGRAM = hello.txt

> PRINT "Current program: $PROGRAM"
Current program: hello.txt

> RUN $PROGRAM
LOADING programs/hello.txt
PROGRAM LOADED AT 0x3000
RUNNING (programs/hello.txt)
PROGRAM STOPPED
```

### Пример 3: Быстрая загрузка с автодополнением
```
> LOAD "example"
LOADING programs/example.bin
PROGRAM LOADED AT 0x3000
FILE SIZE: 16 bytes

> RUN
RUNNING (programs/example.bin)
PROGRAM STOPPED
```

Система автоматически добавляет расширение `.bin` и папку `programs/`.

### Пример 4: Прямой запуск с загрузкой
```
> RUN "test.bin"
LOADING programs/test.bin
PROGRAM LOADED AT 0x3000
RUNNING (programs/test.bin)
PROGRAM STOPPED
```

---

## 🎯 Поддерживаемые форматы файлов

| Расширение | Описание | Пример |
|-----------|---------|--------|
| `.txt` | Текстовые файлы | `LOAD "hello.txt"` |
| `.bin` | Бинарный код (8080) | `LOAD "program.bin"` |
| (без расширения) | Автоматически ищет `.bin` | `LOAD "test"` ищет `test.bin` |

---

## 🗂️ Структура файлов

Программы должны быть в папке `programs/`:

```
retropc/
├── programs/
│   ├── hello.txt          ← Текстовая программа
│   ├── example.bin        ← Бинарная программа
│   └── test.bin           ← Ещё одна программа
├── build/
│   └── 8080-computer      ← Эмулятор
└── ...
```

---

## 🚀 Создание своих программ

### Текстовая программа

Создай файл `programs/my_program.txt`:
```
This is my first program
It has multiple lines
Isn't this great?
```

Загрузи и запусти:
```
> LOAD "my_program.txt"
> RUN
```

### Бинарная программа (8080 машинный код)

Когда 8080 CPU будет готова, создавайте ассемблированный код:

```asm
; example.asm
START:
    MVI A, 0x41      ; Load 'A'
    OUT 0x01         ; Output to port 1
    HLT              ; Halt
```

Соберите:
```bash
8080-asm example.asm -o programs/example.bin
```

Запустите:
```
> LOAD "example.bin"
> SYSTEM
```

---

## ⌨️ Управление в SDL окне

| Действие | Результат |
|----------|-----------|
| **Печать** | Символы добавляются в строку ввода |
| **Enter** | Выполнить команду |
| **Backspace** | Удалить последний символ |
| **Ctrl+D** | Выход (EOF) |

---

## 🐛 Отладка

### Вывод в консоль
Все команды выводят результаты в консоль:

```bash
$ ./build/8080-computer
========================================
  TRS-80 HOME COMPUTER v0.2
  READY
  Type HELP for commands
========================================

> LIST
AVAILABLE PROGRAMS:

  1. hello.txt (43 bytes)
```

### Просмотр ошибок
```
> LOAD "nonexistent.txt"
FILE NOT FOUND: nonexistent.txt
AVAILABLE FILES:
  hello.txt
  example.bin

ERROR: FILE NOT FOUND
```

---

## 📊 Архитектура памяти

```
0x0000–0x2FFF: ROM (12 KБ)
  ├─ Monitor/Bootstrap
  └─ BASIC интерпретатор

0x3000–0xEFFF: RAM (48 KБ)
  └─ Загруженные программы
  
0xF000–0xFFFF: Видеопамять (4 KБ)
  └─ Экран 64×16 символов
```

---

## 🔄 Как это работает

1. **Пользователь вводит команду** в SDL окне
2. **BASIC интерпретатор парсит** команду
3. **Выполняется соответствующий метод** (LOAD, RUN, PRINT и т.д.)
4. **Результат пишется в видеопамять** (0xF000)
5. **Video::render() преобразует видеопамять** в пиксели
6. **SDL отображает** результат в окне

---

## ✅ Новые возможности v0.2

- ✅ Команда `LIST` для просмотра файлов
- ✅ Автоматический поиск файлов
- ✅ Поддержка переменных (`LET`/`$`)
- ✅ Лучшая обработка ошибок
- ✅ Расширенная справка с примерами
- ✅ Информация о размере файлов
- ✅ Сокращения команд

---

## 🚀 Следующие этапы

- [ ] Полноценная 8080 CPU эмуляция
- [ ] Расширение BASIC (IF/THEN, FOR/NEXT, GOSUB)
- [ ] Массивы и строки
- [ ] Функции и подпрограммы
- [ ] Сохранение программ
- [ ] Графический режим

---

**Версия:** 0.2  
**Дата:** 2026-12-04  
**Статус:** Расширенный BASIC интерпретатор с работой с файлами
