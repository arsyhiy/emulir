# ⚡ Quick Start

## Установка и запуск

```bash
cd /home/arsyhiy/retropc
./build/8080-computer
```

Если ещё не собрано:
```bash
cd build && cmake .. && make
./8080-computer
```

---

## Первые шаги

### 1️⃣ Вывод текста

```
> PRINT "Hello, World!"
Hello, World!
>
```

### 2️⃣ Загрузка программы

```
> LOAD "programs/hello.txt"
> RUN
```

### 3️⃣ Очистка экрана

```
> CLEAR
>
```

### 4️⃣ Справка

```
> HELP
```

### 5️⃣ Выход

```
> EXIT
```

---

## Интерфейс

| Действие | Результат |
|----------|-----------|
| **Печать** | Символы добавляются в строку |
| **Enter** | Выполнить команду |
| **Backspace** | Удалить символ |
| **Ctrl+D** | Выход |

---

## Доступные команды

```
PRINT "text"      — вывести текст на экран
LOAD "файл"       — загрузить программу
RUN               — запустить программу
RUN "файл"        — загрузить и запустить
CLEAR             — очистить экран
SYSTEM / SYS      — запустить машинный код
HELP              — справка
EXIT / QUIT       — выход
```

---

## Примеры программ

Создай `programs/my_program.txt`:
```
Line 1
Line 2
Line 3
```

Используй:
```
> LOAD "programs/my_program.txt"
> RUN
```

---

**Подробнее:** см. [USER_GUIDE.md](USER_GUIDE.md)
