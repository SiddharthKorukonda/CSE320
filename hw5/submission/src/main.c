#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <signal.h>
#include <pthread.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/types.h>
#include "client_registry.h"
#include "exchange.h"
#include "account.h"
#include "trader.h"
#include "server.h"
#include "debug.h"

extern EXCHANGE *exchange;
extern CLIENT_REGISTRY *client_registry;

static int listenfd=-1;
static volatile sig_atomic_t terminate_requested=0;

static void handle_signal(int sig){
    (void)sig;
    terminate_requested=1;
    if(listenfd>=0){
        close(listenfd);
    }

    if(client_registry){
        creg_shutdown_all(client_registry);
    }

}

static void usage(const char *prog){
    fprintf(stderr,"Usage: %s -p <port>\n",prog);
    exit(1);

}

int main(int argc,char *argv[]){
    int opt;
    long port=-1;

    while((opt=getopt(argc,argv,"p:"))!=-1){
        if(opt=='p'){
            char *end=NULL;
            port=strtol(optarg,&end,10);
            if(!optarg[0]){
                usage(argv[0]);
            }

            if(*end){
                usage(argv[0]);
            }

            if(port<=0){
                usage(argv[0]);
            }

            if(port>65535){
                usage(argv[0]);
            }

        }else{
            usage(argv[0]);
        }

    }

    if(port<0){
        usage(argv[0]);
    }

    if(optind!=argc){
        usage(argv[0]);
    }

    accounts_init();

    traders_init();

    exchange=exchange_init();
    if(!exchange){
        fprintf(stderr,"exchange_init failed\n");
        exit(1);
    }

    client_registry=creg_init();
    if(!client_registry){
        fprintf(stderr,"creg_init failed\n");
        exit(1);
    }

    struct sigaction sa;
    memset(&sa,0,sizeof(sa));
    sa.sa_handler=handle_signal;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGHUP,&sa,NULL);
    sigaction(SIGINT,&sa,NULL);
    sigaction(SIGTERM,&sa,NULL);

    listenfd=socket(AF_INET,SOCK_STREAM,0);
    if(listenfd<0){
        perror("socket");
        exit(1);
    }

    int optval=1;
    setsockopt(listenfd,SOL_SOCKET,SO_REUSEADDR,&optval,sizeof(optval));

    struct sockaddr_in addr;
    memset(&addr,0,sizeof(addr));
    addr.sin_family=AF_INET;
    addr.sin_addr.s_addr=htonl(INADDR_ANY);
    addr.sin_port=htons((uint16_t)port);

    if(bind(listenfd,(struct sockaddr*)&addr,sizeof(addr))<0){
        perror("bind");
        exit(1);
    }

    if(listen(listenfd,64)<0){
        perror("listen");
        exit(1);
    }

    info("Bourse server listening on 0.0.0.0:%ld",port);

    while(!terminate_requested){
        struct sockaddr_in cli_addr;
        socklen_t cli_len=sizeof(cli_addr);
        int connfd=accept(listenfd,(struct sockaddr*)&cli_addr,&cli_len);

        if(connfd<0){
            if(errno==EINTR){
                continue;
            }

            if(terminate_requested){
                break;
            }

            perror("accept");
            continue;
        }

        int *fdp=malloc(sizeof(int));
        if(!fdp){
            close(connfd);
        }else{
            *fdp=connfd;
            pthread_t tid;
            int rc=pthread_create(&tid,NULL,brs_client_service,fdp);
            if(rc!=0){
                perror("pthread_create");
                close(connfd);
                free(fdp);
            }

        }

    }

    if(listenfd>=0){
        close(listenfd);
        listenfd=-1;
    }

    debug("Waiting for service threads to terminate...");

    creg_wait_for_empty(client_registry);

    debug("All service threads terminated.");

    creg_fini(client_registry);
    client_registry=NULL;

    exchange_fini(exchange);
    exchange=NULL;

    traders_fini();

    accounts_fini();

    debug("Bourse server terminating");
    return 0;

}
