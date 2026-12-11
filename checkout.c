#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "store.h"

void cmd_checkout(Store *s, const char *cid)
{
    Cart *c = find_cart(s, cid);
    CartItem *item;
    int promo_apply = 0;
    int total = 0, cost = 0, gift_cost_now = 0;
    int gifts_earned = 0, gifts_given = 0, g;

    if (c == NULL) 
    {
        printf("ERR NO_CART\n");
        return;
    }

    /*檢查*/
    for (item = c->items; item != NULL; item = item->next) 
    {
        Product *p = find_product(s, item->pid);
        if (p == NULL || p->price < 0) 
        {
            printf("ERR NO_PRICE\n");
            remove_cart(s, cid);
            return;
        }
        if (product_stock(p) < item->qty) 
        {
            printf("ERR INSUFFICIENT %s\n", p->id);
            remove_cart(s, cid);
            return;
        }
    }

    /*促銷*/
    if (s->has_promo) 
    {
        for (item = c->items; item != NULL; item = item->next) 
        {
            if (strcmp(item->pid, s->promo_a) == 0 && item->qty >= s->promo_n) 
            {
                promo_apply = 1;
                break;
            }
        }
    }

    /*計價、扣庫存、收據 */
    printf("RECEIPT %s\n", cid);
    for (item = c->items; item != NULL; item = item->next) 
    {
        Product *p = find_product(s, item->pid);
        int pct = 100;
        int subtotal;

        if (promo_apply && strcmp(item->pid, s->promo_b) == 0)
            pct = s->promo_p;

        subtotal = (p->price * item->qty * pct + 50) / 100;
        total += subtotal;
        cost += takeout(p, item->qty);

        if (pct != 100)
            printf("  %s x%d @%d *%d%% = %d\n", item->pid, item->qty, p->price, pct, subtotal);
        else
            printf("  %s x%d @%d = %d\n", item->pid, item->qty, p->price, subtotal);
    }

    printf("TOTAL %d\n", total);
    printf("COST %d\n", cost);

    /*贈品*/
    gifts_earned = total / 1000;
    for (g = 0; g < gifts_earned; g++) 
    {
        Product *p, *best = NULL;
        int best_diff = 0;

        for (p = s->products; p != NULL; p = p->next) 
        {
            int diff;
            if (p->price < 0 || p->head == NULL)
                continue;
            diff = p->price - p->head->cost;
            if (best == NULL || diff < best_diff) 
            {
                best = p;
                best_diff = diff;
            }
        }

        if (best == NULL)
            break;
            int unit_cost = best->head->cost;
            takeout(best, 1);
            gift_cost_now += unit_cost;
            gifts_given++;
            printf("GIFT %s @%d\n", best->id, unit_cost);
    }

    if (gifts_given == 0)
        printf("GIFT none\n");
    if (gifts_given < gifts_earned)
        printf("GIFT_SHORT %d\n", gifts_earned - gifts_given);

    /*總金額*/
    printf("PROFIT %d\n", total - cost - gift_cost_now);
    s->revenue += total;
    s->cogs += cost;
    s->gift_cost += gift_cost_now;

    remove_cart(s, cid);
}