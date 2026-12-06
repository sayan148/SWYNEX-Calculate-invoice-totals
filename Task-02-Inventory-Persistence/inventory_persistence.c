#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>

#define LINE_CAP 512
#define ID_CAP 64
#define NAME_CAP 96
#define MAX_ITEMS 1000
#define HEADER "item_id,name,quantity,unit_price,stock"

typedef struct {
    char item_id[ID_CAP];
    char name[NAME_CAP];
    long long quantity;
    long long unit_price;
    long long stock;
} Item;

static int parse_nonnegative(const char *s, long long *out) {
    char *end = NULL;
    long long value;
    if (!s || !*s) return 0;
    errno = 0;
    value = strtoll(s, &end, 10);
    if (errno || end == s || *end != '\0' || value < 0) return 0;
    *out = value;
    return 1;
}

static int parse_row(char *line, Item *item) {
    char *fields[5];
    char *p = line;
    for (int i = 0; i < 4; ++i) {
        fields[i] = p;
        char *comma = strchr(p, ',');
        if (!comma) return 0;
        *comma = '\0';
        p = comma + 1;
    }
    fields[4] = p;
    fields[4][strcspn(fields[4], "\r\n")] = '\0';
    if (!*fields[0] || strlen(fields[0]) >= ID_CAP || !*fields[1] ||
        strlen(fields[1]) >= NAME_CAP || strchr(fields[1], ',')) return 0;
    strcpy(item->item_id, fields[0]);
    strcpy(item->name, fields[1]);
    return parse_nonnegative(fields[2], &item->quantity) &&
           parse_nonnegative(fields[3], &item->unit_price) &&
           parse_nonnegative(fields[4], &item->stock);
}

static int find_item(const Item items[], int count, const char *id) {
    for (int i = 0; i < count; ++i)
        if (strcmp(items[i].item_id, id) == 0) return i;
    return -1;
}

static int load_items(const char *path, Item items[], int *count) {
    FILE *fp = fopen(path, "r");
    char line[LINE_CAP];
    *count = 0;
    if (!fp) {
        fprintf(stderr, "ERROR: cannot open inventory file '%s'\n", path);
        return 0;
    }
    if (!fgets(line, sizeof line, fp)) {
        fprintf(stderr, "ERROR: inventory file is empty\n"); fclose(fp); return 0;
    }
    line[strcspn(line, "\r\n")] = '\0';
    if (strcmp(line, HEADER) != 0) {
        fprintf(stderr, "ERROR: unexpected CSV header\n"); fclose(fp); return 0;
    }
    while (fgets(line, sizeof line, fp)) {
        Item item;
        if (strspn(line, "\r\n") == strlen(line)) continue;
        if (*count >= MAX_ITEMS || !parse_row(line, &item)) {
            fprintf(stderr, "ERROR: invalid row or inventory capacity exceeded\n");
            fclose(fp); return 0;
        }
        if (find_item(items, *count, item.item_id) >= 0) {
            fprintf(stderr, "ERROR: duplicate item_id '%s'\n", item.item_id);
            fclose(fp); return 0;
        }
        items[(*count)++] = item;
    }
    if (ferror(fp)) { fprintf(stderr, "ERROR: read failure\n"); fclose(fp); return 0; }
    fclose(fp);
    return 1;
}

static int save_items(const char *path, const Item items[], int count) {
    char temp_path[LINE_CAP];
    if (snprintf(temp_path, sizeof temp_path, "%s.tmp", path) >= (int)sizeof temp_path) {
        fprintf(stderr, "ERROR: file path too long\n"); return 0;
    }
    FILE *fp = fopen(temp_path, "w");
    if (!fp) { fprintf(stderr, "ERROR: cannot create temporary file\n"); return 0; }
    fprintf(fp, HEADER "\n");
    for (int i = 0; i < count; ++i) {
        fprintf(fp, "%s,%s,%lld,%lld,%lld\n", items[i].item_id, items[i].name,
                items[i].quantity, items[i].unit_price, items[i].stock);
    }
    if (fclose(fp) != 0) {
        fprintf(stderr, "ERROR: could not finish writing inventory\n");
        remove(temp_path); return 0;
    }
    if (rename(temp_path, path) != 0) {
        fprintf(stderr, "ERROR: could not replace inventory file: %s\n", strerror(errno));
        remove(temp_path); return 0;
    }
    return 1;
}

static void print_items(const Item items[], int count) {
    printf("%-14s %-14s %10s %16s %10s\n", "ITEM_ID", "NAME", "QUANTITY", "UNIT_PRICE_CENTS", "STOCK");
    printf("--------------------------------------------------------------------------\n");
    for (int i = 0; i < count; ++i)
        printf("%-14s %-14s %10lld %16lld %10lld\n", items[i].item_id, items[i].name,
               items[i].quantity, items[i].unit_price, items[i].stock);
    printf("Records: %d\n", count);
}

static int command_init(const char *source, const char *store) {
    Item items[MAX_ITEMS]; int count;
    FILE *existing = fopen(store, "r");
    if (existing) { fclose(existing); fprintf(stderr, "ERROR: '%s' already exists; refusing to overwrite it\n", store); return 1; }
    if (!load_items(source, items, &count)) return 1;
    if (!save_items(store, items, count)) return 1;
    printf("Initialized persistent inventory: %s (%d records)\n", store, count);
    return 0;
}

static int command_list(const char *store) {
    Item items[MAX_ITEMS]; int count;
    if (!load_items(store, items, &count)) return 1;
    print_items(items, count);
    return 0;
}

static int command_add(int argc, char **argv) {
    Item items[MAX_ITEMS], item; int count;
    long long quantity, unit_price, stock;
    if (argc != 8) { fprintf(stderr, "Usage: inventory_persistence add STORE ID NAME QUANTITY UNIT_PRICE_CENTS STOCK\n"); return 2; }
    if (!parse_nonnegative(argv[5], &quantity) || !parse_nonnegative(argv[6], &unit_price) ||
        !parse_nonnegative(argv[7], &stock) || !*argv[4] || strlen(argv[4]) >= NAME_CAP || strchr(argv[4], ',')) {
        fprintf(stderr, "ERROR: invalid name or numeric field (use non-negative whole numbers)\n"); return 2;
    }
    if (!load_items(argv[2], items, &count)) return 1;
    if (find_item(items, count, argv[3]) >= 0) { fprintf(stderr, "ERROR: item_id already exists\n"); return 2; }
    if (count >= MAX_ITEMS || !*argv[3] || strlen(argv[3]) >= ID_CAP || strchr(argv[3], ',')) {
        fprintf(stderr, "ERROR: invalid item_id or inventory capacity reached\n"); return 2;
    }
    strcpy(item.item_id, argv[3]); strcpy(item.name, argv[4]);
    item.quantity = quantity; item.unit_price = unit_price; item.stock = stock;
    items[count++] = item;
    if (!save_items(argv[2], items, count)) return 1;
    printf("Added %s and saved %d inventory records.\n", item.item_id, count);
    return 0;
}

static int command_set_stock(int argc, char **argv) {
    Item items[MAX_ITEMS]; int count; long long stock;
    if (argc != 5) { fprintf(stderr, "Usage: inventory_persistence set-stock STORE ID NEW_STOCK\n"); return 2; }
    if (!parse_nonnegative(argv[4], &stock)) { fprintf(stderr, "ERROR: stock must be a non-negative whole number\n"); return 2; }
    if (!load_items(argv[2], items, &count)) return 1;
    int index = find_item(items, count, argv[3]);
    if (index < 0) { fprintf(stderr, "ERROR: item_id not found\n"); return 2; }
    items[index].stock = stock;
    if (!save_items(argv[2], items, count)) return 1;
    printf("Updated stock for %s to %lld and saved inventory.\n", argv[3], stock);
    return 0;
}

static void usage(const char *program) {
    printf("Inventory Persistence CLI (simulated)\n\n");
    printf("Commands:\n");
    printf("  %s init SOURCE.csv STORE.csv\n", program);
    printf("  %s list STORE.csv\n", program);
    printf("  %s add STORE.csv ID NAME QUANTITY UNIT_PRICE_CENTS STOCK\n", program);
    printf("  %s set-stock STORE.csv ID NEW_STOCK\n", program);
}

int main(int argc, char **argv) {
    if (argc < 2) { usage(argv[0]); return 2; }
    if (strcmp(argv[1], "init") == 0 && argc == 4) return command_init(argv[2], argv[3]);
    if (strcmp(argv[1], "list") == 0 && argc == 3) return command_list(argv[2]);
    if (strcmp(argv[1], "add") == 0) return command_add(argc, argv);
    if (strcmp(argv[1], "set-stock") == 0) return command_set_stock(argc, argv);
    usage(argv[0]);
    return 2;
}
