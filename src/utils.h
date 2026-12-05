#ifndef UTILS_H
#define UTILS_H

#define MAX_ITEMS 10
#define MAX_NAME_LEN 32
#define MIN_ITEM_ID 1
#define MAX_ITEM_ID (MAX_ITEMS - 1)
#define ITEMS_FILE "items.txt"
#define DIARY_FILE "diary.txt"
#define START_DAY 1
#define START_HOUR 8
#define HOURS_IN_DAY 24
#define NIGHT_HOUR 2
#define LINE_SIZE 256
#define MAX_FARMER_NAME 32

int try_read_line(char line[], int size);
int read_number(int min, int max);
int read_text(char text[], int size, const char prompt[]);
int load_items(char names[][MAX_NAME_LEN], const char filename[]);
void print_time(int day, int hour);
void clear_screen(void);
struct GameTime {
    int day, hour;
};
void time_advance(struct GameTime *clock, int hours);
int time_until_night(const struct GameTime *clock);
void time_sleep(struct GameTime *clock);
void time_next_morning(struct GameTime *clock);
void menu_search_encyclopedia(void);

#endif
