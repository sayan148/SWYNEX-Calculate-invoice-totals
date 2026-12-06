#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <errno.h>
#include <limits.h>

#define LINE_CAP 512
#define ID_CAP 64
#define NAME_CAP 96

typedef struct {
    char item_id[ID_CAP];
    char name[NAME_CAP];
    long long quantity;
    long long unit_price_cents;
    long long stock;
} Item;

static int parse_nonnegative(const char *s, long long *out) {
    char *end = NULL;
    long long value;
    errno = 0;
    if (s == NULL || *s == '\0') return 0;
    value = strtoll(s, &end, 10);
    if (errno != 0 || end == s || *end != '\0' || value < 0) return 0;
    *out = value;
    return 1;
}

static int parse_row(char *line, Item *item) {
    char *fields[5];
    char *p = line;
    int i;
    for (i = 0; i < 4; i++) {
        fields[i] = p;
        char *comma = strchr(p, ',');
        if (!comma) return 0;
        *comma = '\0';
        p = comma + 1;
    }
    fields[4] = p;
    char *newline = strpbrk(fields[4], "\r\n");
    if (newline) *newline = '\0';

    if (strlen(fields[0]) == 0 || strlen(fields[0]) >= ID_CAP ||
        strlen(fields[1]) == 0 || strlen(fields[1]) >= NAME_CAP) return 0;
    strcpy(item->item_id, fields[0]);
    strcpy(item->name, fields[1]);
    return parse_nonnegative(fields[2], &item->quantity) &&
           parse_nonnegative(fields[3], &item->unit_price_cents) &&
           parse_nonnegative(fields[4], &item->stock);
}

int main(int argc, char **argv) {
    const char *input_path = argc > 1 ? argv[1] : "practice-data.csv";
    const char *output_path = argc > 2 ? argv[2] : "invoice-output.txt";
    FILE *in = fopen(input_path, "r");
    FILE *out;
    char line[LINE_CAP];
    int line_no = 0, accepted = 0, rejected = 0;
    long long invoice_total = 0;

    if (!in) {
        fprintf(stderr, "ERROR: cannot open input file: %s\n", input_path);
        return 1;
    }
    out = fopen(output_path, "w");
    if (!out) {
        fprintf(stderr, "ERROR: cannot open output file: %s\n", output_path);
        fclose(in);
        return 1;
    }

    if (!fgets(line, sizeof line, in)) {
        fprintf(stderr, "ERROR: input file is empty or missing header\n");
        fclose(in); fclose(out); remove(output_path);
        return 2;
    }
    line[strcspn(line, "\r\n")] = '\0';
    if (strcmp(line, "item_id,name,quantity,unit_price,stock") != 0) {
        fprintf(stderr, "ERROR: unexpected CSV header\n");
        fclose(in); fclose(out); remove(output_path);
        return 2;
    }

    fprintf(out, "INVENTORY BILLING CLI - SIMULATED INVOICE\n");
    fprintf(out, "Input: %s\n", input_path);
    fprintf(out, "Amounts are integer cents; no tax or discount applied.\n\n");
    fprintf(out, "%-12s %-12s %8s %12s %12s\n",
            "ITEM_ID", "NAME", "QTY", "UNIT_CENTS", "LINE_CENTS");
    fprintf(out, "--------------------------------------------------------------\n");

    while (fgets(line, sizeof line, in)) {
        Item item;
        long long line_total;
        line_no++;
        if (strspn(line, "\r\n") == strlen(line)) continue;
        if (!parse_row(line, &item)) {
            fprintf(stderr, "ERROR: malformed or non-integer data at data row %d\n", line_no);
            fclose(in); fclose(out); remove(output_path);
            return 2;
        }
        if (item.quantity <= 0) {
            fprintf(out, "REJECTED %-12s: quantity must be greater than zero\n", item.item_id);
            rejected++;
            continue;
        }
        if (item.quantity > item.stock) {
            fprintf(out, "REJECTED %-12s: requested quantity %lld exceeds stock %lld\n",
                    item.item_id, item.quantity, item.stock);
            rejected++;
            continue;
        }
        if (item.unit_price_cents != 0 &&
            item.quantity > LLONG_MAX / item.unit_price_cents) {
            fprintf(stderr, "ERROR: line total overflow for %s\n", item.item_id);
            fclose(in); fclose(out); remove(output_path);
            return 2;
        }
        line_total = item.quantity * item.unit_price_cents;
        if (invoice_total > LLONG_MAX - line_total) {
            fprintf(stderr, "ERROR: invoice total overflow\n");
            fclose(in); fclose(out); remove(output_path);
            return 2;
        }
        invoice_total += line_total;
        fprintf(out, "%-12s %-12s %8lld %12lld %12lld\n",
                item.item_id, item.name, item.quantity,
                item.unit_price_cents, line_total);
        accepted++;
    }
    fclose(in);
    if (accepted + rejected == 0) {
        fprintf(stderr, "ERROR: input contains no data rows\n");
        fclose(out); remove(output_path);
        return 2;
    }
    fprintf(out, "\nAccepted lines: %d\nRejected lines: %d\n", accepted, rejected);
    fprintf(out, "INVOICE TOTAL (cents): %lld\n", invoice_total);
    fprintf(out, "INVOICE TOTAL (currency units): %lld.%02lld\n",
            invoice_total / 100, invoice_total % 100);
    fclose(out);
    printf("Processed %d line(s): %d accepted, %d rejected.\n",
           accepted + rejected, accepted, rejected);
    printf("Invoice total: %lld cents (%lld.%02lld currency units)\n",
           invoice_total, invoice_total / 100, invoice_total % 100);
    printf("Output written to: %s\n", output_path);
    return 0;
}
