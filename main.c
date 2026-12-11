#include <stdio.h>
#include <string.h>
#include "store.h"

#define LINE_SIZE 256

int main(void)
{
    Store store;
    char line[LINE_SIZE];

    store_init(&store);

    while (fgets(line, sizeof line, stdin) != NULL) 
    {
        char cmd[LINE_SIZE], arg[LINE_SIZE];
        int num;

        if (sscanf(line, "%255s", cmd) != 1)
            continue;

        if (strcmp(cmd, "QUIT") == 0) 
        {
            printf("BYE\n");
            break;
        } else if (strcmp(cmd, "IMPORT") == 0) 
        {
            if (sscanf(line, "%*s %255s", arg) == 1)
                cmd_import(&store, arg);
        } else if (strcmp(cmd, "PRICE") == 0) 
        {
            if (sscanf(line, "%*s %255s %d", arg, &num) == 2)
                cmd_price(&store, arg, num);
        } else if (strcmp(cmd, "PROMO") == 0) 
        {
            char a[ID_LEN], b[ID_LEN];
            int n, p;
            if (sscanf(line, "%*s %15s %d %15s %d", a, &n, b, &p) == 4)
                cmd_promo(&store, a, n, b, p);
        } else if (strcmp(cmd, "CART") == 0) 
        {
            if (sscanf(line, "%*s %255s", arg) == 1)
                cmd_cart(&store, arg);
        } else if (strcmp(cmd, "ADD") == 0) 
        {
            char cid[ID_LEN], pid[ID_LEN];
            int qty;
            if (sscanf(line, "%*s %15s %15s %d", cid, pid, &qty) == 3)
                cmd_add(&store, cid, pid, qty);
        } else if (strcmp(cmd, "CHECKOUT") == 0) 
        {
            if (sscanf(line, "%*s %255s", arg) == 1)
                cmd_checkout(&store, arg);
        } else if (strcmp(cmd, "QUERY") == 0) 
        {
            if (sscanf(line, "%*s %255s", arg) == 1)
                cmd_query(&store, arg);
        } else if (strcmp(cmd, "REPORT") == 0) 
        {
            cmd_report(&store);
        } else if (strcmp(cmd, "SAVE") == 0) 
        {
            if (sscanf(line, "%*s %255s", arg) == 1)
                cmd_save(&store, arg);
        } else if (strcmp(cmd, "LOAD") == 0) 
        {
            if (sscanf(line, "%*s %255s", arg) == 1)
                cmd_load(&store, arg);
        }
    }

    store_free(&store);
    return 0;
}