/**
 * @file process.h
 * @brief Расчёт показателя качества Q(X), контроль допуска и статистика по окну.
 *
 * Модуль не зависит от меню: функции расчёта и контроля ничего не выводят и не
 * запрашивают. Вывод выполняют только print_result() и process_source().
 */
#ifndef PROCESS_H
#define PROCESS_H

#include <stddef.h>
#include <stdio.h>

 /* Границы участков кусочной функции Q(X) и её коэффициенты */
#define X_LOW 140.0
#define X_HIGH 180.0
#define COEF_QUAD 18.0
#define OFFSET_QUAD 8.0
#define COEF_SQRT 2.0
#define OFFSET_SQRT 42.0
#define COEF_LIN 3.0
#define OFFSET_LIN 60.0

/* Настройки по умолчанию */
#define DEFAULT_Q0 50.0
#define DEFAULT_TOLERANCE 5.0
#define DEFAULT_WINDOW 5
#define DEFAULT_FILENAME "test_data.txt"

/* Ограничения и служебные значения */
#define MAX_LINE_LEN 256
#define MAX_WINDOW 100
#define PERCENT 100.0
#define STDIN_NAME "-"
#define UTF8_BOM "\xEF\xBB\xBF"

/** Состояние контролируемого параметра. */
typedef enum {
    STATE_DEVIATION = 0,
    STATE_NORM = 1
} State;

/** Результат чтения одного измерения из потока. */
typedef enum {
    READ_OK,
    READ_BAD,
    READ_END
} ReadStatus;

/** Результат чтения одной строки из потока. */
typedef enum {
    LINE_OK,        /**< строка прочитана целиком */
    LINE_TRUNCATED, /**< строка длиннее буфера, остаток отброшен */
    LINE_EOF        /**< данных больше нет */
} LineStatus;

/** Настройки контроля. */
typedef struct {
    double q0;
    double tolerance;
    int window_size;
    char filename[MAX_LINE_LEN];
} Config;

/** Скользящее окно FIFO на кольцевом буфере. */
typedef struct {
    double data[MAX_WINDOW];
    int head;
    int count;
} Window;

/** Статистика по значениям окна. */
typedef struct {
    double average;
    double percentage;
    int in_range;
    int count;
} Statistics;

/* Ввод и разбор данных */
LineStatus read_line(FILE* stream, char line[], size_t size);
int parse_double(const char* text, double* value);
int parse_int(const char* text, int* value);
ReadStatus read_measurement(FILE* file, double* x);

/* Настройки */
void init_config(Config* cfg);
int set_filename(Config* cfg, const char* name);
int is_stdin_name(const char* name);

/* Расчёт и контроль */
double calc_quality(double x);
double calc_deviation(double q, double q0, double tolerance);
State control_state(double q, double q0, double tolerance);
void window_reset(Window* window);
void add_to_window(Window* window, int window_size, double q);
Statistics calc_statistics(const Window* window, double q0, double tolerance);

/* Вывод и обработка источника данных */
void print_result(double x, double q, State state, double deviation);
int process_source(const Config* cfg);
int append_measurement(const Config* cfg, double x);

#endif /* PROCESS_H */
