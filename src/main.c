// Весёлый фермер

// подключаем библиотеки
#include <stdio.h>
#include <stdlib.h>
#include <locale.h>
#include <time.h>
#include "adventure.h"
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
    MENU_DAY,
    MENU_PUT,
    MENU_DROP,
    MENU_CLEAN,
    MENU_SEARCH,
    MENU_DIARY,
    MENU_ENCYCLOPEDIA,
    MENU_ADVENTURE,
    MENU_EQUIPMENT,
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
           "[3] Режим дня (часы, ожидание, сон)\n"
           "[4] Положить предмет в слот\n"
           "[5] Выбросить предмет\n"
           "[6] Очистка от мусора\n"
           "[7] Поиск предмета в рюкзаке по названию\n"
           "[8] Записать состояние в дневник фермера\n"
           "[9] Расшифровать старые записи (поиск по энциклопедии)\n"
           "[10] Отправиться в приключение\n"
           "[11] Управление снаряжением\n");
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

static void menu_day(struct Player *player, struct GameTime *clock)
{
    puts("[0] Назад\n[1] Посмотреть на часы\n[2] Ждать\n[3] Лечь спать");
    int action = read_number(0, 3);
    if (action == 2) {
        int limit = time_until_night(clock);
        if (limit == 0) {
            puts("Уже 02:00. Пора спать.");
            return;
        }
        printf("Сколько часов ждать (1-%d)? ", limit);
        int hours = read_number(1, limit);
        if (hours < 0) {
            return;
        }
        time_advance(clock, hours);
    } else if (action == 3) {
        if (player == NULL) {
            puts("Сначала создайте персонажа.");
            return;
        }
        time_sleep(clock);
        player_restore(player);
    } else if (action != 1) {
        return;
    }
    print_time(clock->day, clock->hour);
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
    struct GameTime clock = {START_DAY, START_HOUR};

    struct Player *player = NULL;
    for (;;) {
        print_menu(player);
        int choice = ask_menu_choice();
        if (choice <= MENU_EXIT) {
            break;
        }
        if (player == NULL && choice != MENU_CREATE && choice != MENU_DAY) {
            puts("Сначала создайте персонажа.");
            continue;
        }

        switch (choice) {
        case MENU_CREATE:
            menu_create_player(&player);
            break;
        case MENU_CARD:
            player_print(player, clock.day, clock.hour, item_names);
            break;
        case MENU_DAY:
            menu_day(player, &clock);
            break;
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
            menu_write_diary(player->name, clock.day, clock.hour, player->inventory, item_names);
            break;
        case MENU_ENCYCLOPEDIA:
            menu_search_encyclopedia();
            break;
        case MENU_ADVENTURE:
            adventure_run(player, &clock, item_names);
            break;
        case MENU_EQUIPMENT:
            menu_equipment(player);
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
