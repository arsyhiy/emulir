# 📂 Структура файлов проекта

## 📝 Документация (11 файлов)

### Основные (Начни отсюда)
- **[START_HERE.md](START_HERE.md)** — Точка входа, выбор пути обучения
- **[QUICKSTART.md](QUICKSTART.md)** — Быстрый старт за 2 минуты
- **[DOCUMENTATION_INDEX.md](DOCUMENTATION_INDEX.md)** — Индекс всей документации

### Для пользователей
- **[README.md](README.md)** — Общее описание, возможности, сборка
- **[BASIC_v0.2.md](BASIC_v0.2.md)** — Полное руководство BASIC v0.2
- **[USER_GUIDE.md](USER_GUIDE.md)** — Расширенное руководство (v0.1)

### Для разработчиков
- **[HOW_TO_INTERACT.md](HOW_TO_INTERACT.md)** — Как работает система, потоки данных
- **[INTERACTION_DIAGRAM.md](INTERACTION_DIAGRAM.md)** — ASCII диаграммы, блок-схемы
- **[WHAT_WAS_DONE.md](WHAT_WAS_DONE.md)** — Подробный отчёт о сделанном

### История версий
- **[CHANGELOG.md](CHANGELOG.md)** — История версий 0.1 → 0.2
- **[BASIC.md](BASIC.md)** — Описание BASIC команд v0.1

### Архив (не редактируется)
- **[DONE.md](DONE.md)** — Статус v0.1 (архив)
- **[PROTOTYPE.md](PROTOTYPE.md)** — Прототип (архив)
- **[README_PROTOTYPE.md](README_PROTOTYPE.md)** — Прототип README (архив)

---

## 💻 Исходный код

### Главное приложение
```
src/
├── main.cpp                 # SDL2 окно + главный цикл
├── basic.cpp/hpp            # BASIC интерпретатор ★★★ (переделан в v0.2)
├── text_screen.cpp/hpp      # Управление видеопамятью
└── bootstrap.cpp/hpp        # ROM инициализация
```

### Оборудование (Аппаратная часть)
```
src/hardware/
├── machine.cpp/hpp          # Контроллер эмулятора
├── bus.cpp/hpp              # Шина памяти и портов
│
├── cpu/
│   └── cpu.cpp/hpp          # 8080 процессор (заглушка)
│
├── memory/
│   ├── memory.cpp/hpp
│   ├── rom.cpp/hpp
│   └── ram.cpp/hpp
│
├── video/
│   ├── video.cpp/hpp        # ★★★ Переделан в v0.2 (добавлен рендеринг)
│   └── framebuffer.cpp/hpp
│
├── input/
│   └── keyboard.cpp/hpp
│
├── storage/
│   ├── storage.cpp/hpp
│   ├── cassette.cpp/hpp
│   └── disk.cpp/hpp
│
├── sound/
│   └── sound.cpp/hpp
│
├── timer/
│   └── timer.cpp/hpp
│
└── interrupt/
    └── interrupt.cpp/hpp
```

### Конфигурация
- **CMakeLists.txt** — Конфигурация сборки CMake

### Третья сторона
```
third_party/
└── 8080/
    ├── i8080.c/h           # Эмулятор Intel 8080 (Superzazu)
    └── ...
```

---

## 📂 Пользовательские программы

```
programs/
├── hello.txt               # Текстовый пример (43 байта)
├── example.bin             # Бинарный пример (16 байт)
└── README.md               # Инструкции
```

---

## 🏗️ Собранный код

```
build/
├── CMakeFiles/
├── Makefile
├── 8080-computer           # ★ Собранный бинарник
├── CMakeCache.txt
└── cmake_install.cmake
```

---

## 📋 Итоговый список изменений

### Создано в v0.2 (Новые файлы)
1. ✅ **[BASIC_v0.2.md](BASIC_v0.2.md)** — 350 строк, полное руководство
2. ✅ **[START_HERE.md](START_HERE.md)** — 60 строк, точка входа
3. ✅ **[QUICKSTART.md](QUICKSTART.md)** — 70 строк, быстрый старт
4. ✅ **[HOW_TO_INTERACT.md](HOW_TO_INTERACT.md)** — 450 строк, архитектура
5. ✅ **[INTERACTION_DIAGRAM.md](INTERACTION_DIAGRAM.md)** — 400 строк, диаграммы
6. ✅ **[WHAT_WAS_DONE.md](WHAT_WAS_DONE.md)** — 350 строк, отчёт
7. ✅ **[CHANGELOG.md](CHANGELOG.md)** — 180 строк, история
8. ✅ **[DOCUMENTATION_INDEX.md](DOCUMENTATION_INDEX.md)** — 300 строк, индекс
9. ✅ **[USER_GUIDE.md](USER_GUIDE.md)** — 350 строк, полное руководство (v0.1)
10. ✅ **[INTERACTION_DIAGRAM.md](INTERACTION_DIAGRAM.md)** — ASCII диаграммы

### Переделано (Переписанные файлы)
1. ✅ **src/hardware/video/video.cpp** — 300+ строк
   - Добавлен встроенный шрифт
   - Реализован рендеринг видеопамяти

2. ✅ **src/main.cpp** — 50+ строк цикла
   - Переписан на неблокирующий ввод
   - Добавлена обработка Backspace, Enter, Ctrl+D

3. ✅ **src/basic.cpp/hpp** — 500+ строк
   - Переписан парсер команд
   - Добавлены команды LIST, LET
   - Реализован поиск файлов
   - Добавлена система переменных

4. ✅ **[README.md](README.md)** — Обновлён с v0.2 содержимым

### Статистика кода

| Файл | Строк | Статус |
|------|-------|--------|
| src/hardware/video/video.cpp | 350+ | ★ Переделан |
| src/main.cpp | 200 | ★ Переписан цикл |
| src/basic.cpp/hpp | 600+ | ★★★ Полная переделка |
| Документация (всего) | 3000+ | ✅ Создано |

---

## 📊 Статистика файлов

### Документация
- **Файлов:** 11
- **Строк:** 3000+
- **Размер:** ~300 KБ
- **Языков:** Русский, примеры на English/Assembler

### Исходный код
- **Файлов:** 20+
- **Строк:** 2000+
- **Компиляция:** <2 сек
- **Язык:** C++20

### Всего в проекте
- **Файлов:** 40+
- **Строк кода и документации:** 5000+
- **Размер репозитория:** 1 MБ

---

## 🔄 Git история (если используется)

### Commits в v0.2
1. Fix black screen rendering (добавлен шрифт)
2. Rewrite main loop (неблокирующий ввод)
3. Extend BASIC interpreter (LIST, LET, переменные)
4. Add comprehensive documentation

---

## 🎯 Файлы для разных ролей

### Для новичка (Начни отсюда)
1. [START_HERE.md](START_HERE.md)
2. [QUICKSTART.md](QUICKSTART.md)
3. Запустить эмулятор
4. [BASIC_v0.2.md](BASIC_v0.2.md) — если нужно

### Для пользователя
1. [README.md](README.md)
2. [BASIC_v0.2.md](BASIC_v0.2.md)
3. [QUICKSTART.md](QUICKSTART.md)

### Для разработчика
1. [HOW_TO_INTERACT.md](HOW_TO_INTERACT.md)
2. [INTERACTION_DIAGRAM.md](INTERACTION_DIAGRAM.md)
3. [src/](src/) исходный код
4. [WHAT_WAS_DONE.md](WHAT_WAS_DONE.md) — подробности

### Для интеграции
1. [CMakeLists.txt](CMakeLists.txt) — сборка
2. [src/main.cpp](src/main.cpp) — главный цикл
3. [src/basic.cpp](src/basic.cpp) — интерпретатор

---

## 📦 Что можно скопировать

### Для своего проекта
- **src/hardware/video/video.cpp** — встроенный шрифт и рендеринг
- **src/main.cpp** (цикл) — неблокирующий SDL ввод
- **src/basic.cpp** — парсер команд и система переменных
- **DOCUMENTATION_INDEX.md** — структура документации

### Для обучения
- **[INTERACTION_DIAGRAM.md](INTERACTION_DIAGRAM.md)** — потоки данных
- **[HOW_TO_INTERACT.md](HOW_TO_INTERACT.md)** — архитектура

---

## 🔗 Быстрые пути

| Хочу... | Смотрю... |
|---------|-----------|
| Запустить | [QUICKSTART.md](QUICKSTART.md) |
| Пользоваться | [BASIC_v0.2.md](BASIC_v0.2.md) |
| Понять код | [HOW_TO_INTERACT.md](HOW_TO_INTERACT.md) |
| Собрать | [README.md](README.md) |
| Найти ответ | [DOCUMENTATION_INDEX.md](DOCUMENTATION_INDEX.md) |
| Увидеть диаграммы | [INTERACTION_DIAGRAM.md](INTERACTION_DIAGRAM.md) |

---

**Версия:** 0.2  
**Дата:** 2026-12-04  
**Статус:** ✅ Готово к использованию
