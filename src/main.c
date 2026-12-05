// Весёлый фермер

// подключаем библиотеки
#include <stdio.h>
#include <stdlib.h>
#include <locale.h>
#include <time.h>
#include "map.h"
#include "player.h"
#include "utils.h"

// windows.h только для Windows (русские буквы в консоли)
#ifdef _WIN32
#include <windows.h>
#endif

// пункты меню
enum Menu {
    MENU_EXIT,
    MENU_CREATE,
    MENU_CARD,
    MENU_CLOCK,
    MENU_PUT,
    MENU_DROP,
    MENU_CLEAN,
    MENU_SEARCH,
    MENU_DIARY,
    MENU_ENCYCLOPEDIA,
    MENU_ADVENTURE,
    MENU_WORK,
    MENU_COUNT // сколько всего пунктов
};

static int ask_menu_choice(void)
{
    printf("Выберите пункт: ");
    return read_number(MENU_EXIT, MENU_COUNT - 1);
}

static void print_menu(const struct Player *player)
{
    printf("\n===== %s =====\n", player == NULL ? "Весёлый фермер" : player->name);
    printf("[0] Выход\n"
           "[1] Создать / пересоздать персонажа\n"
           "[2] Карточка персонажа\n"
           "[3] Посмотреть на часы\n"
           "[4] Положить предмет в слот\n"
           "[5] Выбросить предмет\n"
           "[6] Очистка от мусора\n"
           "[7] Поиск предмета в рюкзаке по названию\n"
           "[8] Записать состояние в дневник фермера\n"
           "[9] Расшифровать старые записи (поиск по энциклопедии)\n"
           "[10] Отправиться в приключение\n"
           "[11] Промотать время (Поработать)\n");
}

static void menu_create_player(struct Player **player)
{
    if (*player != NULL) {
        printf("Удалить текущего персонажа? 0 — нет, 1 — да: ");
        if (read_number(0, 1) != 1) {
            return;
        }
    }

    char name[MAX_FARMER_NAME + 1];
    if (!read_text(name, sizeof name, "Как зовут фермера? ")) {
        return;
    }
    struct Player *next = player_create(name);
    if (next == NULL) {
        puts("Не удалось создать персонажа.");
        return;
    }
    player_destroy(*player);
    *player = next;
    printf("Привет, %s! Добро пожаловать на ферму.\n", next->name);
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

    struct Player *player = NULL;
    for (;;) {
        print_menu(player);
        int choice = ask_menu_choice();
        if (choice <= MENU_EXIT) {
            break;
        }
        if (player == NULL && choice != MENU_CREATE && choice != MENU_CLOCK && choice != MENU_WORK) {
            puts("Сначала создайте персонажа.");
            continue;
        }

        switch (choice) {
        case MENU_CREATE:
            menu_create_player(&player);
            break;
        case MENU_CARD:
            player_print(player, current_day, current_hour, item_names);
            break;
        case MENU_CLOCK:
            print_time(current_day, current_hour);
            break;
        case MENU_WORK: {
            int hours = ask_work_hours();
            if (hours > 0) {
                current_day = day_after_work(current_day, current_hour, hours);
                current_hour = hour_after_work(current_hour, hours);
                print_time(current_day, current_hour);
            }
            break;
        }
        case MENU_PUT:
            menu_put_item(player->inventory, item_names);
            break;
        case MENU_DROP:
            menu_drop_item(player->inventory);
            break;
        case MENU_CLEAN:
            menu_clean_trash(player->inventory);
            break;
        case MENU_SEARCH:
            menu_search_item(player->inventory, item_names);
            break;
        case MENU_DIARY:
            menu_write_diary(player->name, current_day, current_hour, player->inventory, item_names);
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
    }

    player_destroy(player);
    puts("Пока!");
    return 0;
}
