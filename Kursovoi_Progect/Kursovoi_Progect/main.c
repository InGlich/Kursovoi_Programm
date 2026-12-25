/*
 * Курсовой проект
 * Формирование и анализ архива событий инфраструктуры
 * Вариант 27: Брокер сообщений
 * Выполнил: Евгений
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <locale.h>

#define MAX_EVENTS 1000
#define ARCHIVE_TIME 60
#define DUP_WINDOW 10
#define THRESHOLD 100
#define ARCHIVE_FILE "archive.txt"
#define INPUT_FILE "input.txt"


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

    // Открытие входного файла для чтения
    FILE* input = fopen(INPUT_FILE, "r");

    if (input == NULL) {
        fprintf(stderr, "Не удалось открыть файл '%s'!\n", INPUT_FILE);
        return EXIT_FAILURE;
    }

    printf("Чтение событий из файла %s\n", INPUT_FILE);

    // Чтение событий из входного файла
    while (fgets(line, sizeof(line), input)) {

        line[strcspn(line, "\r\n")] = '\0';

        if (strcmp(line, "q") == 0 || strcmp(line, "Q") == 0) {
            break;
        }

        Event cur;

        // Проверка правильности входных данных
        if (!parse_event(line, &cur)) {
            printf("Неверный формат входных данных!\n");
            continue;
        }

        total_received++;

        // Проверка регламента архивации
        if (count > 0 && should_archive(buffer[0], cur)) {
            printf("\n>>> Сработал регламент архивации (прошло 60 минут) <<<\n");

            int discarded = 0;

            int archive_count = filter_duplicates(
                buffer, count, &discarded
            );

            total_discarded += discarded;

            // Поиск событий выше заданного порога
            Event found[MAX_EVENTS];

            int found_count = search_above_threshold(
                buffer, archive_count, THRESHOLD, found
            );

            printf(">>> Поиск: найдено %d записей с messages > %d\n",
                found_count, THRESHOLD);

            // Сортировка по убыванию задержки
            qsort(buffer, (size_t)archive_count,
                sizeof(Event), compare_lag_desc);

            // Запись обработанных событий в archive.txt
            if (!write_archive(ARCHIVE_FILE, buffer, archive_count)) {
                fclose(input);
                return EXIT_FAILURE;
            }

            total_archived += archive_count;

            printf(">>> Период обработан: отброшено=%d, записано=%d\n",
                discarded, archive_count);

            count = 0;
        }

        // Добавление события в буфер
        if (count < MAX_EVENTS) {
            buffer[count++] = cur;
        }
        else {
            total_overflow++;
            printf("Ошибка: буфер переполнен!\n");
        }
    }

    // Проверка ошибок чтения входного файла
    if (ferror(input)) {
        fprintf(stderr, "Ошибка чтения входного файла!\n");
        fclose(input);
        return EXIT_FAILURE;
    }

    // Закрытие входного файла
    if (fclose(input) == EOF) {
        fprintf(stderr, "Ошибка закрытия входного файла!\n");
        return EXIT_FAILURE;
    }

    // Финальная архивация остатка буфера
    if (count > 0) {
        printf("\n>>> Завершение работы. Архивация остатка буфера <<<\n");

        int discarded = 0;

        int archive_count = filter_duplicates(
            buffer, count, &discarded
        );

        total_discarded += discarded;

        qsort(buffer, (size_t)archive_count,
            sizeof(Event), compare_lag_desc);

        if (!write_archive(ARCHIVE_FILE, buffer, archive_count)) {
            return EXIT_FAILURE;
        }

        total_archived += archive_count;
    }

    // Вывод итоговой статистики
    printf("\n========================================\n");
    printf("ИТОГОВАЯ СТАТИСТИКА:\n");
    printf("Всего получено сообщений:      %d\n", total_received);
    printf("Отброшено как дубликаты:       %d\n", total_discarded);
    printf("Записано в архивный файл:      %d\n", total_archived);
    printf("Потеряно при переполнении:     %d\n", total_overflow);
    printf("========================================\n");

    return 0;
}


// Перевод времени в минуты
int time_to_minutes(int h, int m) {
    return h * 60 + m;
}


// Вычисление разницы между двумя событиями
int get_time_diff(int h1, int m1, int h2, int m2) {
    int t1 = time_to_minutes(h1, m1);
    int t2 = time_to_minutes(h2, m2);

    int diff = abs(t1 - t2);

    if (diff > 720) {
        diff = 1440 - diff;
    }

    return diff;
}


// Проверка двух событий на наличие дубликата
int is_duplicate(Event e1, Event e2) {
    if (e1.node == e2.node && e1.messages == e2.messages) {
        if (get_time_diff(e1.h, e1.m, e2.h, e2.m) <= DUP_WINDOW) {
            return 1;
        }
    }

    return 0;
}


// Удаление дубликатов
int filter_duplicates(Event* buffer, int count, int* discarded) {
    if (count <= 0) {
        *discarded = 0;
        return 0;
    }

    Event* temp = malloc((size_t)count * sizeof(Event));

    if (temp == NULL) {
        printf("Ошибка выделения памяти!\n");
        *discarded = 0;
        return count;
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


// Проверка регламента архивации
int should_archive(Event first, Event current) {
    int t1 = time_to_minutes(first.h, first.m);
    int t2 = time_to_minutes(current.h, current.m);

    int diff = t2 - t1;

    // Учёт перехода через полночь
    if (diff < 0) {
        diff += 1440;
    }

    return diff >= ARCHIVE_TIME;
}


// Поиск событий выше заданного порога
int search_above_threshold(Event* buffer, int count, int threshold, Event* found) {
    int found_count = 0;

    for (int i = 0; i < count; i++) {
        if (buffer[i].messages > threshold) {
            found[found_count++] = buffer[i];
        }
    }

    return found_count;
}


// Функция сравнения для сортировки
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


// Запись событий в архивный файл
int write_archive(const char* filename, Event* buffer, int count) {
    if (count <= 0) {
        return 1;
    }

    // Открытие файла в режиме дозаписи
    FILE* file = fopen(filename, "a");

    if (file == NULL) {
        fprintf(stderr,
            "Ошибка открытия файла '%s' для записи!\n",
            filename);

        return 0;
    }

    // Запись событий в файл
    for (int i = 0; i < count; i++) {
        if (fprintf(file, "%02d:%02d %d %d %d\n",
            buffer[i].h,
            buffer[i].m,
            buffer[i].node,
            buffer[i].messages,
            buffer[i].lag) < 0) {

            fprintf(stderr, "Ошибка записи в архив!\n");

            fclose(file);

            return 0;
        }
    }

    // Закрытие файла с проверкой результата
    if (fclose(file) == EOF) {
        fprintf(stderr, "Ошибка закрытия архивного файла!\n");

        return 0;
    }

    return 1;
}


// Разбор и проверка входных данных
int parse_event(const char* line, Event* event) {
    Event parsed_event;
    char extra;

    int parsed = sscanf(line, "%d:%d %d %d %d %c",
        &parsed_event.h,
        &parsed_event.m,
        &parsed_event.node,
        &parsed_event.messages,
        &parsed_event.lag,
        &extra);

    // Проверка количества прочитанных полей
    if (parsed != 5) {
        return 0;
    }

    // Проверка правильности времени
    if (parsed_event.h < 0 || parsed_event.h > 23 ||
        parsed_event.m < 0 || parsed_event.m > 59) {

        return 0;
    }

    // Проверка отрицательных значений
    if (parsed_event.node < 0 ||
        parsed_event.messages < 0 ||
        parsed_event.lag < 0) {

        return 0;
    }

    *event = parsed_event;

    return 1;
}