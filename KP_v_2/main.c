/**
 * @file main.c
 * @brief Диалог с пользователем: меню, настройки и запуск обработки измерений.
 *
 * Запуск без аргументов открывает меню. Запуск с аргументом
 * (`Project1.exe имя_файла` или `Project1.exe -`) сразу обрабатывает файл или
 * стандартный ввод и завершается - так удобно использовать перенаправление ввода.
 */
#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS /* только для MSVC */
#endif

#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "process.h"

#define MENU_PROCESS 1
#define MENU_STDIN 2
#define MENU_ADD 3
#define MENU_SETTINGS 4
#define MENU_EXIT 5

 /**
  * @brief Проверяет, ввёл ли пользователь непустой ответ на запрос настройки.
  *
  * @param status Результат read_line().
  * @param input  Прочитанная строка.
  * @return 1 - ответ введён (в том числе слишком длинный); 0 - пустая строка
  *         или конец ввода, значение нужно оставить прежним.
  */
static int has_answer(LineStatus status, const char* input) {
    return status == LINE_TRUNCATED || (status == LINE_OK && input[0] != '\0');
}

/**
 * @brief Показывает текущие настройки и запрашивает новые значения.
 *
 * Пустой ввод (Enter) оставляет значение без изменений. Некорректные значения
 * отклоняются с сообщением в stderr.
 *
 * @param cfg Настройки, которые изменяются.
 */
static void edit_settings(Config* cfg) {
    char input[MAX_LINE_LEN];
    LineStatus status = LINE_OK;
    double new_value = 0.0;
    int new_window = 0;

    printf("\n--- Настройки ---\n");
    printf("Текущее Q0: %.2f\n", cfg->q0);
    printf("Текущий допуск: +/- %.2f\n", cfg->tolerance);
    printf("Текущий размер окна FIFO: %d\n", cfg->window_size);
    printf("Текущий источник данных: %s\n",
        is_stdin_name(cfg->filename) ? "стандартный ввод (stdin)" : cfg->filename);

    printf("\nВведите новое Q0 (Enter - оставить %.2f): ", cfg->q0);
    status = read_line(stdin, input, sizeof(input));
    if (has_answer(status, input)) {
        if (status == LINE_OK && parse_double(input, &new_value)) {
            cfg->q0 = new_value;
        }
        else {
            fprintf(stderr, "Некорректное число, Q0 не изменено.\n");
        }
    }

    printf("Введите новый допуск (Enter - оставить %.2f): ", cfg->tolerance);
    status = read_line(stdin, input, sizeof(input));
    if (has_answer(status, input)) {
        if (status == LINE_OK && parse_double(input, &new_value) && new_value >= 0.0) {
            cfg->tolerance = new_value;
        }
        else {
            fprintf(stderr, "Допуск должен быть неотрицательным числом, значение не изменено.\n");
        }
    }

    printf("Введите размер окна FIFO (1-%d, Enter - оставить %d): ",
        MAX_WINDOW, cfg->window_size);
    status = read_line(stdin, input, sizeof(input));
    if (has_answer(status, input)) {
        if (status == LINE_OK && parse_int(input, &new_window)
            && new_window > 0 && new_window <= MAX_WINDOW) {
            cfg->window_size = new_window;
        }
        else {
            fprintf(stderr, "Недопустимый размер окна, значение не изменено.\n");
        }
    }

    printf("Введите имя файла (Enter - оставить, '%s' - читать из stdin): ", STDIN_NAME);
    status = read_line(stdin, input, sizeof(input));
    if (has_answer(status, input)) {
        if (status == LINE_OK && set_filename(cfg, input)) {
            printf("Источник данных изменён.\n");
        }
        else {
            fprintf(stderr, "Слишком длинное имя файла, значение не изменено.\n");
        }
    }
    printf("Настройки сохранены.\n");
}

/**
 * @brief Запрашивает значение X и дописывает его в файл данных.
 *
 * Пустой ввод отменяет операцию. Некорректное число отклоняется.
 *
 * @param cfg Настройки (имя файла данных).
 */
static void add_measurement(const Config* cfg) {
    char input[MAX_LINE_LEN];
    LineStatus status = LINE_OK;
    double x = 0.0;

    if (is_stdin_name(cfg->filename)) {
        fprintf(stderr, "Источник данных - stdin, запись невозможна. Укажите файл в настройках.\n");
        return;
    }
    printf("Введите значение X для записи в '%s' (Enter - отмена): ", cfg->filename);
    status = read_line(stdin, input, sizeof(input));
    if (!has_answer(status, input)) {
        printf("Запись отменена.\n");
        return;
    }
    if (status != LINE_OK || !parse_double(input, &x)) {
        fprintf(stderr, "Некорректное число, файл не изменён.\n");
        return;
    }
    if (append_measurement(cfg, x) == 0) {
        printf("Значение %.10g записано в файл '%s'.\n", x, cfg->filename);
    }
    else {
        fprintf(stderr, "ОШИБКА: не удалось записать в файл '%s'.\n", cfg->filename);
    }
}

int main(int argc, char* argv[]) {
    Config cfg;
    Config stdin_cfg;
    char input[MAX_LINE_LEN];
    LineStatus status = LINE_OK;
    int choice = 0;

    setlocale(LC_ALL, "rus");
    setlocale(LC_NUMERIC, "C");

    init_config(&cfg);

    if (argc > 1) {
        if (!set_filename(&cfg, argv[1])) {
            fprintf(stderr, "ОШИБКА: слишком длинное имя файла.\n");
            return EXIT_FAILURE;
        }
        return process_source(&cfg) == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
    }

    printf("Программа мониторинга скорости перемешивания в реакторе.\n");
    printf("Читает значения X из файла или stdin, вычисляет показатель качества Q(X),\n");
    printf("контролирует попадание Q в допуск и считает статистику по окну.\n");

    do {
        printf("\n=== МЕНЮ МОНИТОРИНГА РЕАКТОРА ===\n");
        printf("%d. Обработать файл измерений\n", MENU_PROCESS);
        printf("%d. Обработать стандартный ввод (stdin)\n", MENU_STDIN);
        printf("%d. Добавить измерение в файл\n", MENU_ADD);
        printf("%d. Изменить настройки (Q0, допуск, окно, файл)\n", MENU_SETTINGS);
        printf("%d. Выход\n", MENU_EXIT);
        printf("==================================\n");
        printf("Выберите действие (%d-%d): ", MENU_PROCESS, MENU_EXIT);

        status = read_line(stdin, input, sizeof(input));
        if (status == LINE_EOF) {
            printf("\nВвод завершён. Работа программы окончена.\n");
            break;
        }
        if (status == LINE_TRUNCATED || !parse_int(input, &choice)) {
            fprintf(stderr, "Некорректный ввод. Попробуйте снова.\n");
            choice = 0;
            continue;
        }

        switch (choice) {
        case MENU_PROCESS:
            if (is_stdin_name(cfg.filename)) {
                printf("Введите значения X по одному в строке. "
                    "Конец ввода: Ctrl+Z (Windows) или Ctrl+D (Linux), затем Enter.\n");
            }
            (void)process_source(&cfg);
            break;

        case MENU_STDIN:
            stdin_cfg = cfg;
            (void)set_filename(&stdin_cfg, STDIN_NAME);
            printf("Введите значения X по одному в строке. "
                "Конец ввода: пустая строка не нужна - Ctrl+Z (Windows) или Ctrl+D (Linux), затем Enter.\n");
            (void)process_source(&stdin_cfg);
            break;

        case MENU_ADD:
            add_measurement(&cfg);
            break;

        case MENU_SETTINGS:
            edit_settings(&cfg);
            break;

        case MENU_EXIT:
            printf("Завершение работы программы.\n");
            break;

        default:
            fprintf(stderr, "Неверный выбор. Введите число от %d до %d.\n",
                MENU_PROCESS, MENU_EXIT);
            break;
        }
    } while (choice != MENU_EXIT);

    return 0;
}
