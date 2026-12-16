# Как собрать CP/M-диск с файлом `HELLO.TXT` для Altair 8800

Пошаговая инструкция: от пустого образа до `B>TYPE HELLO.TXT` → `hello from linux`
в эмуляторе `8080-computer`.

---

## Что понадобится

| Инструмент | Зачем | Установка |
|---|---|---|
| `python3` | запуск `dskput.py` / `to_diskette.py` | уже есть |
| `cpmtools` (`mkfs.cpm`, `cpmcp`, `cpmls`) | работа с CP/M-образом | `sudo apt install cpmtools` |
| `8080-computer` | эмулятор Altair | уже собран в `~/emulir/build/` |
| `altair_teletyper` | терминал к эмулятору | уже собран в `~/teletyper/` |

Проверка:

```bash
which cpmcp cpmls mkfs.cpm
ls ~/emulir/build/8080-computer ~/teletyper/altair_teletyper
```

---

## Ключевая идея: два уровня образа

| Уровень | Размер | Кто работает | Что внутри |
|---|---|---|---|
| **Логический** CP/M-образ | `70 × 32 × 128 = 286 720 B` | `mkfs.cpm`, `cpmcp`, `cpmls` | каталог CP/M + данные файлов |
| **Физический** Altair-образ | `77 × 32 × 137 = 337 568 B` | эмулятор `8080-computer` | то же + фрейминг каждого сектора + 7 пустых дорожек |

Фрейминг одного сектора:

```
[0x80 + track] [0x0E 0xD2] [128 байт данных] [0xB7 0xC8 0xCD 0xA5 0x2B 0x00]
└─ 1 байт ──┘ └─ 2 байта ┘ └── 128 байт ──┘ └───────── 6 байт ─────────────┘
```

Порядок строгий:

```
mkfs.cpm  →  truncate  →  cpmcp  →  фрейминг  →  эмулятор
(логика)    (размер)     (файлы)    (Altair)     (запуск)
```

**Нельзя** запускать `cpmcp` на уже отфреймленном образе — он не найдёт каталог.

---

## Шаг 1. Формат `altair70` в `diskdefs`

Проверь, что `cpmtools` знает формат:

```bash
grep -A15 '^diskdef altair70' /etc/cpmtools/diskdefs ~/.cpmtools/diskdefs 2>/dev/null
```

Должно быть что-то вроде:

```
diskdef altair70
  seclen 128
  tracks 70
  sectrk 32
  blocksize 1024
  maxdir 256
  skew 1
  boottrk 6
  os 2.2
end
```

> **Важно**: `tracks 70` — именно 70, а не 8 или 77. Если у тебя
> `tracks 8` — `mkfs.cpm` создаст файл 32 768 B вместо 286 720 B
> (см. «Частые проблемы» ниже).

---

## Шаг 2. Создать логический CP/M-образ

```bash
cd ~/emulir
rm -f work.dsk work-altair.dsk

mkfs.cpm -f altair70 work.dsk
truncate -s $((70 * 32 * 128)) work.dsk
ls -l work.dsk
```

Ожидаемо: `286720` байт.

### Почему нужен `truncate`

`mkfs.cpm` создаёт только **boot + directory**-область (`6+2 = 8 дорожек`
= 32 768 B), а область данных не растягивает. Файл получается меньше
геометрии, и `cpmcp`/`dskput.py` падают на проверке размера. `truncate`
дотягивает файл до `70 × 32 × 128 = 286 720` (sparse, нули в конце).

Если `truncate` до `mkfs.cpm` — тоже вариант, порядок может быть любым,
лишь бы итог был `286 720`.

---

## Шаг 3. Создать файл `hello.txt`

```bash
printf 'hello from linux\n' > hello.txt
cat hello.txt
# hello from linux
```

---

## Шаг 4. Добавить файл и отфреймить в Altair

```bash
python3 dskput.py work.dsk hello.txt -o work-altair.dsk
```

Ожидаемый вывод:

```
Adding: hello.txt -> 0:HELLO.TXT

Created: work-altair.dsk  (337568 B, 77 trk, 137 B/sector framed)

CP/M directory:
0:
-rw-rw-rw-      17 Jan 01 1970  hello.txt
```

`dskput.py` делает три вещи:

1. `cpmcp -f altair70 work.dsk hello.txt 0:HELLO.TXT` — пишет корректный
   directory-entry в каталог CP/M;
2. оборачивает каждый 128-байтный сектор в Altair-фрейминг и добивает
   до 77 дорожек байтом `0xE5`;
3. печатает каталог (`cpmls -l`) для проверки.

Проверка размера:

```bash
ls -l work-altair.dsk
# -rw-r--r-- 1 arsyhiy arsyhiy 337568 ... work-altair.dsk
```

Первые байты:

```bash
xxd -l 32 work-altair.dsk
# 00000000: 800e d2e5 e5e5 e5e5 e5e5 e5e5 e5e5  ................
# 00000010: e5e5 e5e5 e5e5 e5e5 e5e5 e5e5 e5e5  ................
```

`80 0E D2` — заголовок сектора 0 дорожки 0, `E5` — пустой каталог
(сам `HELLO.TXT` лежит в каталоге на дорожке 6, где его разместил
`cpmcp` согласно `boottrk 6`).

---

## Шаг 5. Запустить эмулятор

Терминал 1:

```bash
cd ~/emulir
./build/8080-computer \
    --altair-cpm altsw/altcpm.dsk \
    --altair-disk1 work-altair.dsk
```

Терминал 2:

```bash
cd ~/teletyper
./altair_teletyper
```

В CP/M:

```
A>B:
B>DIR
HELLO  TXT : 1
B>TYPE HELLO.TXT
hello from linux
B>
```

Готово. Файл в образе, CP/M его видит и читает.

---

## Всё одной строкой

```bash
cd ~/emulir && \
rm -f work.dsk work-altair.dsk && \
mkfs.cpm -f altair70 work.dsk && \
truncate -s $((70 * 32 * 128)) work.dsk && \
printf 'hello from linux\n' > hello.txt && \
python3 dskput.py work.dsk hello.txt -o work-altair.dsk && \
./build/8080-computer \
    --altair-cpm altsw/altcpm.dsk \
    --altair-disk1 work-altair.dsk
```

---

## Файлы в проекте

| Файл | Назначение |
|---|---|
| `dskput.py` | **итоговый**: `cpmcp` + фрейминг + `cpmls`. Добавляет файлы в CP/M-образ и делает Altair-DSK |
| `to_diskette.py` | универсальный `raw → framed` конвертер (без CP/M). Для **готовых** CP/M-образов, например `rogue-game-70.dsk` |
| `altsw/altcpm.dsk` | загрузочный CP/M-диск для `--altair-cpm` (framed, 337 568 B) |
| `work.dsk` | логический CP/M-образ (286 720 B) — промежуточный |
| `work-altair.dsk` | физический Altair-образ (337 568 B) — скармливается эмулятору |

---

## Частые проблемы и решения

### `mkfs.cpm` создаёт 32 768 B вместо 286 720

**Причина**: `diskdef altair70` в `diskdefs` имеет `tracks 8` (или другой
маленький `tracks`), либо `cpmtools` подхватывает не ту запись.

**Решение**:
1. `grep -A15 '^diskdef altair70' /etc/cpmtools/diskdefs ~/.cpmtools/diskdefs`
2. Убедиться, что `tracks 70`, `sectrk 32`, `seclen 128`
3. Если запись неправильная — поправить (или удалить системную и
   добавить в `~/.cpmtools/diskdefs`, создав каталог `mkdir -p ~/.cpmtools`)
4. `rm work.dsk && mkfs.cpm -f altair70 work.dsk && truncate -s $((70*32*128)) work.dsk`

### `ERROR: work.dsk is 337568 bytes, expected 286720`

**Причина**: `cpmcp`/`dskput.py` запущен на **физическом** (framed) образе.

**Решение**: не запускать `cpmcp` на `work-altair.dsk`. Порядок —
`mkfs.cpm → truncate → cpmcp → фрейминг`. Если образ уже отфреймлен
и хочется добавить файл — сначала снять фрейминг (см. `to_diskette.py`
или скрипт ниже).

Снять фрейминг с `altsw/altcpm.dsk`, чтобы получить логический образ:

```bash
python3 - <<'PY'
from pathlib import Path
src = Path("altsw/altcpm.dsk").read_bytes()
assert len(src) == 77*32*137
raw = bytearray()
off = 0
for _ in range(77*32):
    raw += src[off+3 : off+3+128]
    off += 137
Path("work.dsk").write_bytes(raw[:70*32*128])
print("work.dsk:", 70*32*128, "bytes")
PY
```

### `cpmcp: can not create 00HELLO.TXT: file already exists`

**Причина**: `cpmcp` уже записывал `HELLO.TXT` в этот образ ранее
(например, после неудачной попытки).

**Решение**: пересоздать образ с нуля (`rm work.dsk && mkfs.cpm ... && truncate ...`).

### `Fatal error: Altair disk image is smaller than the 77x32x137-byte geometry`

**Причина**: эмулятору подсунули **логический** образ (286 720 B) или
любой другой файл меньше 337 568 B.

**Решение**: скормить `--altair-disk1` именно `work-altair.dsk` (337 568 B,
framed 77×32×137).

### `B>DIR` показывает пустой каталог / `NO FILE`

**Причина**: в образе нет корректного CP/M directory-entry (например,
файл добавлен «сырыми байтами» через `to_diskette.py` — как в первых
экспериментах с `hello-1t.dsk`).

**Решение**: добавить файл через `dskput.py` (внутри — `cpmcp`), а не
через ручную сборку CP/M-записи и не через `to_diskette.py`.

### `B>TYPE HELLO.TXT` → пусто

**Причина**: CP/M не находит файл **без расширения**, либо `DIR` пуст.

**Решение**: сначала `B>DIR` (виден ли `HELLO.TXT`), затем
`B>TYPE HELLO.TXT` с явным расширением.

Если `DIR` пуст — проверить, где лежит каталог в `work.dsk`:

```bash
python3 - <<'PY'
from pathlib import Path
raw = Path("work.dsk").read_bytes()
for track in range(70):
    for sector in range(32):
        off = (track*32 + sector) * 128
        e = raw[off:off+32]
        if e[0] <= 0x0F and e[0] != 0xE5:
            name = e[1:12]
            if all(0x20 <= b <= 0x7E for b in name) and any(b != 0x20 for b in name):
                print(f"track {track} sector {sector}: {name!r} "
                      f"RC={e[15]} blocks={list(e[16:32])}")
                raise SystemExit
print("no valid entries")
PY
```

Сравнить `track` с тем, что ждёт CP/M на `altsw/altcpm.dsk` (снять
фрейминг и поискать там первую валидную запись тем же скриптом).

### `cpmcp: unknown format altair70`

**Причина**: нет записи `altair70` в `diskdefs`.

**Решение**: добавить в `/etc/cpmtools/diskdefs` или `~/.cpmtools/diskdefs`:

```
diskdef altair70
  seclen 128
  tracks 70
  sectrk 32
  blocksize 1024
  maxdir 256
  skew 1
  boottrk 6
  os 2.2
end
```

(Проверить `maxdir`, `skew`, `boottrk` у рабочего `altsw/altcpm.dsk` —
они могут отличаться, но `tracks 70`, `sectrk 32`, `seclen 128` — обязательны.)

---

## Проверка совместимости `altsw/altcpm.dsk`

Прежде чем городить `altair70`, убедись, что система на A: ждёт именно
70-дорожечный B:. Снять фрейминг с `altsw/altcpm.dsk` и посмотреть
размер:

```bash
python3 - <<'PY'
from pathlib import Path
src = Path("altsw/altcpm.dsk").read_bytes()
assert len(src) == 77*32*137, len(src)
raw = bytearray()
off = 0
for _ in range(77*32):
    raw += src[off+3 : off+3+128]
    off += 137
print("logical size:", len(raw))
print("70-track match:", len(raw) == 70*32*128)
print("77-track match:", len(raw) == 77*32*128)
PY
```

- `70-track match: True` → всё ок, `altair70` подходит.
- `77-track match: True` → CP/M на A: ждёт **77** дорожек. Тогда нужен
  `diskdef altair77` с `tracks 77` и `dskput.py` вызывать с
  `-f altair77 --cpm-tracks 77 --total-tracks 77`.

---

## Полезные команды

```bash
# Добавить несколько файлов за раз
python3 dskput.py work.dsk hello.txt readme.md notes.txt -o work-altair.dsk

# Без итогового листинга каталога
python3 dskput.py work.dsk hello.txt -o work-altair.dsk -q

# Другой формат (если в diskdefs есть altair77)
python3 dskput.py work.dsk hello.txt \
    -f altair77 --cpm-tracks 77 --total-tracks 77 \
    -o work-altair.dsk

# Только фрейминг готового логического образа (без cpmcp)
python3 to_diskette.py work.dsk work-altair.dsk

# Показать каталог в логическом образе
cpmls -f altair70 -l work.dsk

# Показать каталог в готовом Altair-образе (нужно снять фрейминг)
# — см. скрипт выше, потом cpmls
```

---

## Что мы перепробовали и почему это не сработало

| Попытка | Результат | Причина |
|---|---|---|
| Положить `hello from linux` сырыми байтами в первый сектор | `B:DIR` → `NO FILE` | CP/M не считает сырые байты файлом — нет directory-entry |
| Вручную собрать 32-байтный CP/M directory-entry в Python | `B:DIR` → 64 пустых слота | не угадали DPB (OFF / skew / boottrk) конкретного CP/M |
| `to_diskette.py hello-1t.dsk hello-77t.dsk` | эмулятор грузится, `B:DIR` пуст | то же — нет CP/M-файла, только фрейминг |
| `cpmcp` на framed-образе (337 568 B) | `ERROR: expected 286720` | `cpmcp` работает только с логическим образом |
| `mkfs.cpm` без `truncate` | 32 768 B вместо 286 720 | `mkfs.cpm` не растягивает файл до полной геометрии |
| `dskput.py work.dsk hello.txt -o work-altair.dsk` | `B>TYPE HELLO.TXT` → `hello from linux` | **правильный путь**: `mkfs.cpm` + `truncate` + `cpmcp` + фрейминг |

---

## TL;DR

```bash
# 1. Проверить формат
grep -A15 '^diskdef altair70' /etc/cpmtools/diskdefs

# 2. Создать логический образ
cd ~/emulir
rm -f work.dsk work-altair.dsk
mkfs.cpm -f altair70 work.dsk
truncate -s $((70 * 32 * 128)) work.dsk     # 286720

# 3. Создать файл
printf 'hello from linux\n' > hello.txt

# 4. Добавить + отфреймить
python3 dskput.py work.dsk hello.txt -o work-altair.dsk   # 337568

# 5. Запустить эмулятор
./build/8080-computer \
    --altair-cpm altsw/altcpm.dsk \
    --altair-disk1 work-altair.dsk

# 6. В телетайпере:
#    A>B:
#    B>DIR
#    B>TYPE HELLO.TXT
#    hello from linux
```

Ключевое правило: **логический образ (286 720) → `cpmcp` → фрейминг (337 568) → эмулятор**.
Ни в коем случае не наоборот.
