#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <string.h>
#include <errno.h>
#include <arpa/inet.h>
#include "server.h"
#include "protocol.h"
#include "trader.h"
#include "account.h"
#include "client_registry.h"
#include "exchange.h"
#include "debug.h"

EXCHANGE *exchange;
CLIENT_REGISTRY *client_registry;

static void fill_status(TRADER *trader,orderid_t oid,quantity_t qty,BRS_STATUS_INFO *info){
    memset(info,0,sizeof(*info));
    account_get_status(trader_get_account(trader),info);
    BRS_STATUS_INFO exs;
    memset(&exs,0,sizeof(exs));
    exchange_get_status(exchange,trader_get_account(trader),&exs);
    info->bid=exs.bid;
    info->ask=exs.ask;
    info->last=exs.last;
    info->orderid=htonl(oid);
    info->quantity=htonl(qty);
}

void *brs_client_service(void *arg){
    int fd=*(int*)arg;
    free(arg);
    pthread_detach(pthread_self());
    creg_register(client_registry,fd);
    TRADER *trader=NULL;
    for(;;){
        BRS_PACKET_HEADER hdr;
        void *payload=NULL;
        if(proto_recv_packet(fd,&hdr,&payload)<0){
            if(payload)free(payload);
            break;
        }
        uint8_t type=hdr.type;
        uint16_t psz=ntohs(hdr.size);
        int handled=0;
        if(type==BRS_LOGIN_PKT){
            if(trader!=NULL){
                BRS_PACKET_HEADER rh;
                memset(&rh,0,sizeof(rh));
                rh.type=BRS_NACK_PKT;
                rh.size=htons(0);
                proto_send_packet(fd,&rh,NULL);
                handled=1;
            }else{
                char *name=calloc(psz+1,1);
                if(!name){
                    handled=1;
                }else{
                    memcpy(name,payload,psz);
                    TRADER *t=trader_login(fd,name);
                    free(name);
                    if(!t){
                        BRS_PACKET_HEADER rh;
                        memset(&rh,0,sizeof(rh));
                        rh.type=BRS_NACK_PKT;
                        rh.size=htons(0);
                        proto_send_packet(fd,&rh,NULL);
                    }else{
                        trader=t;
                        BRS_PACKET_HEADER rh;
                        memset(&rh,0,sizeof(rh));
                        rh.type=BRS_ACK_PKT;
                        rh.size=htons(0);
                        proto_send_packet(fd,&rh,NULL);
                    }
                    handled=1;
                }
            }
        }else if(type==BRS_STATUS_PKT){
            if(!trader){
                BRS_PACKET_HEADER rh;
                memset(&rh,0,sizeof(rh));
                rh.type=BRS_NACK_PKT;
                rh.size=htons(0);
                proto_send_packet(fd,&rh,NULL);
                handled=1;
            }else{
                BRS_STATUS_INFO si;
                fill_status(trader,0,0,&si);
                trader_send_ack(trader,&si);
                handled=1;
            }
        }else if(type==BRS_DEPOSIT_PKT){
            if(!trader){
                BRS_PACKET_HEADER rh;
                memset(&rh,0,sizeof(rh));
                rh.type=BRS_NACK_PKT;
                rh.size=htons(0);
                proto_send_packet(fd,&rh,NULL);
                handled=1;
            }else{
                if(psz==sizeof(BRS_FUNDS_INFO)){
                    BRS_FUNDS_INFO *fi=(BRS_FUNDS_INFO*)payload;
                    funds_t amt=ntohl(fi->amount);
                    account_increase_balance(trader_get_account(trader),amt);
                    BRS_STATUS_INFO si;
                    fill_status(trader,0,0,&si);
                    trader_send_ack(trader,&si);
                }
                handled=1;
            }
        }else if(type==BRS_WITHDRAW_PKT){
            if(!trader){
                BRS_PACKET_HEADER rh;
                memset(&rh,0,sizeof(rh));
                rh.type=BRS_NACK_PKT;
                rh.size=htons(0);
                proto_send_packet(fd,&rh,NULL);
                handled=1;
            }else{
                if(psz==sizeof(BRS_FUNDS_INFO)){
                    BRS_FUNDS_INFO *fi=(BRS_FUNDS_INFO*)payload;
                    funds_t amt=ntohl(fi->amount);
                    int ok=account_decrease_balance(trader_get_account(trader),amt);
                    if(ok==0){
                        BRS_STATUS_INFO si;
                        fill_status(trader,0,0,&si);
                        trader_send_ack(trader,&si);
                    }else{
                        trader_send_nack(trader);
                    }
                }
                handled=1;
            }
        }else if(type==BRS_ESCROW_PKT){
            if(!trader){
                BRS_PACKET_HEADER rh;
                memset(&rh,0,sizeof(rh));
                rh.type=BRS_NACK_PKT;
                rh.size=htons(0);
                proto_send_packet(fd,&rh,NULL);
                handled=1;
            }else{
                if(psz==sizeof(BRS_ESCROW_INFO)){
                    BRS_ESCROW_INFO *ei=(BRS_ESCROW_INFO*)payload;
                    quantity_t q=ntohl(ei->quantity);
                    account_increase_inventory(trader_get_account(trader),q);
                    BRS_STATUS_INFO si;
                    fill_status(trader,0,0,&si);
                    trader_send_ack(trader,&si);
                }
                handled=1;
            }
        }else if(type==BRS_RELEASE_PKT){
            if(!trader){
                BRS_PACKET_HEADER rh;
                memset(&rh,0,sizeof(rh));
                rh.type=BRS_NACK_PKT;
                rh.size=htons(0);
                proto_send_packet(fd,&rh,NULL);
                handled=1;
            }else{
                if(psz==sizeof(BRS_ESCROW_INFO)){
                    BRS_ESCROW_INFO *ei=(BRS_ESCROW_INFO*)payload;
                    quantity_t q=ntohl(ei->quantity);
                    int ok=account_decrease_inventory(trader_get_account(trader),q);
                    if(ok==0){
                        BRS_STATUS_INFO si;
                        fill_status(trader,0,0,&si);
                        trader_send_ack(trader,&si);
                    }else{
                        trader_send_nack(trader);
                    }
                }
                handled=1;
            }
        }else if(type==BRS_BUY_PKT){
            if(!trader){
                BRS_PACKET_HEADER rh;
                memset(&rh,0,sizeof(rh));
                rh.type=BRS_NACK_PKT;
                rh.size=htons(0);
                proto_send_packet(fd,&rh,NULL);
                handled=1;
            }else{
                if(psz==sizeof(BRS_ORDER_INFO)){
                    BRS_ORDER_INFO *oi=(BRS_ORDER_INFO*)payload;
                    quantity_t q=ntohl(oi->quantity);
                    funds_t p=ntohl(oi->price);
                    orderid_t oid=exchange_post_buy(exchange,trader,q,p);
                    if(oid!=0){
                        BRS_STATUS_INFO si;
                        fill_status(trader,oid,0,&si);
                        trader_send_ack(trader,&si);
                    }else{
                        trader_send_nack(trader);
                    }
                }
                handled=1;
            }
        }else if(type==BRS_SELL_PKT){
            if(!trader){
                BRS_PACKET_HEADER rh;
                memset(&rh,0,sizeof(rh));
                rh.type=BRS_NACK_PKT;
                rh.size=htons(0);
                proto_send_packet(fd,&rh,NULL);
                handled=1;
            }else{
                if(psz==sizeof(BRS_ORDER_INFO)){
                    BRS_ORDER_INFO *oi=(BRS_ORDER_INFO*)payload;
                    quantity_t q=ntohl(oi->quantity);
                    funds_t p=ntohl(oi->price);
                    orderid_t oid=exchange_post_sell(exchange,trader,q,p);
                    if(oid!=0){
                        BRS_STATUS_INFO si;
                        fill_status(trader,oid,0,&si);
                        trader_send_ack(trader,&si);
                    }else{
                        trader_send_nack(trader);
                    }
                }
                handled=1;
            }
        }else if(type==BRS_CANCEL_PKT){
            if(!trader){
                BRS_PACKET_HEADER rh;
                memset(&rh,0,sizeof(rh));
                rh.type=BRS_NACK_PKT;
                rh.size=htons(0);
                proto_send_packet(fd,&rh,NULL);
                handled=1;
            }else{
                if(psz==sizeof(BRS_CANCEL_INFO)){
                    BRS_CANCEL_INFO *ci=(BRS_CANCEL_INFO*)payload;
                    orderid_t oid=ntohl(ci->order);
                    quantity_t cancelled=0;
                    int rc=exchange_cancel(exchange,trader,oid,&cancelled);
                    if(rc==0){
                        BRS_STATUS_INFO si;
                        fill_status(trader,oid,cancelled,&si);
                        trader_send_ack(trader,&si);
                    }else{
                        trader_send_nack(trader);
                    }
                }
                handled=1;
            }
        }else{
            if(!trader){
                BRS_PACKET_HEADER rh;
                memset(&rh,0,sizeof(rh));
                rh.type=BRS_NACK_PKT;
                rh.size=htons(0);
                proto_send_packet(fd,&rh,NULL);
            }
            handled=1;
        }
        if(payload)free(payload);
        if(!handled)break;
    }
    if(trader){
        trader_logout(trader);
        trader=NULL;
    }
    creg_unregister(client_registry,fd);
    close(fd);
    return NULL;
}
