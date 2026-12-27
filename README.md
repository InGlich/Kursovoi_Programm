# Формирование и анализ архива событий инфраструктуры

**Вариант 27 — Брокер сообщений**

**Уровень сложности — 2 (средний)**

**Язык реализации — C (C11)**

## Описание проекта

Брокер сообщений передаёт данные между сервисами. Для анализа его работы используются сведения о количестве сообщений и задержке на каждом узле.

Программа автоматически читает события из текстового файла `input.txt`, преобразует их в структуры `Event` и накапливает в оперативном буфере. При архивации программа удаляет дубликаты, выполняет поиск событий по количеству сообщений, сортирует записи по задержке и сохраняет результат в `archive.txt`. После окончания чтения файла выводится итоговая статистика.

## Материалы проекта

- [Исходный код](Kursovoi_Progect/Kursovoi_Progect/main.c) и [контрольный набор событий](Kursovoi_Progect/Kursovoi_Progect/input.txt)
- [Пояснительная записка](ПЗ_Тухватулин.docx)
- [Блок-схемы алгоритмов](#блок-схемы-алгоритмов)

## Блок-схемы алгоритмов

### Рисунок 1. Ввод событий и регламент архивации

![Рисунок 1. Ввод событий и регламент архивации](image/01_input.png)

### Рисунок 2. Удаление дубликатов, поиск и сортировка

![Рисунок 2. Удаление дубликатов, поиск и сортировка](image/02_processing.png)

### Рисунок 3. Запись событий в архив

![Рисунок 3. Запись событий в архив](image/03_archive.png)

## Индивидуальное задание

1. Читать события брокера сообщений из файла `input.txt` в формате `час:минута node messages lag`. Хранить событие в структуре `Event` из пяти полей.
2. Архивировать накопленный буфер, когда по временным меткам прошло не менее 60 минут.
3. Удалять дубликаты: совпадают идентификатор узла и количество сообщений, а разница во времени составляет не более 10 минут.
4. Находить записи, у которых количество сообщений строго выше заданного порога (100).
5. Сортировать обработанные записи по убыванию задержки.
6. Записывать обработанные события в файл `archive.txt` и выводить количество полученных событий, удалённых дубликатов и записей в архиве.

## Входные данные

Файл `input.txt` должен находиться в рабочем каталоге программы. Одна строка содержит одно событие:

```text
10:15 2 120 15
```

| Поле | Назначение | Значение в примере |
|---|---|---:|
| `h` | Час события, от 0 до 23 | 10 |
| `m` | Минута события, от 0 до 59 | 15 |
| `node` | Идентификатор узла брокера | 2 |
| `messages` | Количество сообщений | 120 |
| `lag` | Задержка | 15 |

Все поля — целые неотрицательные числа. Входные значения должны помещаться в диапазон типа `int`. События должны поступать в хронологическом порядке. Время указывается без даты, поэтому интервалы, составляющие целые сутки и больше, однозначно определить нельзя.

Функция `parse_event()` разбирает строки с помощью `sscanf()` и проверяет количество прочитанных полей, часы, минуты, отсутствие отрицательных значений и лишнего содержимого. Строки, не прошедшие эти проверки, пропускаются. Каждую входную запись следует размещать в отдельной строке, целиком помещающейся в буфер чтения размером 256 байт. В начале первой строки программа удаляет метку UTF-8 BOM, если она присутствует. Окончания строк LF и CRLF поддерживаются. Если строка слишком длинная, программа пропускает её остаток до конца строки и выводит предупреждение.

Ввод с клавиатуры не требуется. При достижении конца файла чтение завершается автоматически. Отдельная строка `q` или `Q` также может служить признаком завершения чтения для совместимости с прежними входными файлами.

## Структура Event

```c
typedef struct {
    int h;
    int m;
    int node;
    int messages;
    int lag;
} Event;
```

## Константы программы

| Константа | Значение | Назначение |
|---|---|---|
| `MAX_EVENTS` | 1000 | Максимальное количество событий в буфере |
| `ARCHIVE_TIME` | 60 | Интервал архивации, минуты |
| `DUP_WINDOW` | 10 | Допустимая разница времени между дубликатами, минуты |
| `THRESHOLD` | 100 | Порог количества сообщений |
| `INPUT_FILE` | `input.txt` | Входной файл |
| `ARCHIVE_FILE` | `archive.txt` | Архивный файл |

## Алгоритм обработки

1. Открывается `input.txt` в режиме чтения.
2. Очередная строка считывается и разбирается в структуру `Event`. Некорректные строки не учитываются в статистике полученных событий.
3. Перед добавлением очередного события сравниваются его время и время первого события в буфере. При интервале не менее 60 минут выполняется архивация накопленного буфера.
4. Из накопленного буфера удаляются дубликаты.
5. Среди уникальных записей выполняется поиск событий с количеством сообщений больше 100; выводится количество найденных записей.
6. Все уникальные события периода сортируются по убыванию задержки и дописываются в `archive.txt`.
7. Буфер очищается, очередное событие начинает новый период.
8. При завершении чтения входной файл закрывается. Из остатка буфера удаляются дубликаты, затем остаток сортируется и записывается в архив.
9. Выводится итоговая статистика текущего запуска.

В финальной архивации поиск по порогу не выполняется. Архивация запускается по временным отметкам поступающих событий, а не по реальному времени работы программы.

### Удаление дубликатов

Две записи считаются дубликатами, если совпадают `node` и `messages`, а разница во времени не превышает 10 минут. Сравнение выполняется с уже сохранёнными уникальными записями текущего периода; первая уникальная запись по порядку чтения сохраняется.

Учитывается переход через полночь. Дубликаты между разными архивируемыми периодами не сравниваются.

### Поиск и сортировка

Поиск проводится среди уникальных записей при срабатывании 60-минутного регламента. Условие поиска: `messages > THRESHOLD` (значение 100 не включается).

Все оставшиеся после фильтрации записи, а не только найденные при поиске, сортируются стандартной функцией `qsort()` по убыванию поля `lag`. При равных задержках порядок не задан. Сортировка выполняется отдельно для каждого периода.

## Работа с файлами

Чтение входных событий выполняется через указатель типа `FILE*`:

```c
FILE* input = fopen(INPUT_FILE, "r");
```

Функция `fgets()` считывает строки из входного файла. Функция `ferror()` позволяет проверить ошибку чтения, а `fclose()` закрывает файл.

Для архива используется режим дозаписи:

```c
FILE* file = fopen(filename, "a");
```

Обработанные события записываются с помощью `fprintf()`. Файл закрывается после каждой архивации. Функция `write_archive()` возвращает `int`. Она возвращает `0`, если файл не открылся, `fprintf()` вернула отрицательное значение или `fclose()` вернула `EOF`. В этом случае `main()` не увеличивает `total_archived` и завершает работу с ошибкой. При успешной записи и закрытии файла функция возвращает `1`. Для пустого буфера она также возвращает `1`, не открывая файл.

Архив сохраняется в рабочем каталоге и создаётся при первой записи. Ранее записанные события не удаляются. При следующих запусках новые события дописываются в конец файла. Программа не считывает архив в качестве входных данных.

## Основные функции

| Функция | Возвращаемое значение | Назначение |
|---|---|---|
| `main()` | 0 при успешном завершении, `EXIT_FAILURE` при критической ошибке | Читает входной файл, управляет обработкой и выводит статистику |
| `time_to_minutes(h, m)` | Число минут от начала суток | Переводит часы и минуты в минуты |
| `get_time_diff(h1, m1, h2, m2)` | Кратчайший интервал в минутах | Вычисляет разницу во времени с учётом перехода через полночь |
| `is_duplicate(e1, e2)` | 1 или 0 | Проверяет, являются ли события дубликатами |
| `filter_duplicates(buffer, count, discarded)` | Количество уникальных записей или `-1` при ошибке выделения памяти | Удаляет дубликаты через временный массив и записывает число удалённых событий |
| `should_archive(first, current)` | 1 или 0 | Проверяет 60-минутный регламент |
| `search_above_threshold(buffer, count, threshold, found)` | Количество найденных записей | Копирует события выше порога в массив результатов |
| `compare_lag_desc(a, b)` | Отрицательное число, 0 или положительное число | Задаёт порядок убывания задержки для `qsort()` |
| `write_archive(filename, buffer, count)` | 1 при успехе, 0 при ошибке | Дописывает обработанные записи в архивный файл |
| `parse_event(line, event)` | 1 при успехе, 0 при неверных данных | Разбирает пять полей с помощью `sscanf()`, проверяет диапазоны часов и минут, отсутствие отрицательных значений и лишних данных, затем заполняет структуру |

## Обработка ошибок и статистика

Программа проверяет формат входных строк, допустимость часов и минут, отсутствие отрицательных значений и лишних данных. Отдельной проверки переполнения типа `int` при чтении через `sscanf()` нет. Значения во входном файле должны помещаться в этот тип.

При переполнении оперативного буфера очередное событие не сохраняется. Такие события учитываются отдельным счётчиком. Если для удаления дубликатов не удалось выделить память, `filter_duplicates()` возвращает `-1`. Программа сообщает об ошибке и завершается с кодом `EXIT_FAILURE`, не записывая необработанный период. При ошибках открытия, чтения, записи или закрытия файла программа завершает работу с кодом `EXIT_FAILURE`. Если при записи возникла ошибка, частично записанные данные могут остаться в файле.

| Счётчик | Назначение |
|---|---|
| `total_received` | Количество корректных событий, прочитанных из входного файла |
| `total_discarded` | Количество удалённых дубликатов |
| `total_archived` | Количество событий, успешно записанных в архив за текущий запуск |
| `total_overflow` | Количество событий, пропущенных из-за переполнения буфера |

После успешного завершения выполняется соотношение: получено = удалено как дубликаты + записано в архив + потеряно при переполнении.

## Сборка и запуск

### Visual Studio

1. Открыть решение `Kursovoi_Progect/Kursovoi_Progect.sln`.
2. Убедиться, что `input.txt` находится в рабочем каталоге запуска. При необходимости указать рабочий каталог в свойствах проекта (например, `$(ProjectDir)`, если входной файл расположен рядом с `main.c`).
3. Выполнить сборку проекта.
4. Запустить программу сочетанием Ctrl + F5.

Программа обработает файл без ввода данных с клавиатуры.

### GCC

Из корня репозитория в Git Bash выполнить:

```bash
cd Kursovoi_Progect/Kursovoi_Progect
gcc -std=c11 -Wall -Wextra -Wpedantic main.c -o broker.exe
./broker.exe
```

GCC должен быть установлен. В Linux вместо `broker.exe` можно использовать имя `broker`. Входной файл должен находиться в рабочем каталоге.

## Демонстрация работы

Для воспроизведения примера необходимо начать с пустого архива, поскольку новые события дописываются к старым.

### Содержимое input.txt

```text
10:00 1 50 5
10:05 1 50 8
10:15 2 120 15
10:40 1 200 10
11:01 3 300 25
```

Событие `11:01` запускает архивацию первых четырёх записей: между ним и событием `10:00` проходит 61 минута.

Событие `10:05 1 50 8` удаляется как дубликат события `10:00 1 50 5`: совпадают идентификатор узла и количество сообщений, разница во времени составляет 5 минут. После удаления дубликата найдены две записи с количеством сообщений выше 100.

### Содержимое archive.txt

```text
10:15 2 120 15
10:40 1 200 10
10:00 1 50 5
11:01 3 300 25
```

### Вывод программы при контрольном запуске

```text
Чтение событий из файла input.txt

>>> Прошло не менее 60 минут. Архивация <<<
>>> Поиск: записей выше порога — 2 (порог 100)
>>> Период обработан: отброшено=1, записано=3

>>> Завершение работы. Архивация остатка буфера <<<

========================================
ИТОГОВАЯ СТАТИСТИКА:
Всего получено событий:        5
Отброшено как дубликаты:       1
Записано в архивный файл:      4
Потеряно при переполнении:     0
========================================
```

При повторном запуске с тем же набором в архив добавятся ещё четыре строки. Сводка покажет результаты только последнего запуска.

## Исходный код программы

[Открыть main.c](Kursovoi_Progect/Kursovoi_Progect/main.c)

<details>
<summary>Показать полный листинг на C</summary>

```c
/*
 * Курсовой проект
 * Формирование и анализ архива событий инфраструктуры
 * Вариант 27: Брокер сообщений
 * Выполнил: Евгений
 */

// Поддержка стандартных файловых функций в Visual Studio
#if defined(_MSC_VER) && !defined(_CRT_SECURE_NO_WARNINGS)
#define _CRT_SECURE_NO_WARNINGS
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <locale.h>

#define MAX_EVENTS 1000
#define ARCHIVE_TIME 60
#define DUP_WINDOW 10
#define THRESHOLD 100
#define INPUT_FILE "input.txt"
#define ARCHIVE_FILE "archive.txt"

typedef struct {
    int h;
    int m;
    int node;
    int messages;
    int lag;
} Event;

// Объявления функций
int time_to_minutes(int h, int m);
int get_time_diff(int h1, int m1, int h2, int m2);
int is_duplicate(Event e1, Event e2);
int filter_duplicates(Event* buffer, int count, int* discarded);
int should_archive(Event first, Event current);
int search_above_threshold(Event* buffer, int count, int threshold, Event* found);
int compare_lag_desc(const void* a, const void* b);
int write_archive(const char* filename, Event* buffer, int count);
int parse_event(const char* line, Event* event);


int main(void) {
    Event buffer[MAX_EVENTS];
    if (setlocale(LC_ALL, "RUS") == NULL) {
        setlocale(LC_ALL, "");
    }
    int count = 0;

    int total_received = 0;
    int total_discarded = 0;
    int total_archived = 0;
    int total_overflow = 0;

    char line[256];

    FILE* input = fopen(INPUT_FILE, "r");
    if (input == NULL) {
        fprintf(stderr, "Не удалось открыть файл '%s'!\n", INPUT_FILE);
        return EXIT_FAILURE;
    }

    printf("Чтение событий из файла %s\n", INPUT_FILE);

    // Читаем события из input.txt, а не из консоли
    int first_line = 1;
    while (fgets(line, sizeof(line), input)) {
        // Учитываем UTF-8 BOM при сохранении файла в Windows
        if (first_line) {
            first_line = 0;
            if (strncmp(line, "\xEF\xBB\xBF", 3) == 0) {
                memmove(line, line + 3, strlen(line + 3) + 1);
            }
        }
        // Не принимаем часть слишком длинной строки за отдельное событие
        if (strchr(line, '\n') == NULL && !feof(input)) {
            int ch = fgetc(input);
            if (ch != '\n' && ch != EOF) {
                while ((ch = fgetc(input)) != '\n' && ch != EOF) {
                    // Пропускаем остаток длинной строки
                }
                printf("Ошибка: слишком длинная строка!\n");
                continue;
            }
        }

        // Удаляем символы конца строки
        size_t len = strlen(line);
        while (len > 0 && (line[len - 1] == '\r' || line[len - 1] == '\n')) {
            line[--len] = '\0';
        }
        if (strcmp(line, "q") == 0 || strcmp(line, "Q") == 0) {
            break;
        }

        Event cur;

        if (!parse_event(line, &cur)) {
            printf("Неверный формат. Используйте: чч:мм node messages lag\n");
            continue;
        }

        total_received++;

        // проверяем регламент перед добавлением
        if (count > 0 && should_archive(buffer[0], cur)) {
            printf("\n>>> Прошло не менее 60 минут. Архивация <<<\n");

            int discarded = 0;
            int archive_count = filter_duplicates(buffer, count, &discarded);
            if (archive_count < 0) {
                fclose(input);
                return EXIT_FAILURE;
            }
            total_discarded += discarded;

            Event found[MAX_EVENTS];
            int found_count = search_above_threshold(buffer, archive_count, THRESHOLD, found);
            printf(">>> Поиск: записей выше порога — %d (порог %d)\n", found_count, THRESHOLD);

            qsort(buffer, (size_t)archive_count, sizeof(Event), compare_lag_desc);
            if (!write_archive(ARCHIVE_FILE, buffer, archive_count)) {
                fclose(input);
                return EXIT_FAILURE;
            }
            total_archived += archive_count;

            printf(">>> Период обработан: отброшено=%d, записано=%d\n", discarded, archive_count);

            count = 0;
        }

        if (count < MAX_EVENTS) {
            buffer[count++] = cur;
        }
        else {
            total_overflow++;
            printf("Ошибка: буфер переполнен!\n");
        }
    }

    if (ferror(input)) {
        fprintf(stderr, "Ошибка чтения входного файла!\n");
        fclose(input);
        return EXIT_FAILURE;
    }

    if (fclose(input) == EOF) {
        fprintf(stderr, "Ошибка закрытия входного файла!\n");
        return EXIT_FAILURE;
    }

    // финальная архивация
    if (count > 0) {
        printf("\n>>> Завершение работы. Архивация остатка буфера <<<\n");

        int discarded = 0;
        int archive_count = filter_duplicates(buffer, count, &discarded);
        if (archive_count < 0) {
            return EXIT_FAILURE;
        }
        total_discarded += discarded;

        qsort(buffer, (size_t)archive_count, sizeof(Event), compare_lag_desc);
        if (!write_archive(ARCHIVE_FILE, buffer, archive_count)) {
            return EXIT_FAILURE;
        }
        total_archived += archive_count;
    }

    printf("\n========================================\n");
    printf("ИТОГОВАЯ СТАТИСТИКА:\n");
    printf("Всего получено событий:        %d\n", total_received);
    printf("Отброшено как дубликаты:       %d\n", total_discarded);
    printf("Записано в архивный файл:      %d\n", total_archived);
    printf("Потеряно при переполнении:     %d\n", total_overflow);
    printf("========================================\n");

    return 0;
}


int time_to_minutes(int h, int m) {
    return h * 60 + m;
}

int get_time_diff(int h1, int m1, int h2, int m2) {
    int t1 = time_to_minutes(h1, m1);
    int t2 = time_to_minutes(h2, m2);
    int diff = abs(t1 - t2);
    if (diff > 720) {
        diff = 1440 - diff;
    }
    return diff;
}

int is_duplicate(Event e1, Event e2) {
    if (e1.node == e2.node && e1.messages == e2.messages) {
        if (get_time_diff(e1.h, e1.m, e2.h, e2.m) <= DUP_WINDOW) {
            return 1;
        }
    }
    return 0;
}

int filter_duplicates(Event* buffer, int count, int* discarded) {
    if (count <= 0) {
        *discarded = 0;
        return 0;
    }

    Event* temp = malloc((size_t)count * sizeof(Event));
    if (temp == NULL) {
        fprintf(stderr, "Ошибка выделения памяти!\n");
        *discarded = 0;
        return -1;
    }

    int temp_count = 0;
    *discarded = 0;

    for (int i = 0; i < count; i++) {
        int is_dup = 0;
        for (int j = 0; j < temp_count; j++) {
            if (is_duplicate(buffer[i], temp[j])) {
                is_dup = 1;
                break;
            }
        }
        if (!is_dup) {
            temp[temp_count++] = buffer[i];
        }
        else {
            (*discarded)++;
        }
    }

    for (int i = 0; i < temp_count; i++) {
        buffer[i] = temp[i];
    }
    free(temp);
    return temp_count;
}

int should_archive(Event first, Event current) {
    int t1 = time_to_minutes(first.h, first.m);
    int t2 = time_to_minutes(current.h, current.m);
    int diff = t2 - t1;
    if (diff < 0) {
        diff += 1440;
    }
    return diff >= ARCHIVE_TIME;
}

int search_above_threshold(Event* buffer, int count, int threshold, Event* found) {
    int found_count = 0;
    for (int i = 0; i < count; i++) {
        if (buffer[i].messages > threshold) {
            found[found_count++] = buffer[i];
        }
    }
    return found_count;
}

int compare_lag_desc(const void* a, const void* b) {
    const Event* ea = (const Event*)a;
    const Event* eb = (const Event*)b;
    if (ea->lag > eb->lag) {
        return -1;
    }
    if (ea->lag < eb->lag) {
        return 1;
    }
    return 0;
}

int write_archive(const char* filename, Event* buffer, int count) {
    if (count <= 0) {
        return 1;
    }

    FILE* file = fopen(filename, "a");
    if (file == NULL) {
        fprintf(stderr, "Ошибка открытия файла '%s' для записи!\n", filename);
        return 0;
    }
    for (int i = 0; i < count; i++) {
        if (fprintf(file, "%02d:%02d %d %d %d\n",
            buffer[i].h, buffer[i].m,
            buffer[i].node, buffer[i].messages, buffer[i].lag) < 0) {
            fprintf(stderr, "Ошибка записи в архив!\n");
            fclose(file);
            return 0;
        }
    }
    if (fclose(file) == EOF) {
        fprintf(stderr, "Ошибка закрытия архивного файла!\n");
        return 0;
    }
    return 1;
}

// Проверка полей входной строки
int parse_event(const char* line, Event* event) {
    Event parsed;
    char extra;
    int n = sscanf(line, "%d:%d %d %d %d %c",
        &parsed.h, &parsed.m, &parsed.node,
        &parsed.messages, &parsed.lag, &extra);

    if (n != 5 || parsed.h < 0 || parsed.h > 23 ||
        parsed.m < 0 || parsed.m > 59 ||
        parsed.node < 0 || parsed.messages < 0 || parsed.lag < 0) {
        return 0;
    }
    *event = parsed;
    return 1;
}
```

</details>
