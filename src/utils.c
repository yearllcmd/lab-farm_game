#include "utils.h"
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

#define INPUT_FILE "input.txt"
#define OUTPUT_FILE "output.txt"
#define SEARCH_SIZE 64                    // размер поискового слова
#define HIGHLIGHT_SIZE (LINE_SIZE * 3)    // строка со скобками: в худшем случае каждая буква станет [x]
#define RESULT_SIZE (HIGHLIGHT_SIZE * 3)  // та же строка в UTF-8 (до 3 байт на букву)

// читает строку с клавиатуры, возвращает 0 если строка слишком длинная
int try_read_line(char line[], int size)
{
    fflush(stdout);
#ifdef _WIN32
    // в консоли Windows читаем через ReadConsoleW, иначе русские буквы ломаются
    HANDLE console = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode;
    if (GetConsoleMode(console, &mode)) {
        wchar_t wide[LINE_SIZE];
        DWORD count;
        if (!ReadConsoleW(console, wide, LINE_SIZE - 1, &count, NULL) || count == 0) {
            return -1;
        }
        wide[count] = L'\0';
        // нет Enter - строка не влезла, дочитываем остаток
        if (wcschr(wide, L'\n') == NULL) {
            do {
                if (!ReadConsoleW(console, wide, LINE_SIZE - 1, &count, NULL) || count == 0) {
                    return -1;
                }
                wide[count] = L'\0';
            } while (wcschr(wide, L'\n') == NULL);
            return 0;
        }
        wide[wcscspn(wide, L"\r\n")] = L'\0';
        return WideCharToMultiByte(CP_UTF8, 0, wide, -1, line, size, NULL, NULL) != 0;
    }
#endif
    char buffer[LINE_SIZE];
    if (fgets(buffer, sizeof buffer, stdin) == NULL) {
        return -1;
    }
    // нет Enter - строка не влезла, дочитываем остаток
    if (strchr(buffer, '\n') == NULL && !feof(stdin)) {
        int c;
        while ((c = getchar()) != '\n' && c != EOF) {
        }
        return 0;
    }
    buffer[strcspn(buffer, "\r\n")] = '\0';
    if (strlen(buffer) >= (size_t)size) {
        return 0;
    }
    strcpy(line, buffer);
    return 1;
}

// Возвращаем -1 при конце ввода. Все диапазоны меню начинаются с 0 или 1.
int read_number(int min, int max)
{
    char line[LINE_SIZE];
    int status;
    while ((status = try_read_line(line, LINE_SIZE)) >= 0) {
        if (status > 0) {
            char *end;
            errno = 0;
            long number = strtol(line, &end, 10);
            if (end != line) {
                while (isspace((unsigned char)*end)) {
                    end++;
                }
                if (*end == '\0' && errno != ERANGE && number >= min && number <= max) {
                    return (int)number;
                }
            }
        }
        printf("Ошибка! Введите число от %d до %d: ", min, max);
    }
    return -1;
}

int read_text(char text[], int size, const char prompt[])
{
    printf("%s", prompt);
    int status;
    while ((status = try_read_line(text, size)) >= 0) {
        if (status > 0 && text[strspn(text, " \t")] != '\0') {
            return 1;
        }
        printf("Введите непустую строку длиной до %d байт: ", size - 1);
    }
    return 0;
}

// читает строку из файла без '\n', возвращает 0 когда файл кончился
static int read_file_line(FILE *file, char line[], int size)
{
    if (fgets(line, size, file) == NULL) {
        return 0;
    }
    // строка длиннее буфера - пропускаем остаток
    if (strchr(line, '\n') == NULL && !feof(file)) {
        int c;
        while ((c = fgetc(file)) != '\n' && c != EOF) {
        }
    }
    line[strcspn(line, "\r\n")] = '\0';
    return 1;
}

// заполняет каталог стандартными названиями
static void set_default_items(char names[][MAX_NAME_LEN])
{
    const char *const DEFAULT_ITEM_NAMES[MAX_ITEMS] = {
        "Пусто", "Дерево", "Камень", "Семена_пшеницы", "Морковь",
        "Лейка", "Удобрение", "Сорняк", "Сломанная_ветка", "Ржавый_гвоздь"
    };

    for (int id = 0; id < MAX_ITEMS; id++) {
        strcpy(names[id], DEFAULT_ITEM_NAMES[id]);
    }
}

// читает названия из файла (строки вида "1 Дерево")
// возвращает сколько названий загружено, или -1 если файла нет
int load_items(char names[][MAX_NAME_LEN], const char filename[])
{
    set_default_items(names); // чего нет в файле - останется по умолчанию

    FILE *file = fopen(filename, "r");
    if (file == NULL) {
        return -1;
    }

    char line[LINE_SIZE];
    int loaded = 0;
    while (read_file_line(file, line, LINE_SIZE)) {
        char *name;
        errno = 0;
        long id = strtol(line, &name, 10);
        if (name == line || errno == ERANGE || id < 0 || id >= MAX_ITEMS) {
            continue;
        }
        name += strspn(name, " \t");
        if (*name != '\0' && strlen(name) < MAX_NAME_LEN) {
            strcpy(names[id], name);
            loaded++;
        }
    }
    fclose(file);
    return loaded;
}

// UTF-8 -> широкая строка (в ней одна буква = один wchar_t)
static void to_wide(const char text[], wchar_t wide[], int size)
{
#ifdef _WIN32
    if (MultiByteToWideChar(CP_UTF8, 0, text, -1, wide, size) == 0) {
        wide[0] = L'\0';
    }
#else
    if (mbstowcs(wide, text, size) == (size_t)-1) {
        wide[0] = L'\0';
    }
    wide[size - 1] = L'\0';
#endif
}

// широкая строка -> UTF-8
static void from_wide(const wchar_t wide[], char text[], int size)
{
#ifdef _WIN32
    if (WideCharToMultiByte(CP_UTF8, 0, wide, -1, text, size, NULL, NULL) == 0) {
        text[0] = '\0';
    }
#else
    if (wcstombs(text, wide, size) == (size_t)-1) {
        text[0] = '\0';
    }
    text[size - 1] = '\0';
#endif
}

// день после работы (каждые 24 часа - новый день)
void time_advance(struct GameTime *clock, int hours)
{
    int total = clock->hour + hours;
    clock->day += total / HOURS_IN_DAY;
    clock->hour = total % HOURS_IN_DAY;
}

int time_until_night(const struct GameTime *clock)
{
    return (NIGHT_HOUR - clock->hour + HOURS_IN_DAY) % HOURS_IN_DAY;
}

void time_sleep(struct GameTime *clock)
{
    clock->day++;
    clock->hour = START_HOUR;
}

// Если уже перевалило за полночь, утро будет в этот же день.
void time_next_morning(struct GameTime *clock)
{
    if (clock->hour >= START_HOUR) {
        clock->day++;
    }
    clock->hour = START_HOUR;
}

// меняет регистр буквы: п -> П, П -> п (русские буквы идут по алфавиту подряд)
static wchar_t other_case(wchar_t c)
{
    if (c >= L'а' && c <= L'я') {
        return c - L'а' + L'А';
    }
    if (c >= L'А' && c <= L'Я') {
        return c - L'А' + L'а';
    }
    if (c == L'ё') {
        return L'Ё';
    }
    if (c == L'Ё') {
        return L'ё';
    }
    if (iswlower(c)) {
        return towupper(c);
    }
    return towlower(c);
}

// вариант 3: оборачивает каждое вхождение слова в [ ]
// первая буква слова может быть в любом регистре (полив / Полив)
// возвращает сколько раз слово нашлось
static int highlight_word(const wchar_t line[], const wchar_t word[], wchar_t result[])
{
    // второй вариант слова - с первой буквой другого регистра
    wchar_t other[SEARCH_SIZE];
    wcscpy(other, word);
    other[0] = other_case(other[0]);

    int len = wcslen(word);
    int count = 0;
    int r = 0; // куда пишем в result
    int i = 0; // где читаем в line

    while (line[i] != L'\0') {
        if (wcsncmp(line + i, word, len) == 0 || wcsncmp(line + i, other, len) == 0) {
            // нашли: пишем [слово] как оно написано в строке
            result[r++] = L'[';
            for (int k = 0; k < len; k++) {
                result[r++] = line[i + k];
            }
            result[r++] = L']';
            i += len;
            count++;
        } else {
            result[r++] = line[i++]; // обычная буква - копируем
        }
    }
    result[r] = L'\0';
    return count;
}

void print_time(int day, int hour)
{
    printf("Текущее время: День %d, %02d:00\n", day, hour);
}

void clear_screen(void)
{
#ifdef _WIN32
    HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode;
    if (!GetConsoleMode(console, &mode) ||
        !SetConsoleMode(console, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING)) {
        return;
    }
#else
    if (!isatty(STDOUT_FILENO)) {
        return;
    }
#endif
    printf("\033[2J\033[H");
}

// найденная статья с её номером, out - экран или файл
static void print_article(FILE *out, int number, const char text[])
{
    fprintf(out, "Статья %d: %s\n", number, text);
}

// итог поиска, out - экран или файл
static void print_search_total(FILE *out, int found)
{
    if (found == 0) {
        fprintf(out, "Ничего не найдено\n");
    } else {
        fprintf(out, "Найдено статей: %d\n", found);
    }
}

// [9] вариант 3 - поиск по энциклопедии: input.txt -> экран и output.txt
void menu_search_encyclopedia(void)
{
    FILE *input = fopen(INPUT_FILE, "r");
    if (input == NULL) {
        printf("Ошибка: файл %s не найден\n", INPUT_FILE);
        return;
    }
    char word[SEARCH_SIZE];
    if (!read_text(word, SEARCH_SIZE, "Слово для поиска: ")) {
        fclose(input);
        return;
    }
    FILE *output = fopen(OUTPUT_FILE, "w"); // "w" - перезаписать файл
    if (output == NULL) {
        printf("Ошибка: не удалось создать %s\n", OUTPUT_FILE);
        fclose(input);
        return;
    }

    wchar_t wide_word[SEARCH_SIZE];
    to_wide(word, wide_word, SEARCH_SIZE);

    fprintf(output, "Поиск: %s\n", word);

    char line[LINE_SIZE];
    wchar_t wide_line[LINE_SIZE];
    wchar_t wide_result[HIGHLIGHT_SIZE];
    char result[RESULT_SIZE];
    int number = 0; // номер статьи
    int found = 0;  // сколько статей нашлось

    while (read_file_line(input, line, LINE_SIZE)) {
        if (strlen(line) == 0) { // пустые строки - не статьи
            continue;
        }
        number++;
        to_wide(line, wide_line, LINE_SIZE);
        if (highlight_word(wide_line, wide_word, wide_result) > 0) {
            from_wide(wide_result, result, RESULT_SIZE);
            print_article(stdout, number, result);
            print_article(output, number, result);
            found++;
        }
    }
    print_search_total(stdout, found);
    print_search_total(output, found);

    fclose(input);
    fclose(output);
    printf("Результат записан в %s\n", OUTPUT_FILE);
}
