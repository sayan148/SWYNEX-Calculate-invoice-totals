#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#define MAX_ITEMS 1000
#define ID_CAP 64
#define NAME_CAP 96
#define LINE_CAP 512
#define STORE_FILE "inventory-store.csv"
#define SOURCE_FILE "practice-data.csv"
#define HEADER "item_id,name,quantity,unit_price,stock"

typedef struct {
    char item_id[ID_CAP];
    char name[NAME_CAP];
    long long quantity, unit_price, stock;
} Item;

static int read_line(const char *prompt, char *buf, size_t cap) {
    printf("%s", prompt);
    if (!fgets(buf, (int)cap, stdin)) return 0;
    int had_newline = strchr(buf, '\n') != NULL;
    buf[strcspn(buf, "\r\n")] = '\0';
    if (!had_newline && !feof(stdin)) {
        int ch; while ((ch = getchar()) != '\n' && ch != EOF) {}
        return -1;
    }
    return 1;
}
static int parse_nonnegative(const char *s, long long *out) {
    char *end = NULL; long long v;
    if (!s || !*s) return 0;
    errno = 0; v = strtoll(s, &end, 10);
    if (errno || end == s || *end != '\0' || v < 0) return 0;
    *out = v; return 1;
}
static int find_item(const Item a[], int n, const char *id) {
    for (int i=0;i<n;i++) if (!strcmp(a[i].item_id,id)) return i;
    return -1;
}
static int parse_row(char *line, Item *it) {
    char *f[5], *p=line;
    for(int i=0;i<4;i++){ f[i]=p; char *c=strchr(p,','); if(!c)return 0; *c=0;p=c+1; }
    f[4]=p; f[4][strcspn(f[4],"\r\n")]=0;
    if(!*f[0] || strlen(f[0])>=ID_CAP || !*f[1] || strlen(f[1])>=NAME_CAP ||
       strchr(f[1],',') || !parse_nonnegative(f[2],&it->quantity) ||
       !parse_nonnegative(f[3],&it->unit_price) || !parse_nonnegative(f[4],&it->stock)) return 0;
    strcpy(it->item_id,f[0]); strcpy(it->name,f[1]); return 1;
}
static int load_file(const char *path, Item a[], int *n) {
    FILE *fp=fopen(path,"r"); char line[LINE_CAP]; *n=0;
    if(!fp)return 0;
    if(!fgets(line,sizeof line,fp)){fclose(fp);return 0;}
    line[strcspn(line,"\r\n")]=0;
    if(strcmp(line,HEADER)){fclose(fp);return 0;}
    while(fgets(line,sizeof line,fp)){
        if(strspn(line,"\r\n")==strlen(line))continue;
        Item it;
        if(*n>=MAX_ITEMS || !parse_row(line,&it) || find_item(a,*n,it.item_id)>=0){fclose(fp);return 0;}
        a[(*n)++]=it;
    }
    int ok=!ferror(fp); fclose(fp); return ok;
}
static int save_file(const char *path, const Item a[], int n) {
    char tmp[LINE_CAP];
    if(snprintf(tmp,sizeof tmp,"%s.tmp",path)>=(int)sizeof tmp)return 0;
    FILE *fp=fopen(tmp,"w"); if(!fp)return 0;
    fprintf(fp,HEADER "\n");
    for(int i=0;i<n;i++) fprintf(fp,"%s,%s,%lld,%lld,%lld\n",a[i].item_id,a[i].name,a[i].quantity,a[i].unit_price,a[i].stock);
    if(fclose(fp)!=0){remove(tmp);return 0;}
    if(rename(tmp,path)!=0){remove(tmp);return 0;}
    return 1;
}
static void list_items(const Item a[],int n){
    printf("\n%-14s %-18s %9s %17s %8s\n","ITEM_ID","NAME","QUANTITY","UNIT_PRICE_CENTS","STOCK");
    puts("--------------------------------------------------------------------------");
    for(int i=0;i<n;i++)printf("%-14s %-18s %9lld %17lld %8lld\n",a[i].item_id,a[i].name,a[i].quantity,a[i].unit_price,a[i].stock);
    printf("Total records: %d\n",n);
}
static int prompt_number(const char *label,long long *v){
    char b[80]; int r=read_line(label,b,sizeof b);
    if(r!=1 || !parse_nonnegative(b,v)){puts("Validation error: enter a non-negative whole number.");return 0;}
    return 1;
}
static void add_item(Item a[],int *n){
    Item it; char b[ID_CAP]; int r;
    if(*n>=MAX_ITEMS){puts("Cannot add: inventory capacity reached.");return;}
    r=read_line("Item ID: ",b,sizeof b);
    if(r!=1 || !*b || strchr(b,',') || strlen(b)>=ID_CAP){puts("Validation error: item ID is required and must be valid.");return;}
    if(find_item(a,*n,b)>=0){puts("Validation error: duplicate item ID.");return;}
    strcpy(it.item_id,b);
    r=read_line("Item name: ",b,sizeof b);
    if(r!=1 || !*b || strchr(b,',') || strlen(b)>=NAME_CAP){puts("Validation error: name is required; commas are not supported.");return;}
    strcpy(it.name,b);
    if(!prompt_number("Quantity (whole number): ",&it.quantity))return;
    if(!prompt_number("Unit price in cents: ",&it.unit_price))return;
    if(!prompt_number("Available stock: ",&it.stock))return;
    a[(*n)++]=it;
    puts("Item added. Save using option 4.");
}
static void update_stock(Item a[],int n){
    char id[ID_CAP]; long long stock; int r=read_line("Item ID to update: ",id,sizeof id);
    if(r!=1 || !*id){puts("Validation error: item ID is required.");return;}
    int ix=find_item(a,n,id);
    if(ix<0){puts("Validation error: item ID not found.");return;}
    if(!prompt_number("New stock (non-negative whole number): ",&stock))return;
    a[ix].stock=stock; puts("Stock updated in memory. Save using option 4.");
}
static void show_menu(void){
    puts("\n=== SWYNEX INVENTORY BILLING CLI | TASK 03 ===");
    puts("1. View inventory");
    puts("2. Add inventory item");
    puts("3. Update item stock");
    puts("4. Save inventory");
    puts("5. Exit");
}
int main(void){
    Item items[MAX_ITEMS]; int count=0; char choice[32];
    if(!load_file(STORE_FILE,items,&count)){
        if(!load_file(SOURCE_FILE,items,&count)){
            fprintf(stderr,"ERROR: cannot load %s or %s\n",STORE_FILE,SOURCE_FILE); return 1;
        }
        if(!save_file(STORE_FILE,items,count)){fprintf(stderr,"ERROR: could not initialize inventory store\n");return 1;}
        printf("Initialized %s from supplied practice data (%d records).\n",STORE_FILE,count);
    } else printf("Loaded %d records from %s.\n",count,STORE_FILE);
    for(;;){
        show_menu();
        int r=read_line("Choose an option (1-5): ",choice,sizeof choice);
        if(r==0)break;
        if(r<0){puts("Validation error: menu choice is too long.");continue;}
        if(!strcmp(choice,"1"))list_items(items,count);
        else if(!strcmp(choice,"2"))add_item(items,&count);
        else if(!strcmp(choice,"3"))update_stock(items,count);
        else if(!strcmp(choice,"4")){
            if(save_file(STORE_FILE,items,count))printf("Saved %d records to %s.\n",count,STORE_FILE);
            else puts("ERROR: inventory save failed.");
        }
        else if(!strcmp(choice,"5")){
            if(save_file(STORE_FILE,items,count))puts("Inventory saved. Goodbye.");
            else puts("ERROR: save failed; exiting without confirmation.");
            break;
        } else puts("Validation error: choose a menu option from 1 to 5.");
    }
    return 0;
}
