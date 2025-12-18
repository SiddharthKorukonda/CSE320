#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include "trader.h"
#include "protocol.h"
#include "debug.h"

typedef struct trader{
    int fd;
    char *name;
    ACCOUNT *account;
    pthread_mutex_t mtx;
    int refcount;
} TRADER;

typedef struct{
    pthread_mutex_t mtx;
    TRADER **arr;
    size_t count;
    size_t cap;
} TRADER_TABLE;

static TRADER_TABLE g_traders;

static void make_recursive(pthread_mutex_t *m){
    pthread_mutexattr_t attr;
    pthread_mutexattr_init(&attr);
    pthread_mutexattr_settype(&attr,PTHREAD_MUTEX_RECURSIVE);
    pthread_mutex_init(m,&attr);
    pthread_mutexattr_destroy(&attr);

}

int traders_init(void){
    if(pthread_mutex_init(&g_traders.mtx,NULL)!=0){
        return -1;
    }

    g_traders.cap=16;
    g_traders.arr=calloc(g_traders.cap,sizeof(TRADER*));
    if(!g_traders.arr){
        g_traders.cap=0;
        pthread_mutex_destroy(&g_traders.mtx);
        return -1;
    }

    g_traders.count=0;
    return 0;

}

void traders_fini(void){
    pthread_mutex_lock(&g_traders.mtx);

    for(size_t i=0;i<g_traders.count;i++){
        TRADER *t=g_traders.arr[i];
        if(t){
            close(t->fd);
            pthread_mutex_destroy(&t->mtx);
            free(t->name);
            free(t);
        }

    }

    free(g_traders.arr);
    g_traders.arr=NULL;
    g_traders.count=0;
    g_traders.cap=0;

    pthread_mutex_unlock(&g_traders.mtx);

    pthread_mutex_destroy(&g_traders.mtx);

}

static void add_trader(TRADER *t){
    pthread_mutex_lock(&g_traders.mtx);

    if(g_traders.count==g_traders.cap){
        size_t ncap;
        if(g_traders.cap>0){
            ncap=g_traders.cap*2;
        }else{
            ncap=16;
        }

        TRADER **narr=realloc(g_traders.arr,ncap*sizeof(TRADER*));
        if(narr){
            g_traders.arr=narr;
            g_traders.cap=ncap;
        }

    }

    if(g_traders.count<g_traders.cap){
        g_traders.arr[g_traders.count]=t;
        g_traders.count=g_traders.count+1;
    }

    pthread_mutex_unlock(&g_traders.mtx);

}

static void remove_trader(TRADER *t){
    pthread_mutex_lock(&g_traders.mtx);

    size_t i=0;
    while(i<g_traders.count){
        if(g_traders.arr[i]==t){
            break;
        }

        i=i+1;
    }

    if(i<g_traders.count){
        g_traders.arr[i]=g_traders.arr[g_traders.count-1];
        g_traders.count=g_traders.count-1;
    }

    pthread_mutex_unlock(&g_traders.mtx);

}

TRADER *trader_ref(TRADER *trader,char *why){
    if(!trader){
        return NULL;
    }

    (void)why;

    pthread_mutex_lock(&trader->mtx);
    trader->refcount=trader->refcount+1;
    pthread_mutex_unlock(&trader->mtx);
    return trader;

}

void trader_unref(TRADER *trader,char *why){
    if(!trader){
        return;
    }

    (void)why;

    int freeit=0;

    pthread_mutex_lock(&trader->mtx);
    trader->refcount=trader->refcount-1;
    if(trader->refcount==0){
        freeit=1;
    }

    pthread_mutex_unlock(&trader->mtx);

    if(freeit){
        close(trader->fd);
        pthread_mutex_destroy(&trader->mtx);
        free(trader->name);
        free(trader);
    }

}

TRADER *trader_login(int fd,char *name){
    ACCOUNT *acct=account_lookup(name);
    if(!acct){
        return NULL;
    }

    TRADER *t=calloc(1,sizeof(*t));
    if(!t){
        return NULL;
    }

    t->fd=fd;

    if(name){
        t->name=strdup(name);
    }else{
        t->name=strdup("");
    }

    t->account=acct;
    t->refcount=1;

    make_recursive(&t->mtx);

    add_trader(t);
    return t;

}

void trader_logout(TRADER *trader){
    if(!trader){
        return;
    }

    remove_trader(trader);
    shutdown(trader->fd,SHUT_RDWR);
    trader_unref(trader,"logout");

}

ACCOUNT *trader_get_account(TRADER *trader){
    if(!trader){
        return NULL;
    }

    return trader->account;

}

int trader_send_packet(TRADER *trader,BRS_PACKET_HEADER *pkt,void *data){
    if(!trader){
        return -1;
    }

    if(!pkt){
        return -1;
    }

    pthread_mutex_lock(&trader->mtx);
    int rc=proto_send_packet(trader->fd,pkt,data);
    pthread_mutex_unlock(&trader->mtx);
    return rc;

}

int trader_broadcast_packet(BRS_PACKET_HEADER *pkt,void *data){
    if(!pkt){
        return -1;
    }

    int rc=0;

    pthread_mutex_lock(&g_traders.mtx);

    for(size_t i=0;i<g_traders.count;i++){
        TRADER *t=g_traders.arr[i];
        pthread_mutex_lock(&t->mtx);
        int s=proto_send_packet(t->fd,pkt,data);
        if(s<0){
            rc=-1;
        }

        pthread_mutex_unlock(&t->mtx);
    }

    pthread_mutex_unlock(&g_traders.mtx);
    return rc;

}

int trader_send_ack(TRADER *trader,BRS_STATUS_INFO *info){
    if(!trader){
        return -1;
    }

    BRS_PACKET_HEADER hdr;
    memset(&hdr,0,sizeof(hdr));
    hdr.type=BRS_ACK_PKT;

    if(info){
        hdr.size=htons(sizeof(BRS_STATUS_INFO));
        return trader_send_packet(trader,&hdr,info);
    }else{
        hdr.size=htons(0);
        return trader_send_packet(trader,&hdr,NULL);
    }

}

int trader_send_nack(TRADER *trader){
    if(!trader){
        return -1;
    }

    BRS_PACKET_HEADER hdr;
    memset(&hdr,0,sizeof(hdr));
    hdr.type=BRS_NACK_PKT;
    hdr.size=htons(0);

    return trader_send_packet(trader,&hdr,NULL);

}
