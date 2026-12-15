/**
 * @file process.c
 * @brief Реализация расчёта Q(X), контроля допуска, окна FIFO и обработки источника данных.
 */
#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS /* только для MSVC: sscanf/fopen помечены как небезопасные */
#endif

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "process.h"

#ifndef UTF8_BOM
#define UTF8_BOM "\xEF\xBB\xBF"
#endif

 /**
  * @brief Читает одну строку из потока и убирает символ конца строки.
  *
  * Если строка не поместилась в буфер, остаток строки отбрасывается, чтобы
  * следующий вызов начал с новой строки.
  *
  * @param stream Поток ввода.
  * @param line   Буфер для строки (всегда завершается нулём).
  * @param size   Размер буфера в байтах.
  * @return LINE_OK - строка прочитана целиком; LINE_TRUNCATED - строка обрезана;
  *         LINE_EOF - данных больше нет (буфер содержит пустую строку).
  */
LineStatus read_line(FILE* stream, char line[], size_t size) {
    size_t length = 0;
    int symbol = 0;
    int truncated = 0;

    if (fgets(line, (int)size, stream) == NULL) {
        line[0] = '\0';
        return LINE_EOF;
    }

    length = strcspn(line, "\n");
    if (line[length] != '\n') {
        /* Конец строки не найден: либо строка длиннее буфера, либо последняя строка без '\n'. */
        while ((symbol = fgetc(stream)) != '\n' && symbol != EOF) {
            truncated = 1;
        }
    }
    line[length] = '\0';

    return truncated ? LINE_TRUNCATED : LINE_OK;
}

/**
 * @brief Преобразует строку в конечное вещественное число.
 *
 * Допускаются пробельные символы после числа. Любой другой «хвост», а также
 * значения inf и nan считаются ошибкой.
 *
 * @param text  Строка с числом.
 * @param value Куда записать результат (при ошибке не изменяется).
 * @return 1 - число разобрано; 0 - строка не является числом.
 */
int parse_double(const char* text, double* value) {
    char* end = NULL;
    double result = strtod(text, &end);

    if (end == text) {
        return 0;
    }
    while (isspace((unsigned char)*end)) {
        end++;
    }
    if (*end != '\0' || !isfinite(result)) {
        return 0;
    }
    *value = result;
    return 1;
}

/**
 * @brief Преобразует строку в целое число.
 *
 * Лишние символы после числа считаются ошибкой.
 *
 * @param text  Строка с числом.
 * @param value Куда записать результат (при ошибке не изменяется).
 * @return 1 - число разобрано; 0 - строка не является целым числом.
 */
int parse_int(const char* text, int* value) {
    int result = 0;
    char extra = '\0';

    if (sscanf(text, "%d %c", &result, &extra) != 1) {
        return 0;
    }
    *value = result;
    return 1;
}

/**
 * @brief Читает очередное измерение X из потока, пропуская пустые строки.
 *
 * @param file Поток с данными (файл или stdin).
 * @param x    Куда записать прочитанное значение.
 * @return READ_OK - значение получено; READ_BAD - строка некорректна или слишком
 *         длинная; READ_END - данные закончились.
 */
ReadStatus read_measurement(FILE* file, double* x) {
    char line[MAX_LINE_LEN];
    LineStatus status = LINE_OK;

    while ((status = read_line(file, line, sizeof(line))) != LINE_EOF) {
        /* Блокнот может добавить в начало файла метку UTF-8 (BOM) - убираем её. */
        if (strncmp(line, UTF8_BOM, strlen(UTF8_BOM)) == 0) {
            memmove(line, line + strlen(UTF8_BOM), strlen(line + strlen(UTF8_BOM)) + 1);
        }
        if (status == LINE_TRUNCATED) {
            return READ_BAD;
        }
        if (line[strspn(line, " \t\r")] != '\0') {
            return parse_double(line, x) ? READ_OK : READ_BAD;
        }
    }
    return READ_END;
}

/**
 * @brief Устанавливает настройки по умолчанию.
 *
 * @param cfg Настройки для инициализации.
 */
void init_config(Config* cfg) {
    cfg->q0 = DEFAULT_Q0;
    cfg->tolerance = DEFAULT_TOLERANCE;
    cfg->window_size = DEFAULT_WINDOW;
    set_filename(cfg, DEFAULT_FILENAME);
}

/**
 * @brief Безопасно копирует имя источника данных в настройки.
 *
 * Кавычки вокруг пути (их добавляет Windows при «Копировать как путь»)
 * отбрасываются.
 *
 * @param cfg  Настройки.
 * @param name Новое имя файла ("-" или пустая строка означают stdin).
 * @return 1 - имя сохранено; 0 - имя не помещается в буфер, настройки не изменены.
 */
int set_filename(Config* cfg, const char* name) {
    size_t length = strlen(name);

    if (length >= 2 && name[0] == '"' && name[length - 1] == '"') {
        name++;
        length -= 2;
    }
    if (length >= sizeof(cfg->filename)) {
        return 0;
    }
    memcpy(cfg->filename, name, length);
    cfg->filename[length] = '\0';
    return 1;
}

/**
 * @brief Проверяет, означает ли имя чтение со стандартного ввода.
 *
 * @param name Имя источника данных.
 * @return 1 - имя пустое или равно "-" (читать из stdin); 0 - это имя файла.
 */
int is_stdin_name(const char* name) {
    return name[0] == '\0' || strcmp(name, STDIN_NAME) == 0;
}

/**
 * @brief Вычисляет показатель качества Q(X) по кусочной функции.
 *
 * Q = (X-140)^2/18 + 8 при X < 140; 2*sqrt(X-140) + 42 при 140 <= X <= 180;
 * 3*(X-180) + 60 при X > 180.
 *
 * @param x Скорость перемешивания.
 * @return Значение показателя качества.
 */
double calc_quality(double x) {
    if (x < X_LOW) {
        return (x - X_LOW) * (x - X_LOW) / COEF_QUAD + OFFSET_QUAD;
    }
    else if (x <= X_HIGH) {
        return COEF_SQRT * sqrt(x - X_LOW) + OFFSET_SQRT;
    }
    else {
        return COEF_LIN * (x - X_HIGH) + OFFSET_LIN;
    }
}

/**
 * @brief Считает, насколько Q выходит за допустимый диапазон [q0 - tol; q0 + tol].
 *
 * @param q         Показатель качества.
 * @param q0        Целевое значение.
 * @param tolerance Допуск (неотрицательный).
 * @return 0 - Q в допуске; положительное число - Q выше верхней границы на эту
 *         величину; отрицательное - Q ниже нижней границы.
 */
double calc_deviation(double q, double q0, double tolerance) {
    double lower_bound = q0 - tolerance;
    double upper_bound = q0 + tolerance;

    if (q > upper_bound) {
        return q - upper_bound;
    }
    if (q < lower_bound) {
        return q - lower_bound;
    }
    return 0.0;
}

/**
 * @brief Определяет состояние параметра: попадает ли Q в допуск.
 *
 * @param q         Показатель качества.
 * @param q0        Целевое значение.
 * @param tolerance Допуск.
 * @return STATE_NORM - Q в диапазоне, включая границы; иначе STATE_DEVIATION.
 */
State control_state(double q, double q0, double tolerance) {
    return calc_deviation(q, q0, tolerance) == 0.0 ? STATE_NORM : STATE_DEVIATION;
}

/**
 * @brief Очищает скользящее окно.
 *
 * @param window Окно для сброса.
 */
void window_reset(Window* window) {
    window->head = 0;
    window->count = 0;
}

/**
 * @brief Добавляет значение в окно FIFO (кольцевой буфер, без сдвига элементов).
 *
 * Пока окно не заполнено, значение дописывается в конец; после заполнения оно
 * заменяет самое старое. Сложность - O(1).
 *
 * @param window      Окно.
 * @param window_size Размер окна (1..MAX_WINDOW).
 * @param q           Новое значение Q.
 */
void add_to_window(Window* window, int window_size, double q) {
    if (window->count < window_size) {
        window->data[window->count] = q;
        window->count++;
    }
    else {
        window->data[window->head] = q;
        window->head = (window->head + 1) % window_size;
    }
}

/**
 * @brief Считает среднее значение Q и долю попаданий в допуск по окну.
 *
 * @param window    Окно со значениями Q.
 * @param q0        Целевое значение.
 * @param tolerance Допуск.
 * @return Статистика; при пустом окне все поля равны нулю.
 */
Statistics calc_statistics(const Window* window, double q0, double tolerance) {
    Statistics stats = { 0.0, 0.0, 0, 0 };
    double sum = 0.0;
    int i = 0;

    if (window->count <= 0) {
        return stats;
    }
    for (i = 0; i < window->count; i++) {
        sum += window->data[i];
        if (control_state(window->data[i], q0, tolerance) == STATE_NORM) {
            stats.in_range++;
        }
    }
    stats.count = window->count;
    stats.average = sum / window->count;
    stats.percentage = PERCENT * stats.in_range / window->count;

    return stats;
}

/**
 * @brief Печатает строку таблицы: X, Q(X) и состояние с причиной отклонения.
 *
 * При отклонении указываются направление (выше/ниже допуска) и величина
 * выхода за ближайшую границу диапазона.
 *
 * @param x         Исходное значение.
 * @param q         Показатель качества.
 * @param state     Состояние параметра.
 * @param deviation Результат calc_deviation() для этого Q.
 */
void print_result(double x, double q, State state, double deviation) {
    if (state == STATE_NORM) {
        printf("%-10.2f | %-10.4f | НОРМА\n", x, q);
    }
    else {
        printf("%-10.2f | %-10.4f | ОТКЛОНЕНИЕ: %s допуска на %.4f\n", x, q,
            deviation > 0.0 ? "выше" : "ниже", fabs(deviation));
    }
}

/**
 * @brief Обрабатывает все измерения из файла или stdin и печатает отчёт.
 *
 * Источник - stdin, если имя пустое или равно "-"; иначе открывается файл.
 * Для каждого значения вычисляются Q и состояние, Q заносится в окно FIFO.
 * В конце печатаются итоги и статистика по окну. Все сообщения об ошибках и
 * предупреждения идут в stderr, таблица и итоги - в stdout.
 *
 * @param cfg Настройки контроля.
 * @return 0 - обработка завершена; -1 - файл не открыт или произошёл сбой чтения.
 */
int process_source(const Config* cfg) {
    FILE* file = NULL;
    Window window;
    Statistics stats;
    ReadStatus read_status = READ_END;
    State state = STATE_DEVIATION;
    const char* source = NULL;
    double x = 0.0;
    double q = 0.0;
    double deviation = 0.0;
    int from_stdin = is_stdin_name(cfg->filename);
    int total_records = 0;
    int bad_records = 0;
    int result = 0;

    if (from_stdin) {
        file = stdin;
        source = "стандартный ввод (stdin)";
    }
    else {
        file = fopen(cfg->filename, "r");
        if (file == NULL) {
            fprintf(stderr, "ОШИБКА: не удалось открыть файл '%s'. "
                "Проверьте имя и наличие файла в рабочей папке программы "
                "или укажите полный путь.\n", cfg->filename);
            return -1;
        }
        source = cfg->filename;
    }

    window_reset(&window);
    printf("\n--- Начало обработки: %s ---\n", source);
    printf("Допустимый диапазон Q: [%.2f; %.2f]\n",
        cfg->q0 - cfg->tolerance, cfg->q0 + cfg->tolerance);
    printf("%-10s | %-10s | %s\n", "X", "Q(X)", "СТАТУС");
    printf("----------------------------------------\n");

    while ((read_status = read_measurement(file, &x)) != READ_END) {
        if (read_status == READ_BAD) {
            bad_records++;
            continue;
        }
        total_records++;
        q = calc_quality(x);
        deviation = calc_deviation(q, cfg->q0, cfg->tolerance);
        state = control_state(q, cfg->q0, cfg->tolerance);
        add_to_window(&window, cfg->window_size, q);
        print_result(x, q, state, deviation);
    }

    if (ferror(file)) {
        fprintf(stderr, "ОШИБКА: сбой при чтении данных.\n");
        result = -1;
    }
    if (from_stdin) {
        clearerr(stdin); /* в консоли после Ctrl+Z/Ctrl+D меню продолжит работу */
    }
    else {
        fclose(file);
    }

    printf("----------------------------------------\n");
    if (total_records == 0 && bad_records == 0) {
        printf("Данные отсутствуют (источник пуст).\n");
        return result;
    }
    printf("Всего обработано записей: %d\n", total_records);
    if (bad_records > 0) {
        fprintf(stderr, "ПРЕДУПРЕЖДЕНИЕ: пропущено некорректных строк: %d\n", bad_records);
    }

    if (window.count > 0) {
        stats = calc_statistics(&window, cfg->q0, cfg->tolerance);
        printf("\n--- СТАТИСТИКА (скользящее окно: %d из %d) ---\n",
            stats.count, cfg->window_size);
        printf("Среднее значение Q: %.4f\n", stats.average);
        printf("Попаданий в норму: %d из %d (%.2f%%)\n",
            stats.in_range, stats.count, stats.percentage);
    }
    return result;
}

/**
 * @brief Дописывает измерение X отдельной строкой в конец файла данных.
 *
 * Если последняя строка файла не завершена переводом строки, перевод строки
 * добавляется перед новым значением. Существующее содержимое не изменяется.
 * Если файла нет, он создаётся.
 *
 * @param cfg Настройки (имя файла данных; stdin не допускается).
 * @param x   Записываемое значение.
 * @return 0 - значение записано; -1 - источник stdin, файл не открыт или ошибка записи.
 */
int append_measurement(const Config* cfg, double x) {
    FILE* file = NULL;
    int last = '\n';
    int result = 0;

    if (is_stdin_name(cfg->filename)) {
        return -1;
    }

    file = fopen(cfg->filename, "rb");
    if (file != NULL) {
        if (fseek(file, -1L, SEEK_END) == 0) {
            last = fgetc(file);
        }
        fclose(file);
    }

    file = fopen(cfg->filename, "a");
    if (file == NULL) {
        return -1;
    }
    if (last != '\n' && last != EOF) {
        fputc('\n', file);
    }
    if (fprintf(file, "%.10g\n", x) < 0) {
        result = -1;
    }
    if (fclose(file) != 0) {
        result = -1;
    }
    return result;
}
