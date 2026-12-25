# Буферизация и архивация событий прокси-сервера (Вариант 10)

## 1. Условие задачи

Разработать программу на языке программирования C для приема, оперативной буферизации, очистки от дубликатов и периодической архивации событий (логов) прокси-сервера.

### Параметры варианта 10:
- **Уровень сложности:** 1 — базовый.
- **Формат входного сообщения:** `час:минута node requests errors`
- **Структура данных `Event`:** не более 5 полей (`h`, `m`, `node`, `requests`, `errors`).
- **Регламент архивации:** сброс буфера в архив происходит при истечении **60 минут** с момента первой записи в буфере **ИЛИ** при заполнении оперативного буфера на **90%** и более.
- **Правило удаления дубликатов:** запись считается дубликатом, если в рамках текущего буфера совпадают имя узла (`node`) и основной показатель нагрузки (`requests`).
- **Поиск и сортировка:** без дополнительного поиска и без дополнительной сортировки.
- **Дополнительное требование:** вывести итоговую статистику по количеству полученных сообщений, записей до фильтрации, отброшенных дубликатов и сохраненных в архив записей.

---

## 2. Алгоритм работы программы

1. **Инициализация:** Настраивается кодировка консоли (UTF-8), проверяется наличие входного файла `input.txt` (при его отсутствии автоматически создается файл с контрольным набором данных), очищается файл архива `archive.txt` и обнуляются счетчики статистики.
2. **Чтение и валидация (`readEvent`):** Из файла `input.txt` построчно считываются события. Проверяется соответствие формату и корректность диапазонов значений (`0 <= h <= 23`, `0 <= m <= 59`, `requests >= 0`, `errors >= 0`). Некорректные и пустые строки пропускаются.
3. **Накопление в буфере:** Валидное событие помещается в оперативный массив `buffer` (вместимостью `MAX_EVENTS = 100`).
4. **Проверка регламента (`shouldArchive`):** После каждого добавления проверяется условие архивации:
   - Заполнение буфера достигло `90%` (`count >= 90`);
   - **ИЛИ** разница во времени между первой (`buffer[0]`) и последней (`buffer[count - 1]`) записью с учетом возможного перехода через полночь составляет `>= 60` минут.
5. **Пакетная обработка (`processBuffer`):** При срабатывании регламента:
   - Вызывается функция `filterDuplicates`, которая переносит только уникальные события из `buffer` в чистый массив `archiveBuffer`.
   - Функция `writeArchive` дописывает очищенные записи из `archiveBuffer` в файл `archive.txt`.
   - Обновляются счетчики статистики, а оперативный буфер логически очищается (`count = 0`).
6. **Завершение и отчет:** После достижения конца файла `input.txt` остаток необработанных записей из буфера принудительно сбрасывается в архив. В консоль выводится итоговый отчет.

## 3. Реализация программы

Программа разбита на модульные функции без использования глобальных переменных:
- `toMinutes()` и `getTimeDiff()` — перевод времени в минуты и расчет интервала с учетом перехода через `00:00`.
- `readEvent()` — безопасное построчное чтение и валидация входных данных.
- `shouldArchive()` — проверка условий сброса буфера по времени и заполнению.
- `isDuplicate()` и `filterDuplicates()` — выявление и исключение дубликатов по полям `node` и `requests`.
- `writeArchive()` — сохранение очищенного пакета событий в выходной файл.
- `processBuffer()` — управление циклом очистки, записи и сброса счетчика буфера.
- `ensureInputFileExists()` — автоматическая генерация тестового файла `input.txt` при первом запуске.

```c
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#define MAX_EVENTS 100
#define ARCHIVE_FILL_RATIO 0.90 // Заполнение буфера на 90%
#define TIME_LIMIT_MINUTES 60   // Интервал архивации 60 минут

// Структура Event (5 полей согласно варианту 10)
typedef struct {
    int h;
    int m;
    char node[64];
    int requests;
    int errors;
} Event;

// Объявления (прототипы) функций, используемых в программе
int toMinutes(int h, int m);
int getTimeDiff(Event first, Event current);
int readEvent(FILE* in, Event* ev);
int shouldArchive(const Event buffer[], int count, int maxEvents);
int isDuplicate(Event a, Event b);
int filterDuplicates(const Event buffer[], int count, Event archiveBuffer[]);
int writeArchive(const char* filename, const Event archiveBuffer[], int archiveCount);
void processBuffer(Event buffer[], int* count, const char* archiveFile,
    int* totalBeforeFilter, int* totalDuplicates, int* totalArchived);
void ensureInputFileExists(const char* filename);

int main() {
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);

    const char* inputFile = "input.txt";
    const char* archiveFile = "archive.txt";

    ensureInputFileExists(inputFile);

    FILE* in = fopen(inputFile, "r");
    if (!in) {
        printf("Ошибка: не удалось открыть входной файл %s\n", inputFile);
        return 1;
    }

    FILE* clearOut = fopen(archiveFile, "w");
    if (clearOut) fclose(clearOut);

    Event buffer[MAX_EVENTS];
    int count = 0;

    int totalReceived = 0;
    int totalBeforeFilter = 0;
    int totalDuplicates = 0;
    int totalArchived = 0;

    Event current;
    while (readEvent(in, &current)) {
        totalReceived++;

        if (count < MAX_EVENTS) {
            buffer[count++] = current;
        }

        if (shouldArchive(buffer, count, MAX_EVENTS)) {
            processBuffer(buffer, &count, archiveFile,
                &totalBeforeFilter, &totalDuplicates, &totalArchived);
        }
    }

    if (count > 0) {
        processBuffer(buffer, &count, archiveFile,
            &totalBeforeFilter, &totalDuplicates, &totalArchived);
    }

    fclose(in);

    printf("=== Отчет по архивации (Вариант 10) ===\n");
    printf("Получено сообщений: %d\n", totalReceived);
    printf("Записей до фильтрации: %d\n", totalBeforeFilter);
    printf("Удалено дубликатов: %d\n", totalDuplicates);
    printf("Записано в архив: %d\n", totalArchived);

    return 0;
}

// Перевод времени в минуты с начала суток
int toMinutes(int h, int m) {
    return h * 60 + m;
}

// Вычисление разницы времени с учетом перехода через полночь
int getTimeDiff(Event first, Event current) {
    int t1 = toMinutes(first.h, first.m);
    int t2 = toMinutes(current.h, current.m);
    if (t2 >= t1) {
        return t2 - t1;
    }
    return (1440 - t1) + t2; // 1440 минут в сутках
}

// Чтение и разбор одного сообщения из файла с проверкой корректности
int readEvent(FILE* in, Event* ev) {
    char line[256];
    while (fgets(line, sizeof(line), in) != NULL) {
        if (line[0] == '\n' || line[0] == '\r') continue;

        int parsed = sscanf(line, "%d:%d %63s %d %d",
            &ev->h, &ev->m, ev->node, &ev->requests, &ev->errors);

        if (parsed == 5 &&
            ev->h >= 0 && ev->h <= 23 &&
            ev->m >= 0 && ev->m <= 59 &&
            ev->requests >= 0 && ev->errors >= 0) {
            return 1;
        }
    }
    return 0;
}

// Проверка регламента архивации: прошло >= 60 мин ИЛИ буфер заполнен >= 90%
int shouldArchive(const Event buffer[], int count, int maxEvents) {
    if (count == 0) return 0;

    int fillCond = (count >= (int)(maxEvents * ARCHIVE_FILL_RATIO));
    int timeCond = (getTimeDiff(buffer[0], buffer[count - 1]) >= TIME_LIMIT_MINUTES);

    return timeCond || fillCond;
}

// Проверка на дубликат: совпадают node и основной показатель (requests)
int isDuplicate(Event a, Event b) {
    return (strcmp(a.node, b.node) == 0) && (a.requests == b.requests);
}

// Фильтрация дубликатов из исходного буфера в archiveBuffer
int filterDuplicates(const Event buffer[], int count, Event archiveBuffer[]) {
    int archiveCount = 0;

    for (int i = 0; i < count; i++) {
        int duplicateFound = 0;
        for (int j = 0; j < archiveCount; j++) {
            if (isDuplicate(buffer[i], archiveBuffer[j])) {
                duplicateFound = 1;
                break;
            }
        }
        if (!duplicateFound) {
            archiveBuffer[archiveCount++] = buffer[i];
        }
    }
    return archiveCount;
}

// Запись очищенного буфера в архивный файл
int writeArchive(const char* filename, const Event archiveBuffer[], int archiveCount) {
    if (archiveCount == 0) return 0;

    FILE* out = fopen(filename, "a");
    if (!out) return -1;

    for (int i = 0; i < archiveCount; i++) {
        fprintf(out, "%02d:%02d %s %d %d\n",
            archiveBuffer[i].h, archiveBuffer[i].m,
            archiveBuffer[i].node, archiveBuffer[i].requests,
            archiveBuffer[i].errors);
    }
    fclose(out);
    return archiveCount;
}

// Обработка накопленного буфера: фильтрация -> запись -> очистка
void processBuffer(Event buffer[], int* count, const char* archiveFile,
    int* totalBeforeFilter, int* totalDuplicates, int* totalArchived) {
    if (*count == 0) return;

    Event archiveBuffer[MAX_EVENTS];
    *totalBeforeFilter += *count;

    int cleanCount = filterDuplicates(buffer, *count, archiveBuffer);
    *totalDuplicates += (*count - cleanCount);

    int written = writeArchive(archiveFile, archiveBuffer, cleanCount);
    if (written > 0) {
        *totalArchived += written;
    }

    *count = 0;
}

// Создание тестового input.txt, если файл отсутствует
void ensureInputFileExists(const char* filename) {
    FILE* check = fopen(filename, "r");
    if (check) {
        fclose(check);
        return;
    }

    FILE* create = fopen(filename, "w");
    if (create) {
        fprintf(create, "10:00 proxy-eu-1 1500 2\n");
        fprintf(create, "10:15 proxy-eu-1 1500 5\n");
        fprintf(create, "10:30 proxy-us-2 2300 0\n");
        fprintf(create, "11:05 proxy-eu-1 1800 1\n");
        fprintf(create, "23:40 proxy-asia-1 900 3\n");
        fprintf(create, "00:10 proxy-asia-1 900 4\n");
        fprintf(create, "00:45 proxy-eu-1 2100 0\n");
        fclose(create);
        printf("Файл %s не был найден, поэтому создан автоматически с тестовыми данными.\n\n", filename);
    }
}
```

---

## 4. Результат работы программы

### Входные данные (`input.txt`):
```text
10:00 proxy-eu-1 1500 2
10:15 proxy-eu-1 1500 5
10:30 proxy-us-2 2300 0
11:05 proxy-eu-1 1800 1
23:40 proxy-asia-1 900 3
00:10 proxy-asia-1 900 4
00:45 proxy-eu-1 2100 0
```

### Содержимое выходного архива (`archive.txt`):
```text
10:00 proxy-eu-1 1500 2
10:30 proxy-us-2 2300 0
11:05 proxy-eu-1 1800 1
23:40 proxy-asia-1 900 3
00:45 proxy-eu-1 2100 0
```

### Вывод в консоль:
```text
=== Отчет по архивации (Вариант 10) ===
Получено сообщений: 7
Записей до фильтрации: 7
Удалено дубликатов: 2
Записано в архив: 5
```

---

## 5. Информация о разработчике

- **ФИО:** Московченко Никита
- **Группа:** бТИИ-262
- **Дисциплина:** Программирование на языке C / Курсовая работа (Вариант 10)
