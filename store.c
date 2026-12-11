#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "store.h"

void store_init(Store *s)
{
    s->products = NULL;
    s->carts = NULL;
    s->has_promo = 0;
    s->promo_a[0] = '\0';
    s->promo_b[0] = '\0';
    s->promo_n = 0;
    s->promo_p = 0;
    s->next_batch_id = 1;
    s->revenue = 0;
    s->cogs = 0;
    s->gift_cost = 0;
}

void store_free(Store *s)
{
    while (s->products != NULL) 
    {
        Product *p = s->products;
        s->products = p->next;
        while (p->head != NULL) 
        {
            Batch *b = p->head;
            p->head = b->next;
            free(b);
        }
        free(p);
    }
    while (s->carts != NULL) 
    {
        Cart *c = s->carts;
        s->carts = c->next;
        while (c->items != NULL) 
        {
            CartItem *item = c->items;
            c->items = item->next;
            free(item);
        }
        free(c);
    }
}

Product *find_product(const Store *s, const char *id)
{
    Product *p;
    for (p = s->products; p != NULL; p = p->next)
        if (strcmp(p->id, id) == 0)
            return p;
    return NULL;
}

Product *get_or_create_product(Store *s, const char *id, const char *name)
{
    Product *prev = NULL, *cur = s->products, *p;

    while (cur != NULL && strcmp(cur->id, id) < 0) 
    {
        prev = cur;
        cur = cur->next;
    }
    if (cur != NULL && strcmp(cur->id, id) == 0)
        return cur;

    p = calloc(1, sizeof(Product));
    if (p == NULL)
        exit(1);
    snprintf(p->id, sizeof p->id, "%s", id);
    snprintf(p->name, sizeof p->name, "%s", name);
    p->price = -1;

    p->next = cur;
    if (prev == NULL)
        s->products = p;
    else
        prev->next = p;
    return p;
}

void add_batch(Store *s, Product *p, int qty, int cost)
{
    Batch *b = malloc(sizeof (Batch));
    if (b == NULL)
        exit(1);
    b->id = s->next_batch_id++;
    b->qty = qty;
    b->cost = cost;
    b->next = NULL;

    if (p->tail == NULL)
        p->head = b;
    else
        p->tail->next = b;
    p->tail = b;
}

int product_stock(Product *p)
{
    Batch *b;
    int total = 0;
    for (b = p->head; b != NULL; b = b->next)
        total += b->qty;
    return total;
}

int takeout(Product *p, int need)
{
    int total_cost = 0;
    while (need > 0 && p->head != NULL) 
    {
        Batch *b = p->head;
        int take = (b->qty < need) ? b->qty : need;

        total_cost += take * b->cost;
        b->qty -= take;
        need -= take;

        if (b->qty == 0) 
        {
            p->head = b->next;
            if (p->head == NULL)
                p->tail = NULL;
            free(b);
        }
    }
    return total_cost;
}

Cart *find_cart(const Store *s, const char *cid)
{
    Cart *c;
    for (c = s->carts; c != NULL; c = c->next)
        if (strcmp(c->id, cid) == 0)
            return c;
    return NULL;
}

void remove_cart(Store *s, const char *cid)
{
    Cart *prev = NULL, *cur = s->carts;
    while (cur != NULL && strcmp(cur->id, cid) != 0) 
    {
        prev = cur;
        cur = cur->next;
    }
    if (cur == NULL)
        return;

    if (prev == NULL)
        s->carts = cur->next;
    else
        prev->next = cur->next;

    while (cur->items != NULL) 
    {
        CartItem *item = cur->items;
        cur->items = item->next;
        free(item);
    }
    free(cur);
}

void cmd_price(Store *s, const char *pid, int price)
{
    Product *p = find_product(s, pid);
    if (p == NULL) 
    {
        printf("ERR NO_PRODUCT\n");
        return;
    }
    p->price = price;
    printf("OK PRICE %s %d\n", pid, price);
}

void cmd_promo(Store *s, const char *a, int n, const char *b, int p)
{
    s->has_promo = 1;
    snprintf(s->promo_a, sizeof s->promo_a, "%s", a);
    snprintf(s->promo_b, sizeof s->promo_b, "%s", b);
    s->promo_n = n;
    s->promo_p = p;
    printf("OK PROMO\n");
}

void cmd_cart(Store *s, const char *cid)
{
    Cart *c = calloc(1, sizeof(Cart));
    if (c == NULL)
        exit(1);
    snprintf(c->id, sizeof c->id, "%s", cid);
    c->next = s->carts;
    s->carts = c;
    printf("OK CART %s\n", cid);
}

void cmd_add(Store *s, const char *cid, const char *pid, int qty)
{
    Cart *c = find_cart(s, cid);
    CartItem *prev = NULL, *cur, *item;

    if (c == NULL) 
    {
        printf("ERR NO_CART\n");
        return;
    }
    if (find_product(s, pid) == NULL) 
    {
        printf("ERR NO_PRODUCT\n");
        return;
    }

    cur = c->items;
    while (cur != NULL && strcmp(cur->pid, pid) < 0) 
    {
        prev = cur;
        cur = cur->next;
    }
    if (cur != NULL && strcmp(cur->pid, pid) == 0) 
    {
        cur->qty += qty;
        printf("OK ADD %s %s %d\n", cid, pid, cur->qty);
        return;
    }

    item = calloc(1, sizeof *item);
    if (item == NULL)
        exit(1);
    snprintf(item->pid, sizeof item->pid, "%s", pid);
    item->qty = qty;
    item->next = cur;
    if (prev == NULL)
        c->items = item;
    else
        prev->next = item;

    printf("OK ADD %s %s %d\n", cid, pid, item->qty);
}

void cmd_query(const Store *s, const char *pid)
{
    Product *p = find_product(s, pid);
    Batch *b;

    if (p == NULL) 
    {
        printf("ERR NO_PRODUCT\n");
        return;
    }
    printf("QUERY %s %s price=", p->id, p->name);
    if (p->price < 0)
        printf("none");
    else
        printf("%d", p->price);
    printf(" stock=%d\n", product_stock(p));

    for (b = p->head; b != NULL; b = b->next)
        printf("  #%d qty=%d cost=%d\n", b->id, b->qty, b->cost);
}

void cmd_report(const Store *s)
{
    Product *p;
    Batch *b;

    printf("REPORT\n");
    for (p = s->products; p != NULL; p = p->next) 
    {
        int stock = product_stock(p);
        int value = 0;
        if (stock <= 0)
            continue;
        for (b = p->head; b != NULL; b = b->next)
            value += b->qty * b->cost;
        printf("  %s stock=%d value=%d\n", p->id, stock, value);
    }
    printf("REVENUE %d\n", s->revenue);
    printf("COGS %d\n", s->cogs);
    printf("GIFTCOST %d\n", s->gift_cost);
    printf("PROFIT %d\n", s->revenue - s->cogs - s->gift_cost);
}