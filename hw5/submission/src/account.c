#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <arpa/inet.h>
#include "account.h"
#include "debug.h"

typedef struct account{
    char *name;
    funds_t balance;
    quantity_t inventory;
    pthread_mutex_t mtx;
} ACCOUNT;

typedef struct{
    pthread_mutex_t mtx;
    ACCOUNT **arr;
    size_t count;
    size_t cap;
} ACCOUNT_TABLE;

static ACCOUNT_TABLE g_accounts;

int accounts_init(void){
    if(pthread_mutex_init(&g_accounts.mtx,NULL)!=0){
        return -1;
    }

    g_accounts.cap=16;
    g_accounts.arr=calloc(g_accounts.cap,sizeof(ACCOUNT*));
    if(!g_accounts.arr){
        g_accounts.cap=0;
        pthread_mutex_destroy(&g_accounts.mtx);
        return -1;
    }

    g_accounts.count=0;
    return 0;

}

void accounts_fini(void){
    pthread_mutex_lock(&g_accounts.mtx);

    for(size_t i=0;i<g_accounts.count;i++){
        ACCOUNT *a=g_accounts.arr[i];
        if(a){
            pthread_mutex_destroy(&a->mtx);
            free(a->name);
            free(a);
        }

    }

    free(g_accounts.arr);
    g_accounts.arr=NULL;
    g_accounts.count=0;
    g_accounts.cap=0;

    pthread_mutex_unlock(&g_accounts.mtx);

    pthread_mutex_destroy(&g_accounts.mtx);

}

static ACCOUNT *account_create(const char *name){
    ACCOUNT *a=calloc(1,sizeof(*a));
    if(!a){
        return NULL;
    }

    if(name){
        a->name=strdup(name);
    }else{
        a->name=strdup("");
    }

    if(!a->name){
        free(a);
        return NULL;
    }

    pthread_mutex_init(&a->mtx,NULL);
    a->balance=0;
    a->inventory=0;
    return a;

}

static ACCOUNT *account_find_nolock(const char *name){
    for(size_t i=0;i<g_accounts.count;i++){
        ACCOUNT *a=g_accounts.arr[i];
        if(a){
            int same=strcmp(a->name,name);
            if(same==0){
                return a;
            }

        }

    }

    return NULL;

}

ACCOUNT *account_lookup(char *name){
    if(!name){
        return NULL;
    }

    pthread_mutex_lock(&g_accounts.mtx);

    ACCOUNT *a=account_find_nolock(name);
    if(!a){
        if(g_accounts.count==g_accounts.cap){
            size_t ncap;
            if(g_accounts.cap>0){
                ncap=g_accounts.cap*2;
            }else{
                ncap=16;
            }

            ACCOUNT **narr=realloc(g_accounts.arr,ncap*sizeof(ACCOUNT*));
            if(!narr){
                pthread_mutex_unlock(&g_accounts.mtx);
                return NULL;
            }

            g_accounts.arr=narr;
            g_accounts.cap=ncap;
        }

        a=account_create(name);
        if(!a){
            pthread_mutex_unlock(&g_accounts.mtx);
            return NULL;
        }

        g_accounts.arr[g_accounts.count]=a;
        g_accounts.count=g_accounts.count+1;
    }

    pthread_mutex_unlock(&g_accounts.mtx);
    return a;

}

void account_increase_balance(ACCOUNT *account,funds_t amount){
    if(!account){
        return;
    }

    pthread_mutex_lock(&account->mtx);
    account->balance=account->balance+amount;
    pthread_mutex_unlock(&account->mtx);

}

int account_decrease_balance(ACCOUNT *account,funds_t amount){
    if(!account){
        return -1;
    }

    int rc=0;

    pthread_mutex_lock(&account->mtx);
    if(account->balance>=amount){
        account->balance=account->balance-amount;
        rc=0;
    }else{
        rc=-1;
    }

    pthread_mutex_unlock(&account->mtx);
    return rc;

}

void account_increase_inventory(ACCOUNT *account,quantity_t quantity){
    if(!account){
        return;
    }

    pthread_mutex_lock(&account->mtx);
    account->inventory=account->inventory+quantity;
    pthread_mutex_unlock(&account->mtx);

}

int account_decrease_inventory(ACCOUNT *account,quantity_t quantity){
    if(!account){
        return -1;
    }

    int rc=0;

    pthread_mutex_lock(&account->mtx);
    if(account->inventory>=quantity){
        account->inventory=account->inventory-quantity;
        rc=0;
    }else{
        rc=-1;
    }

    pthread_mutex_unlock(&account->mtx);
    return rc;

}

void account_get_status(ACCOUNT *account,BRS_STATUS_INFO *infop){
    if(!account){
        return;
    }

    if(!infop){
        return;
    }

    memset(infop,0,sizeof(*infop));

    pthread_mutex_lock(&account->mtx);
    funds_t bal=account->balance;
    quantity_t inv=account->inventory;
    pthread_mutex_unlock(&account->mtx);

    infop->balance=htonl(bal);
    infop->inventory=htonl(inv);

}
