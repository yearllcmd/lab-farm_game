#include "player.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DIARY_FILE "diary.txt"
#define NOT_FOUND -1
#define BASE_HP 100
#define BASE_STAMINA 50
#define BASE_ATTACK 5
#define BASE_DEFENSE 2
#define BASE_CRIT_CHANCE 20
#define BASE_DODGE_CHANCE 10

struct Player *player_create(const char name[])
{
    struct Player *player = calloc(1, sizeof *player);
    if (player == NULL) {
        return NULL;
    }

    snprintf(player->name, sizeof player->name, "%s", name);
    player->max_hp = player->hp = BASE_HP;
    player->max_stamina = player->stamina = BASE_STAMINA;
    player->attack = BASE_ATTACK;
    player->defense = BASE_DEFENSE;
    player->crit_chance = BASE_CRIT_CHANCE;
    player->dodge_chance = BASE_DODGE_CHANCE;
    const int starting_items[INVENTORY_SIZE] = {1, 7, 3, 7, 2, 9, 7, 0, 8, 9};
    memcpy(player->inventory, starting_items, sizeof starting_items);
    return player;
}

void player_destroy(struct Player *player)
{
    if (player != NULL) {
        printf("Память структуры по адресу %p освобождена\n", (void *)player);
        free(player);
    }
}

void player_restore(struct Player *player)
{
    player->hp = player->max_hp;
    player->stamina = player->max_stamina;
}

void player_spend_stamina(struct Player *player, int amount)
{
    player->stamina = player->stamina >= amount ? player->stamina - amount : 0;
}

int player_store_item(struct Player *player, int id)
{
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (player->inventory[i] == EMPTY) {
            player->inventory[i] = id;
            return 1;
        }
    }
    return 0;
}

void player_recover(struct Player *player, int hp, int stamina)
{
    player->hp += hp;
    player->stamina += stamina;
    if (player->hp > player->max_hp) {
        player->hp = player->max_hp;
    }
    if (player->stamina > player->max_stamina) {
        player->stamina = player->max_stamina;
    }
}

static void update_max_stats(struct Player *player)
{
    // Считаем от базы, чтобы бонусы не копились при повторном надевании.
    player->max_hp = BASE_HP;
    player->max_stamina = BASE_STAMINA;
    for (int i = 0; i < EQUIP_COUNT; i++) {
        player->max_hp += player->equipment[i].hp_bonus;
        player->max_stamina += player->equipment[i].stamina_bonus;
    }
    if (player->hp > player->max_hp) {
        player->hp = player->max_hp;
    }
    if (player->stamina > player->max_stamina) {
        player->stamina = player->max_stamina;
    }
}

void player_set_equipment(struct Player *player, const struct Equipment *item)
{
    player->equipment[item->slot] = *item;
    update_max_stats(player);
}

static void print_equipment(const struct Player *player)
{
    const char *const slots[EQUIP_COUNT] = {"Голова", "Тело", "Обувь"};
    for (int i = 0; i < EQUIP_COUNT; i++) {
        const char *name = player->equipment[i].name;
        printf("%s: %s\n", slots[i], name == NULL ? "пусто" : name);
    }
}

void menu_equipment(struct Player *player)
{
    const struct Equipment available[EQUIP_COUNT] = {
        {"Шляпа фермера", EQUIP_HEAD, 10, 0},
        {"Рабочая куртка", EQUIP_BODY, 20, 0},
        {"Походные ботинки", EQUIP_FEET, 0, 15}
    };

    for (;;) {
        print_equipment(player);
        puts("[0] Назад");
        for (int i = 0; i < EQUIP_COUNT; i++) {
            const struct Equipment *item = &available[i];
            const char *action = player->equipment[i].name == NULL ? "Надеть" : "Снять";
            printf("[%d] %s: %s (+%d HP, +%d выносливости)\n", i + 1, action,
                   item->name, item->hp_bonus, item->stamina_bonus);
        }
        int choice = read_number(0, EQUIP_COUNT);
        if (choice <= 0) {
            return;
        }
        const struct Equipment *item = &available[choice - 1];
        if (player->equipment[item->slot].name == NULL) {
            player_set_equipment(player, item);
        } else {
            const struct Equipment empty = {.slot = item->slot};
            player_set_equipment(player, &empty);
        }
        printf("HP: %d/%d | Выносливость: %d/%d\n",
               player->hp, player->max_hp, player->stamina, player->max_stamina);
    }
}

static int ask_slot(void)
{
    printf("Номер слота (0-%d): ", INVENTORY_SIZE - 1);
    return read_number(0, INVENTORY_SIZE - 1);
}

static int ask_item_id(void)
{
    printf("ID предмета (%d-%d): ", MIN_ITEM_ID, MAX_ITEM_ID);
    return read_number(MIN_ITEM_ID, MAX_ITEM_ID);
}

// убирает все предметы с этим id, возвращает сколько слотов очищено
static int clean_trash(int inventory[], int id)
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
static int find_item_id(char names[][MAX_NAME_LEN], const char name[])
{
    for (int id = 0; id < MAX_ITEMS; id++) {
        if (strcmp(names[id], name) == 0) { // 0 - строки одинаковые
            return id;
        }
    }
    return NOT_FOUND;
}

// записывает в slots номера слотов с этим id, возвращает сколько нашлось
static int find_item_slots(int inventory[], int id, int slots[])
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

// название берём из каталога по id предмета
static void print_inventory(const int inventory[], char names[][MAX_NAME_LEN])
{
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        printf("Слот %d: [%d] - %s\n", i, inventory[i], names[inventory[i]]);
    }
}

void player_print(const struct Player *player, int day, int hour,
                  char names[][MAX_NAME_LEN])
{
    printf("Фермер: %s\n", player->name);
    printf("HP: %d/%d | Выносливость: %d/%d | Золото: %d\n",
           player->hp, player->max_hp, player->stamina, player->max_stamina, player->gold);
    print_time(day, hour);
    printf("Атака: %d | Защита: %d\n", player->attack, player->defense);
    printf("Крит: %d%% | Уклонение: %d%%\n", player->crit_chance, player->dodge_chance);
    print_inventory(player->inventory, names);
    print_equipment(player);
}

// сводка для дневника, out - экран (stdout) или файл
static void print_summary(FILE *out, const char name[], int day, int hour,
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

// [4] положить предмет в слот
void menu_put_item(int inventory[], char names[][MAX_NAME_LEN])
{
    int slot = ask_slot();
    if (slot < 0) {
        return;
    }
    int id = ask_item_id();
    if (id < 0) {
        return;
    }
    inventory[slot] = id;
    printf("В слот %d положен предмет: %s\n", slot, names[id]);
}

// [5] выбросить предмет
void menu_drop_item(int inventory[])
{
    int slot = ask_slot();
    if (slot < 0) {
        return;
    }
    inventory[slot] = EMPTY;
    printf("Слот %d очищен\n", slot);
}

// [6] очистка от мусора (вариант 5 из лабы 2)
void menu_clean_trash(int inventory[])
{
    printf("Мусор - ");
    int id = ask_item_id();
    if (id < 0) {
        return;
    }
    printf("Очищено слотов: %d\n", clean_trash(inventory, id));
}

// [7] поиск предмета по названию
void menu_search_item(int inventory[], char names[][MAX_NAME_LEN])
{
    char name[MAX_NAME_LEN];
    if (!read_text(name, MAX_NAME_LEN, "Название предмета: ")) {
        return;
    }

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
