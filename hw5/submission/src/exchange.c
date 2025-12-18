#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <arpa/inet.h>
#include "exchange.h"
#include "trader.h"
#include "account.h"
#include "protocol.h"
#include "debug.h"

typedef struct order{
    orderid_t id;
    int is_buy;
    quantity_t qty;
    funds_t price;
    unsigned long long arrival;
    TRADER *trader;
} ORDER;

struct exchange{
    pthread_mutex_t mtx;
    ORDER **buys;
    size_t nb;
    size_t cb;
    ORDER **sells;
    size_t ns;
    size_t cs;
    orderid_t next_id;
    funds_t last_trade_price;
    unsigned long long next_arrival;
};

static ORDER *order_create(orderid_t id,int is_buy,quantity_t qty,funds_t price,unsigned long long arrival,TRADER *t){
    ORDER *o=calloc(1,sizeof(*o));
    if(!o){
        return NULL;
    }

    o->id=id;
    o->is_buy=is_buy;
    o->qty=qty;
    o->price=price;
    o->arrival=arrival;
    o->trader=trader_ref(t,"order create");
    return o;

}

static void order_free(ORDER *o){
    if(!o){
        return;
    }

    trader_unref(o->trader,"order free");
    free(o);

}

static void arr_insert_order(ORDER ***arr,size_t *n,size_t *cap,ORDER *o){
    if(*n==*cap){
        size_t ncap;
        if(*cap>0){
            ncap=*cap*2;
        }else{
            ncap=16;
        }

        ORDER **na=realloc(*arr,ncap*sizeof(ORDER*));
        if(!na){
            return;
        }

        *arr=na;
        *cap=ncap;
    }

    size_t i=0;

    if(o->is_buy){
        for(i=0;i<*n;i++){
            int less=0;
            if((*arr)[i]->price<o->price){
                less=1;
            }

            if(less){
                break;
            }

            int eq=0;
            if((*arr)[i]->price==o->price){
                eq=1;
            }

            if(eq){
                if((*arr)[i]->arrival>o->arrival){
                    break;
                }

            }

        }

    }else{
        for(i=0;i<*n;i++){
            int greater=0;
            if((*arr)[i]->price>o->price){
                greater=1;
            }

            if(greater){
                break;
            }

            int eq=0;
            if((*arr)[i]->price==o->price){
                eq=1;
            }

            if(eq){
                if((*arr)[i]->arrival>o->arrival){
                    break;
                }

            }

        }

    }

    if(i<*n){
        size_t move_count=*n-i;
        memmove(&(*arr)[i+1],&(*arr)[i],move_count*sizeof(ORDER*));
    }

    (*arr)[i]=o;
    *n=*n+1;

}

static int find_order_index(ORDER **arr,size_t n,orderid_t id,size_t *idx_out){
    for(size_t i=0;i<n;i++){
        if(arr[i]->id==id){
            *idx_out=i;
            return 1;
        }

    }

    return 0;

}

static funds_t best_bid(EXCHANGE *x){
    if(x->nb>0){
        return x->buys[0]->price;
    }

    return 0;

}

static funds_t best_ask(EXCHANGE *x){
    if(x->ns>0){
        return x->sells[0]->price;
    }

    return 0;

}

static void notify_posted(ORDER *o){
    BRS_PACKET_HEADER hdr;
    memset(&hdr,0,sizeof(hdr));
    hdr.type=BRS_POSTED_PKT;
    hdr.size=htons(sizeof(BRS_NOTIFY_INFO));

    BRS_NOTIFY_INFO ni;
    memset(&ni,0,sizeof(ni));

    if(o->is_buy){
        ni.buyer=htonl(o->id);
        ni.seller=htonl(0);
    }else{
        ni.seller=htonl(o->id);
        ni.buyer=htonl(0);
    }

    ni.quantity=htonl(o->qty);
    ni.price=htonl(o->price);

    trader_broadcast_packet(&hdr,&ni);

}

static void notify_canceled(ORDER *o,quantity_t canceled_qty){
    BRS_PACKET_HEADER hdr;
    memset(&hdr,0,sizeof(hdr));
    hdr.type=BRS_CANCELED_PKT;
    hdr.size=htons(sizeof(BRS_NOTIFY_INFO));

    BRS_NOTIFY_INFO ni;
    memset(&ni,0,sizeof(ni));

    if(o->is_buy){
        ni.buyer=htonl(o->id);
    }else{
        ni.seller=htonl(o->id);
    }

    ni.quantity=htonl(canceled_qty);
    ni.price=htonl(o->price);

    trader_broadcast_packet(&hdr,&ni);

}

static void notify_trade(ORDER *buy,ORDER *sell,quantity_t q,funds_t price){
    BRS_NOTIFY_INFO ni;
    ni.buyer=htonl(buy->id);
    ni.seller=htonl(sell->id);
    ni.quantity=htonl(q);
    ni.price=htonl(price);

    BRS_PACKET_HEADER hdr;
    memset(&hdr,0,sizeof(hdr));
    hdr.type=BRS_TRADED_PKT;
    hdr.size=htons(sizeof(ni));
    trader_broadcast_packet(&hdr,&ni);

    hdr.type=BRS_SOLD_PKT;
    trader_send_packet(sell->trader,&hdr,&ni);

    hdr.type=BRS_BOUGHT_PKT;
    trader_send_packet(buy->trader,&hdr,&ni);

}

EXCHANGE *exchange_init(){
    EXCHANGE *x=calloc(1,sizeof(*x));
    if(!x){
        return NULL;
    }

    pthread_mutex_init(&x->mtx,NULL);
    x->next_id=1;
    x->last_trade_price=0;
    x->next_arrival=1;
    x->buys=NULL;
    x->sells=NULL;
    x->nb=0;
    x->ns=0;
    x->cb=0;
    x->cs=0;
    return x;

}

void exchange_fini(EXCHANGE *xchg){
    if(!xchg){
        return;
    }

    pthread_mutex_lock(&xchg->mtx);

    for(size_t i=0;i<xchg->nb;i++){
        order_free(xchg->buys[i]);
    }

    for(size_t j=0;j<xchg->ns;j++){
        order_free(xchg->sells[j]);
    }

    free(xchg->buys);
    free(xchg->sells);

    pthread_mutex_unlock(&xchg->mtx);

    pthread_mutex_destroy(&xchg->mtx);
    free(xchg);

}

void exchange_get_status(EXCHANGE *xchg,ACCOUNT *account,BRS_STATUS_INFO *infop){
    (void)account;

    if(!xchg){
        return;
    }

    if(!infop){
        return;
    }

    memset(infop,0,sizeof(*infop));

    pthread_mutex_lock(&xchg->mtx);
    funds_t bb=best_bid(xchg);
    funds_t aa=best_ask(xchg);
    funds_t lt=xchg->last_trade_price;
    pthread_mutex_unlock(&xchg->mtx);

    infop->bid=htonl(bb);
    infop->ask=htonl(aa);
    infop->last=htonl(lt);

}

static void match_locked(EXCHANGE *x,ORDER *incoming){
    notify_posted(incoming);

    if(incoming->is_buy){
        while(incoming->qty>0&&x->ns>0&&x->sells[0]->price<=incoming->price){
            ORDER *sell=x->sells[0];

            quantity_t q;
            if(incoming->qty<sell->qty){
                q=incoming->qty;
            }else{
                q=sell->qty;
            }

            funds_t exec_price=sell->price;

            ACCOUNT *buyer_acct=trader_get_account(incoming->trader);
            account_increase_inventory(buyer_acct,q);

            if(incoming->price>exec_price){
                funds_t diff=incoming->price-exec_price;
                funds_t refund=diff*q;
                if(refund>0){
                    account_increase_balance(buyer_acct,refund);
                }

            }

            ACCOUNT *seller_acct=trader_get_account(sell->trader);
            account_increase_balance(seller_acct,q*exec_price);

            incoming->qty=incoming->qty-q;
            sell->qty=sell->qty-q;

            x->last_trade_price=exec_price;

            notify_trade(incoming,sell,q,exec_price);

            if(sell->qty==0){
                if(x->ns>1){
                    size_t move_count=x->ns-1;
                    memmove(&x->sells[0],&x->sells[1],move_count*sizeof(ORDER*));
                }

                x->ns=x->ns-1;
                order_free(sell);
            }

        }

        if(incoming->qty>0){
            arr_insert_order(&x->buys,&x->nb,&x->cb,incoming);
        }else{
            order_free(incoming);
        }

    }else{
        while(incoming->qty>0&&x->nb>0&&x->buys[0]->price>=incoming->price){
            ORDER *buy=x->buys[0];

            quantity_t q;
            if(incoming->qty<buy->qty){
                q=incoming->qty;
            }else{
                q=buy->qty;
            }

            funds_t exec_price=buy->price;

            ACCOUNT *buyer_acct=trader_get_account(buy->trader);
            account_increase_inventory(buyer_acct,q);

            ACCOUNT *seller_acct=trader_get_account(incoming->trader);
            account_increase_balance(seller_acct,q*exec_price);

            incoming->qty=incoming->qty-q;
            buy->qty=buy->qty-q;

            x->last_trade_price=exec_price;

            notify_trade(buy,incoming,q,exec_price);

            if(buy->qty==0){
                if(x->nb>1){
                    size_t move_count=x->nb-1;
                    memmove(&x->buys[0],&x->buys[1],move_count*sizeof(ORDER*));
                }

                x->nb=x->nb-1;
                order_free(buy);
            }

        }

        if(incoming->qty>0){
            arr_insert_order(&x->sells,&x->ns,&x->cs,incoming);
        }else{
            order_free(incoming);
        }

    }

}

orderid_t exchange_post_buy(EXCHANGE *xchg,TRADER *trader,quantity_t quantity,funds_t price){
    if(!xchg){
        return 0;
    }

    if(!trader){
        return 0;
    }

    if(quantity==0){
        return 0;
    }

    funds_t maxcost=quantity*price;
    int ok=account_decrease_balance(trader_get_account(trader),maxcost);
    if(ok<0){
        return 0;
    }

    pthread_mutex_lock(&xchg->mtx);

    orderid_t id=xchg->next_id;
    xchg->next_id=xchg->next_id+1;

    unsigned long long arrival=xchg->next_arrival;
    xchg->next_arrival=xchg->next_arrival+1;

    ORDER *o=order_create(id,1,quantity,price,arrival,trader);
    if(!o){
        account_increase_balance(trader_get_account(trader),maxcost);
        pthread_mutex_unlock(&xchg->mtx);
        return 0;
    }

    match_locked(xchg,o);

    pthread_mutex_unlock(&xchg->mtx);
    return id;

}

orderid_t exchange_post_sell(EXCHANGE *xchg,TRADER *trader,quantity_t quantity,funds_t price){
    if(!xchg){
        return 0;
    }

    if(!trader){
        return 0;
    }

    if(quantity==0){
        return 0;
    }

    int ok=account_decrease_inventory(trader_get_account(trader),quantity);
    if(ok<0){
        return 0;
    }

    pthread_mutex_lock(&xchg->mtx);

    orderid_t id=xchg->next_id;
    xchg->next_id=xchg->next_id+1;

    unsigned long long arrival=xchg->next_arrival;
    xchg->next_arrival=xchg->next_arrival+1;

    ORDER *o=order_create(id,0,quantity,price,arrival,trader);
    if(!o){
        account_increase_inventory(trader_get_account(trader),quantity);
        pthread_mutex_unlock(&xchg->mtx);
        return 0;
    }

    match_locked(xchg,o);

    pthread_mutex_unlock(&xchg->mtx);
    return id;

}

int exchange_cancel(EXCHANGE *xchg,TRADER *trader,orderid_t order,quantity_t *quantity){
    if(!xchg){
        return -1;
    }

    if(!trader){
        return -1;
    }

    int ok=-1;

    pthread_mutex_lock(&xchg->mtx);

    size_t idx=0;
    int found=find_order_index(xchg->buys,xchg->nb,order,&idx);
    if(found){
        ORDER *o=xchg->buys[idx];

        if(o->trader==trader){
            quantity_t q=o->qty;
            account_increase_balance(trader_get_account(trader),q*o->price);

            if(xchg->nb>idx+1){
                size_t move_count=xchg->nb-idx-1;
                memmove(&xchg->buys[idx],&xchg->buys[idx+1],move_count*sizeof(ORDER*));
            }

            xchg->nb=xchg->nb-1;

            notify_canceled(o,q);

            if(quantity){
                *quantity=q;
            }

            order_free(o);
            ok=0;
        }

    }else{
        int found2=find_order_index(xchg->sells,xchg->ns,order,&idx);

        if(found2){
            ORDER *o=xchg->sells[idx];

            if(o->trader==trader){
                quantity_t q=o->qty;
                account_increase_inventory(trader_get_account(trader),q);

                if(xchg->ns>idx+1){
                    size_t move_count=xchg->ns-idx-1;
                    memmove(&xchg->sells[idx],&xchg->sells[idx+1],move_count*sizeof(ORDER*));
                }

                xchg->ns=xchg->ns-1;

                notify_canceled(o,q);

                if(quantity){
                    *quantity=q;
                }

                order_free(o);
                ok=0;
            }

        }

    }

    pthread_mutex_unlock(&xchg->mtx);
    return ok;

}
