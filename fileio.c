#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "store.h"

static void delete_newline(char *s)
{
    int n = strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r'))
        s[--n] = '\0';
}

static int split_line(char *line, char **pid, char **name, int *qty, int *cost)
{
    char *sep1 = strstr(line, "###");
    char *sep2 = strstr(line, "@@@");
    char *sep3 = strstr(line, "&&&");

    if (sep1 == NULL || sep2 == NULL || sep3 == NULL)
        return 0;
    *sep1 = '\0';
    *sep2 = '\0';
    *sep3 = '\0';
    *pid = line;
    *name = sep1 + 3;
    *qty = atoi(sep2 + 3);
    *cost = atoi(sep3 + 3);
    return 1;
}

void cmd_import(Store *s, const char *filename)
{
    FILE *fp = fopen(filename, "r");
    char line[256];
    int count = 0;

    if (fp == NULL) 
    {
        printf("ERR FILE_OPEN\n");
        return;
    }
    while (fgets(line, sizeof line, fp) != NULL) 
    {
        char *pid, *name;
        int qty, cost;
        Product *p;

        delete_newline(line);
        if (!split_line(line, &pid, &name, &qty, &cost))
            continue;
        p = get_or_create_product(s, pid, name);
        add_batch(s, p, qty, cost);
        count++;
    }
    fclose(fp);
    printf("OK IMPORT %d\n", count);
}

void cmd_save(const Store *s, const char *filename)
{
    FILE *fp = fopen(filename, "w");
    Product *p;
    Batch *b;
    int prod_count = 0, batch_count = 0;

    if (fp == NULL) 
    {
        printf("ERR FILE_OPEN\n");
        return;
    }

    for (p = s->products; p != NULL; p = p->next) 
    {
        prod_count++;
        for (b = p->head; b != NULL; b = b->next)
            if (b->qty > 0)
                batch_count++;
    }

    fprintf(fp, "NEXT_BATCH %d\n", s->next_batch_id);
    fprintf(fp, "PRODUCTS %d\n", prod_count);
    for (p = s->products; p != NULL; p = p->next) 
    {
        fprintf(fp, "%s %d\n", p->id, p->price);
        fprintf(fp, "%s\n", p->name);
    }

    if (s->has_promo) 
    {
        fprintf(fp, "PROMO 1\n");
        fprintf(fp, "%s %d %s %d\n", s->promo_a, s->promo_n, s->promo_b, s->promo_p);
    } else 
        fprintf(fp, "PROMO 0\n");

    fprintf(fp, "TOTALS %d %d %d\n", s->revenue, s->cogs, s->gift_cost);
    fprintf(fp, "BATCHES %d\n", batch_count);
    for (p = s->products; p != NULL; p = p->next) 
    {
        for (b = p->head; b != NULL; b = b->next) 
        {
            if (b->qty > 0)
                fprintf(fp, "%s %d %d %d\n", p->id, b->id, b->qty, b->cost);
        }
    }

    fclose(fp);
    printf("OK SAVE\n");
}

static void load_batch(Product *p, int bid, int qty, int cost)
{
    Batch *b = malloc(sizeof(Batch));
    if (b == NULL)
        exit(1);
    b->id = bid;
    b->qty = qty;
    b->cost = cost;
    b->next = NULL;

    if (p->tail == NULL)
        p->head = b;
    else
        p->tail->next = b;
    p->tail = b;
}

void cmd_load(Store *s, const char *filename)
{
    FILE *fp = fopen(filename, "r");
    char line[256];
    int prod_count = 0, promo_count = 0, batch_count = 0, i;

    if (fp == NULL) 
    {
        printf("ERR FILE_OPEN\n");
        return;
    }

    store_free(s);
    store_init(s);

    if (fgets(line, sizeof line, fp) != NULL)
        sscanf(line, "NEXT_BATCH %d", &s->next_batch_id);

    if (fgets(line, sizeof line, fp) != NULL)
        sscanf(line, "PRODUCTS %d", &prod_count);

    for (i = 0; i < prod_count; i++) 
    {
        char pid[ID_LEN];
        int price = -1;
        Product *p;

        if (fgets(line, sizeof line, fp) == NULL)
            break;
        sscanf(line, "%15s %d", pid, &price);

        if (fgets(line, sizeof line, fp) == NULL)
            break;
        delete_newline(line);

        p = get_or_create_product(s, pid, line);
        p->price = price;
    }

    if (fgets(line, sizeof line, fp) != NULL)
        sscanf(line, "PROMO %d", &promo_count);

    if (promo_count == 1 && fgets(line, sizeof line, fp) != NULL) 
    {
        sscanf(line, "%15s %d %15s %d", s->promo_a, &s->promo_n, s->promo_b, &s->promo_p);
        s->has_promo = 1;
    }

    if (fgets(line, sizeof line, fp) != NULL)
        sscanf(line, "TOTALS %d %d %d", &s->revenue, &s->cogs, &s->gift_cost);

    if (fgets(line, sizeof line, fp) != NULL)
        sscanf(line, "BATCHES %d", &batch_count);

    for (i = 0; i < batch_count; i++) 
    {
        char pid[ID_LEN];
        int bid, qty, cost;
        Product *p;

        if (fgets(line, sizeof line, fp) == NULL)
            break;
        if (sscanf(line, "%15s %d %d %d", pid, &bid, &qty, &cost) == 4) 
        {
            p = find_product(s, pid);
            if (p != NULL)
                load_batch(p, bid, qty, cost);
        }
    }

    fclose(fp);
    printf("OK LOAD\n");
}