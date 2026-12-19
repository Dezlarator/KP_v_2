/**
 * @file process.c
 * @brief Реализация расчёта Q(X), контроля допуска, окна FIFO и обработки источника данных.
 */
#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS /* только для MSVC: fopen/fscanf помечены как небезопасные */
#endif

#include <math.h>
#include <stdio.h>

#include "process.h"

 /**
  * @brief Записывает в настройки значения по умолчанию.
  *
  * @param cfg Настройки, которые заполняются.
  */
void init_config(Config* cfg) {
    cfg->q0 = DEFAULT_Q0;
    cfg->tolerance = DEFAULT_TOLERANCE;
    cfg->window_size = DEFAULT_WINDOW;
    snprintf(cfg->filename, sizeof(cfg->filename), "%s", DEFAULT_FILENAME);
}

/**
 * @brief Вычисляет показатель качества Q(X) по кусочной функции.
 *
 * Q = (X-140)^2/18 + 8 при X < 140; 2*sqrt(X-140) + 42 при 140 <= X <= 180;
 * 3*(X-180) + 60 при X > 180.
 *
 * @param x Температура пара.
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
 * @brief Добавляет значение в окно FIFO (кольцевой буфер, без сдвига элементов).
 *
 * Пока окно не заполнено, значение дописывается в конец; после заполнения оно
 * заменяет самое старое. Сложность - O(1).
 *
 * @param window      Окно (перед первым вызовом обнулено).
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
 * Состояние и величину выхода за допуск функция определяет сама по Q и
 * настройкам. При отклонении указываются направление (выше/ниже допуска)
 * и величина выхода за ближайшую границу диапазона.
 *
 * @param x   Исходное значение.
 * @param q   Показатель качества для этого X.
 * @param cfg Настройки контроля (Q0 и допуск).
 */
void print_result(double x, double q, const Config* cfg) {
    double deviation = calc_deviation(q, cfg->q0, cfg->tolerance);

    if (control_state(q, cfg->q0, cfg->tolerance) == STATE_NORM) {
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
 * Источник - stdin, если имя равно "-"; иначе открывается файл. Значения
 * читаются по одному через fscanf (X -> Q -> контроль -> вывод -> следующая
 * запись), массив измерений не создаётся. Значения могут стоять в строке по
 * одному или через пробел; пустые строки пропускаются сами. Нечисловое слово
 * считается некорректной записью и пропускается. В конце печатаются итоги и
 * статистика по окну.
 *
 * @param cfg Настройки контроля.
 * @return 0 - обработка завершена; -1 - файл не открыт.
 */
int process_source(const Config* cfg) {
    FILE* file = stdin;
    Window window = { {0.0}, 0, 0 };
    Statistics stats;
    int read_count = 0;
    double x = 0.0;
    double q = 0.0;
    int total_records = 0;
    int bad_records = 0;

    if (!IS_STDIN(cfg->filename)) {
        file = fopen(cfg->filename, "r");
        if (file == NULL) {
            fprintf(stderr, "ОШИБКА: не удалось открыть файл '%s'. "
                "Проверьте имя и наличие файла в рабочей папке программы "
                "или укажите полный путь.\n", cfg->filename);
            return -1;
        }
    }

    printf("\n--- Начало обработки: %s ---\n",
        IS_STDIN(cfg->filename) ? "стандартный ввод (stdin)" : cfg->filename);
    printf("Допустимый диапазон Q: [%.2f; %.2f]\n",
        cfg->q0 - cfg->tolerance, cfg->q0 + cfg->tolerance);
    printf("%-10s | %-10s | %s\n", "X", "Q(X)", "СТАТУС");
    printf("----------------------------------------\n");

    read_count = fscanf(file, "%lf", &x);
    while (read_count != EOF) {
        /* x - x равно нулю только для конечного числа (не inf и не nan) */
        if (read_count != 1 || x - x != 0.0) {
            bad_records++;
            if (read_count != 1) {
                fscanf(file, "%*s"); /* пропуск нечислового слова */
            }
        }
        else {
            total_records++;
            q = calc_quality(x);
            add_to_window(&window, cfg->window_size, q);
            print_result(x, q, cfg);
        }
        read_count = fscanf(file, "%lf", &x);
    }

    if (file != stdin) {
        fclose(file);
    }

    printf("----------------------------------------\n");
    if (total_records == 0 && bad_records == 0) {
        printf("Данные отсутствуют (источник пуст).\n");
        return 0;
    }
    printf("Всего обработано записей: %d\n", total_records);
    if (bad_records > 0) {
        fprintf(stderr, "ПРЕДУПРЕЖДЕНИЕ: пропущено некорректных записей: %d\n", bad_records);
    }

    if (window.count > 0) {
        stats = calc_statistics(&window, cfg->q0, cfg->tolerance);
        printf("\n--- СТАТИСТИКА (скользящее окно: %d из %d) ---\n",
            stats.count, cfg->window_size);
        printf("Среднее значение Q: %.4f\n", stats.average);
        printf("Попаданий в норму: %d из %d (%.2f%%)\n",
            stats.in_range, stats.count, stats.percentage);
    }
    return 0;
}

/**
 * @brief Дописывает измерение X в конец файла данных.
 *
 * Перед значением ставится пробел, а после него - перевод строки. Так новое
 * число не склеится с последним, даже если в конце файла не было перевода
 * строки, а при чтении через fscanf лишние пробелы не мешают. Существующее
 * содержимое не изменяется. Если файла нет, он создаётся.
 *
 * @param cfg Настройки (имя файла данных; stdin не допускается).
 * @param x   Записываемое значение.
 * @return 0 - значение записано; -1 - источник stdin или файл не открыт.
 */
int append_measurement(const Config* cfg, double x) {
    FILE* file = NULL;

    if (IS_STDIN(cfg->filename)) {
        return -1;
    }
    file = fopen(cfg->filename, "a");
    if (file == NULL) {
        return -1;
    }
    fprintf(file, " %.10g\n", x);
    fclose(file);
    return 0;
}
