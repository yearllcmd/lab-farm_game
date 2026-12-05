#ifndef UTILS_H
#define UTILS_H

#define MAX_ITEMS 10
#define MAX_NAME_LEN 32
#define MIN_ITEM_ID 1
#define MAX_ITEM_ID (MAX_ITEMS - 1)
#define ITEMS_FILE "items.txt"
#define START_DAY 1
#define START_HOUR 8
#define HOURS_IN_DAY 24
#define LINE_SIZE 256
#define MAX_FARMER_NAME 32

int try_read_line(char line[], int size);
int read_line(char line[], int size);
int read_number(int min, int max);
void ask_farmer_name(char name[]);
int ask_work_hours(void);
int load_items(char names[][MAX_NAME_LEN], const char filename[]);
int day_after_work(int day, int hour, int hours);
int hour_after_work(int hour, int hours);
void print_time(int day, int hour);
void menu_search_encyclopedia(void);

#endif
