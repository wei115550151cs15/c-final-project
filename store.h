#ifndef STORE_H
#define STORE_H

#define ID_LEN   16
#define NAME_LEN 32

/*一批貨*/
typedef struct Batch 
{
    int id;
    int qty;
    int cost;
    struct Batch *next;
} Batch;

/*一個商品*/
typedef struct Product 
{
    char id[ID_LEN];
    char name[NAME_LEN];
    int price;              /*-1代表沒設定*/
    Batch *head, *tail;
    struct Product *next;
} Product;

typedef struct CartItem 
{
    char pid[ID_LEN];
    int qty;
    struct CartItem *next;
} CartItem;

typedef struct Cart 
{
    char id[ID_LEN];
    CartItem *items;
    struct Cart *next;
} Cart;

typedef struct Store 
{
    Product *products;
    Cart *carts;
    int has_promo;                       /*1是有*/
    char promo_a[ID_LEN], promo_b[ID_LEN];
    int promo_n, promo_p;
    int next_batch_id;                  /*1開始*/
    int revenue, cogs, gift_cost;
} Store;

/*store.c*/
void store_init(Store *s);
void store_free(Store *s);
Product *find_product(const Store *s, const char *id);
Product *get_or_create_product(Store *s, const char *id, const char *name);
void add_batch(Store *s, Product *p, int qty, int cost);
int product_stock(Product *p);
int takeout(Product *p, int need);

Cart *find_cart(const Store *s, const char *cid);
void remove_cart(Store *s, const char *cid);

void cmd_price(Store *s, const char *pid, int price);
void cmd_promo(Store *s, const char *a, int n, const char *b, int p);
void cmd_cart(Store *s, const char *cid);
void cmd_add(Store *s, const char *cid, const char *pid, int qty);
void cmd_query(const Store *s, const char *pid);
void cmd_report(const Store *s);

/*fileio.c*/
void cmd_import(Store *s, const char *filename);
void cmd_save(const Store *s, const char *filename);
void cmd_load(Store *s, const char *filename);

/*checkout.c*/
void cmd_checkout(Store *s, const char *cid);

#endif