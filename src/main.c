// Весёлый фермер, лаба 3, вариант 3

// подключаем библиотеки
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <locale.h>
#include <time.h>
#include "map.h"
#include "utils.h"

// windows.h только для Windows (русские буквы в консоли)
#ifdef _WIN32
#include <windows.h>
#endif

// константы рюкзака и предметов
#define INVENTORY_SIZE 10
#define EMPTY 0

// файлы
#define DIARY_FILE "diary.txt"

// пункты меню
enum Menu {
    MENU_EXIT,
    MENU_CLOCK,
    MENU_WORK,
    MENU_SHOW,
    MENU_PUT,
    MENU_DROP,
    MENU_CLEAN,
    MENU_SEARCH,
    MENU_DIARY,
    MENU_ENCYCLOPEDIA,
    MENU_ADVENTURE,
    MENU_COUNT // сколько всего пунктов
};

// предмет не найден в каталоге
#define NOT_FOUND -1

// стандартные названия, если items.txt не найден (индекс = id предмета)

// ===== ввод =====

int ask_menu_choice(void)
{
    printf("Выберите пункт: ");
    return read_number(MENU_EXIT, MENU_COUNT - 1);
}

// название предмета, не пустое
void ask_item_name(char name[])
{
    printf("Название предмета: ");
    while (!read_line(name, MAX_NAME_LEN) || strlen(name) == 0) {
        printf("Ошибка! Название от 1 до %d символов: ", MAX_NAME_LEN - 1);
    }
}

int ask_slot(void)
{
    printf("Номер слота (0-%d): ", INVENTORY_SIZE - 1);
    return read_number(0, INVENTORY_SIZE - 1);
}

int ask_item_id(void)
{
    printf("ID предмета (%d-%d): ", MIN_ITEM_ID, MAX_ITEM_ID);
    return read_number(MIN_ITEM_ID, MAX_ITEM_ID);
}

// ===== обработка =====

// убирает все предметы с этим id, возвращает сколько слотов очищено
int clean_trash(int inventory[], int id)
{
    int count = 0; // счётчик удалённых слотов
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (inventory[i] == id) { // если находит нужный айди то...
            inventory[i] = EMPTY; // удаляет этот предмет после чего...
            count++;              // увеличивает счётчик на 1
        }
    }
    return count;
}

// ищет id по названию, NOT_FOUND если такого нет
int find_item_id(char names[][MAX_NAME_LEN], const char name[])
{
    for (int id = 0; id < MAX_ITEMS; id++) {
        if (strcmp(names[id], name) == 0) { // 0 - строки одинаковые
            return id;
        }
    }
    return NOT_FOUND;
}

// записывает в slots номера слотов с этим id, возвращает сколько нашлось
int find_item_slots(int inventory[], int id, int slots[])
{
    int found = 0;
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (inventory[i] == id) {
            slots[found] = i;
            found++;
        }
    }
    return found;
}

// ===== вывод =====

void print_menu(const char name[])
{
    printf("\n===== Фермер %s =====\n", name);
    printf("[0] Выход\n"
           "[1] Посмотреть на часы\n"
           "[2] Промотать время (Поработать)\n"
           "[3] Посмотреть инвентарь\n"
           "[4] Положить предмет в слот\n"
           "[5] Выбросить предмет\n"
           "[6] Очистка от мусора\n"
           "[7] Поиск предмета в рюкзаке по названию\n"
           "[8] Записать состояние в дневник фермера\n"
           "[9] Расшифровать старые записи (поиск по энциклопедии)\n"
           "[10] Отправиться в приключение\n");
}

// название берём из каталога по id предмета
void print_inventory(int inventory[], char names[][MAX_NAME_LEN])
{
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        printf("Слот %d: [%d] - %s\n", i, inventory[i], names[inventory[i]]);
    }
}

// сводка для дневника, out - экран (stdout) или файл
void print_summary(FILE *out, const char name[], int day, int hour,
                   int inventory[], char names[][MAX_NAME_LEN])
{
    fprintf(out, "===== Дневник фермера =====\n");
    fprintf(out, "Фермер: %s\n", name);
    fprintf(out, "Время: День %d, %02d:00\n", day, hour);
    fprintf(out, "Инвентарь:\n");
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        fprintf(out, "  Слот %d: %s\n", i, names[inventory[i]]);
    }
    fprintf(out, "\n");
}

// ===== пункты меню =====

// [4] положить предмет в слот
void menu_put_item(int inventory[], char names[][MAX_NAME_LEN])
{
    int slot = ask_slot();
    int id = ask_item_id();
    inventory[slot] = id;
    printf("В слот %d положен предмет: %s\n", slot, names[id]);
}

// [5] выбросить предмет
void menu_drop_item(int inventory[])
{
    int slot = ask_slot();
    inventory[slot] = EMPTY;
    printf("Слот %d очищен\n", slot);
}

// [6] очистка от мусора (вариант 5 из лабы 2)
void menu_clean_trash(int inventory[])
{
    printf("Мусор - ");
    int id = ask_item_id();
    printf("Очищено слотов: %d\n", clean_trash(inventory, id));
}

// [7] поиск предмета по названию
void menu_search_item(int inventory[], char names[][MAX_NAME_LEN])
{
    char name[MAX_NAME_LEN];
    ask_item_name(name);

    int id = find_item_id(names, name);
    if (id == NOT_FOUND) {
        printf("Предмета \"%s\" нет в каталоге\n", name);
        return;
    }

    int slots[INVENTORY_SIZE];
    int found = find_item_slots(inventory, id, slots);
    if (found == 0) {
        printf("Предмета \"%s\" нет в рюкзаке\n", name);
        return;
    }

    printf("\"%s\" (ID %d) лежит в слотах:", name, id);
    for (int i = 0; i < found; i++) {
        printf(" %d", slots[i]);
    }
    printf("\n");
}

// [8] запись в дневник: на экран и в конец diary.txt
void menu_write_diary(const char name[], int day, int hour,
                      int inventory[], char names[][MAX_NAME_LEN])
{
    print_summary(stdout, name, day, hour, inventory, names);

    FILE *file = fopen(DIARY_FILE, "a"); // "a" - дописать в конец
    if (file == NULL) {
        printf("Ошибка: не удалось открыть %s\n", DIARY_FILE);
        return;
    }
    print_summary(file, name, day, hour, inventory, names);
    fclose(file);
    printf("Записано в %s\n", DIARY_FILE);
}

// главная функция, отсюда стартует программа
// Поход продолжается, пока фермер не вернётся домой.
static void menu_adventure(void)
{
    struct Map map = {0};
    if (!map_generate(&map, 1)) {
        puts("Не удалось создать карту.");
        return;
    }
    int x = map.start_x;
    int y = map.start_y;
    enum Direction slide = DIR_NONE;

    for (;;) {
        printf("\nПодземелье, этаж %d\n", map.depth);
        map_print(&map, x, y);
        enum Direction direction = slide;
        if (slide == DIR_NONE) {
            printf("W/A/S/D — шаг, Q — домой с лестницы U: ");
            char line[LINE_SIZE];
            int status = try_read_line(line, LINE_SIZE);
            if (status < 0) {
                break;
            }
            direction = status ? parse_direction(line) : DIR_NONE;
        } else {
            puts("Лёд! Фермер скользит дальше.");
        }

        if (direction == DIR_QUIT) {
            if (map.cells[y][x] == TILE_UP) {
                puts("Фермер вернулся домой.");
                break;
            }
            puts("Чтобы уйти домой, встаньте на лестницу U.");
            continue;
        }
        if (direction == DIR_NONE) {
            puts("Введите одну клавишу: W, A, S, D или Q.");
            continue;
        }

        int new_x = x;
        int new_y = y;
        map_target(direction, &new_x, &new_y);
        if (!map_can_enter(&map, new_x, new_y)) {
            puts("На пути препятствие.");
            slide = DIR_NONE;
            continue;
        }
        if (map.cells[new_y][new_x] == TILE_DOWN) {
            slide = DIR_NONE;
            struct Map next = {0};
            if (!map_generate(&next, map.depth + 1)) {
                puts("Не удалось создать новый этаж.");
                continue;
            }
            map_clear(&map);
            map = next;
            x = map.start_x;
            y = map.start_y;
        } else {
            x = new_x;
            y = new_y;
            // На льду запоминаем направление, на обычной клетке сбрасываем.
            slide = map.cells[y][x] == TILE_ICE ? direction : DIR_NONE;
        }
    }
    map_clear(&map);
}

int main(void)
{
    // русские буквы в консоли
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#else
    setlocale(LC_ALL, "");
#endif
    srand((unsigned)time(NULL));

    // имя фермера (+1 место под '\0')
    char farmer_name[MAX_FARMER_NAME + 1];
    ask_farmer_name(farmer_name);
    printf("Привет, %s! Добро пожаловать на ферму.\n", farmer_name);

    // каталог предметов из файла
    char item_names[MAX_ITEMS][MAX_NAME_LEN];
    int loaded = load_items(item_names, ITEMS_FILE);
    if (loaded < 0) {
        printf("Внимание: файл %s не найден, названия предметов по умолчанию\n", ITEMS_FILE);
    } else {
        printf("Загружено названий из %s: %d\n", ITEMS_FILE, loaded);
    }

    // игровое время: день 1, 08:00
    int current_day = START_DAY;
    int current_hour = START_HOUR;

    // рюкзак (7, 8, 9 - мусор)
    int inventory[INVENTORY_SIZE] = {1, 7, 3, 7, 2, 9, 7, 0, 8, 9};

    int choice, hours;

    // главный цикл игры, крутится пока не выбран выход
    do {
        print_menu(farmer_name);
        choice = ask_menu_choice();

        switch (choice) {
        case MENU_EXIT:
            printf("Пока!\n");
            break;
        case MENU_CLOCK:
            print_time(current_day, current_hour);
            break;
        case MENU_WORK:
            hours = ask_work_hours();
            current_day = day_after_work(current_day, current_hour, hours);
            current_hour = hour_after_work(current_hour, hours);
            print_time(current_day, current_hour);
            break;
        case MENU_SHOW:
            print_inventory(inventory, item_names);
            break;
        case MENU_PUT:
            menu_put_item(inventory, item_names);
            break;
        case MENU_DROP:
            menu_drop_item(inventory);
            break;
        case MENU_CLEAN:
            menu_clean_trash(inventory);
            break;
        case MENU_SEARCH:
            menu_search_item(inventory, item_names);
            break;
        case MENU_DIARY:
            menu_write_diary(farmer_name, current_day, current_hour, inventory, item_names);
            break;
        case MENU_ENCYCLOPEDIA:
            menu_search_encyclopedia();
            break;
        case MENU_ADVENTURE:
            menu_adventure();
            break;
        // на всякий случай
        default:
            printf("Нет такого пункта\n");
            break;
        }
    } while (choice != MENU_EXIT);

    return 0;
}
