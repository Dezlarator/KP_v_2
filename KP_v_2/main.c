/**
 * @file main.c
 * @brief Диалог с пользователем: меню, настройки и запуск обработки измерений.
 *
 * Запуск без аргументов открывает меню. Запуск с аргументом
 * (`KP_v_2.exe имя_файла` или `KP_v_2.exe -`) сразу обрабатывает файл или
 * стандартный ввод и завершается - так удобно использовать перенаправление ввода.
 */
#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS /* только для MSVC: scanf/fopen помечены как небезопасные */
#endif

#include <locale.h>
#include <stdio.h>
#include "process.h"

#define MENU_PROCESS 1
#define MENU_STDIN 2
#define MENU_ADD 3
#define MENU_SETTINGS 4
#define MENU_EXIT 5

#define SET_Q0 1
#define SET_TOLERANCE 2
#define SET_WINDOW 3
#define SET_FILE 4
#define SET_BACK 5

 /**
  * @brief Показывает текущие настройки и по выбору пользователя меняет одну из них.
  *
  * Некорректные значения отклоняются с сообщением в stderr, настройка при этом
  * не меняется. Имя файла вводится без пробелов, "-" означает stdin.
  *
  * @param cfg Настройки, которые изменяются.
  * @return 1 - ввод продолжается; 0 - достигнут конец ввода.
  */
static int edit_settings(Config* cfg) {
    int choice = 0;
    int new_window = 0;
    double new_value = 0.0;

    printf("\n--- Настройки ---\n");
    printf("%d. Q0 (сейчас %.2f)\n", SET_Q0, cfg->q0);
    printf("%d. Допуск (сейчас +/- %.2f)\n", SET_TOLERANCE, cfg->tolerance);
    printf("%d. Размер окна FIFO (сейчас %d)\n", SET_WINDOW, cfg->window_size);
    printf("%d. Источник данных (сейчас %s)\n", SET_FILE,
        IS_STDIN(cfg->filename) ? "стандартный ввод (stdin)" : cfg->filename);
    printf("%d. Назад\n", SET_BACK);
    printf("Что изменить (%d-%d): ", SET_Q0, SET_BACK);

    if (scanf("%d", &choice) == EOF) {
        return 0;
    }
    switch (choice) {
    case SET_Q0:
        printf("Новое Q0: ");
        if (scanf("%lf", &new_value) == 1) {
            cfg->q0 = new_value;
        }
        else {
            fprintf(stderr, "Некорректное число, Q0 не изменено.\n");
        }
        break;

    case SET_TOLERANCE:
        printf("Новый допуск (не меньше 0): ");
        if (scanf("%lf", &new_value) == 1 && new_value >= 0.0) {
            cfg->tolerance = new_value;
        }
        else {
            fprintf(stderr, "Допуск должен быть неотрицательным числом, значение не изменено.\n");
        }
        break;

    case SET_WINDOW:
        printf("Новый размер окна (1-%d): ", MAX_WINDOW);
        if (scanf("%d", &new_window) == 1 && new_window >= 1 && new_window <= MAX_WINDOW) {
            cfg->window_size = new_window;
        }
        else {
            fprintf(stderr, "Недопустимый размер окна, значение не изменено.\n");
        }
        break;

    case SET_FILE:
        printf("Имя файла без пробелов ('%s' - читать из stdin): ", STDIN_NAME);
        if (scanf("%255s", cfg->filename) != 1) {
            snprintf(cfg->filename, sizeof(cfg->filename), "%s", DEFAULT_FILENAME);
            fprintf(stderr, "Имя не введено, выбран файл по умолчанию.\n");
        }
        break;

    case SET_BACK:
        break;

    default:
        fprintf(stderr, "Неверный выбор.\n");
        break;
    }
    scanf("%*[^\n]"); /* отбросить остаток строки после введённого значения */
    return 1;
}

/**
 * @brief Запрашивает значение X и дописывает его в файл данных.
 *
 * Некорректное число отклоняется, файл при этом не меняется.
 *
 * @param cfg Настройки (имя файла данных).
 */
static void add_measurement(const Config* cfg) {
    double x = 0.0;

    if (IS_STDIN(cfg->filename)) {
        fprintf(stderr, "Источник данных - stdin, запись невозможна. Укажите файл в настройках.\n");
        return;
    }
    printf("Введите значение X для записи в '%s': ", cfg->filename);
    if (scanf("%lf", &x) != 1) {
        fprintf(stderr, "Некорректное число, файл не изменён.\n");
        scanf("%*[^\n]");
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
    int choice = 0;
    int scan_result = 0;
    int running = 1;

    if (setlocale(LC_ALL, "rus") == NULL) {
        fprintf(stderr, "Предупреждение: локаль 'rus' недоступна, русский текст может отображаться неверно.\n");
    }
    setlocale(LC_NUMERIC, "C"); /* дробная часть - точка, независимо от локали */

    init_config(&cfg);

    if (argc > 1) {
        if (snprintf(cfg.filename, sizeof(cfg.filename), "%s", argv[1]) >= (int)sizeof(cfg.filename)) {
            fprintf(stderr, "ОШИБКА: слишком длинное имя файла.\n");
            return 1;
        }
        return process_source(&cfg) == 0 ? 0 : 1;
    }

    printf("Программа мониторинга температуры пара.\n");
    printf("Читает значения X из файла или stdin, вычисляет показатель качества Q(X),\n");
    printf("контролирует попадание Q в допуск и считает статистику по окну.\n");

    while (running) {
        printf("\n=== МЕНЮ МОНИТОРИНГА ТЕМПЕРАТУРЫ ПАРА ===\n");
        printf("%d. Обработать файл измерений\n", MENU_PROCESS);
        printf("%d. Обработать стандартный ввод (stdin)\n", MENU_STDIN);
        printf("%d. Добавить измерение в файл\n", MENU_ADD);
        printf("%d. Изменить настройки (Q0, допуск, окно, файл)\n", MENU_SETTINGS);
        printf("%d. Выход\n", MENU_EXIT);
        printf("=========================================\n");
        printf("Выберите действие (%d-%d): ", MENU_PROCESS, MENU_EXIT);

        scan_result = scanf("%d", &choice);
        if (scan_result == EOF) {
            printf("\nВвод завершён. Работа программы окончена.\n");
            break;
        }
        if (scan_result != 1) {
            fprintf(stderr, "Некорректный ввод. Попробуйте снова.\n");
            scanf("%*[^\n]"); /* отбросить неверную строку */
            continue;
        }

        switch (choice) {
        case MENU_PROCESS:
            if (IS_STDIN(cfg.filename)) {
                printf("Введите значения X через пробел или по одному в строке. "
                    "Конец ввода: Ctrl+Z (Windows) или Ctrl+D (Linux), затем Enter.\n");
                (void)process_source(&cfg);
                running = 0; /* после конца ввода stdin больше читать нельзя */
            }
            else {
                (void)process_source(&cfg);
            }
            break;

        case MENU_STDIN:
            stdin_cfg = cfg;
            snprintf(stdin_cfg.filename, sizeof(stdin_cfg.filename), "%s", STDIN_NAME);
            printf("Введите значения X через пробел или по одному в строке. "
                "Конец ввода: Ctrl+Z (Windows) или Ctrl+D (Linux), затем Enter.\n");
            (void)process_source(&stdin_cfg);
            running = 0; /* после конца ввода stdin больше читать нельзя */
            break;

        case MENU_ADD:
            add_measurement(&cfg);
            break;

        case MENU_SETTINGS:
            running = edit_settings(&cfg);
            break;

        case MENU_EXIT:
            printf("Завершение работы программы.\n");
            running = 0;
            break;

        default:
            fprintf(stderr, "Неверный выбор. Введите число от %d до %d.\n",
                MENU_PROCESS, MENU_EXIT);
            break;
        }
    }
    return 0;
}
