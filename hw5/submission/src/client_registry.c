#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <string.h>
#include <sys/socket.h>
#include "client_registry.h"
#include "debug.h"

typedef struct client_registry{
    pthread_mutex_t mtx;
    pthread_cond_t empty;
    int *fds;
    size_t cap;
    size_t count;
} CLIENT_REGISTRY;

CLIENT_REGISTRY *creg_init(){
    CLIENT_REGISTRY *cr=calloc(1,sizeof(*cr));
    if(!cr){
        return NULL;
    }

    pthread_mutex_init(&cr->mtx,NULL);
    pthread_cond_init(&cr->empty,NULL);
    cr->cap=16;
    cr->fds=calloc(cr->cap,sizeof(int));
    cr->count=0;
    return cr;

}

void creg_fini(CLIENT_REGISTRY *cr){
    if(!cr){
        return;
    }

    pthread_mutex_lock(&cr->mtx);
    free(cr->fds);
    cr->fds=NULL;
    cr->cap=0;
    cr->count=0;
    pthread_mutex_unlock(&cr->mtx);

    pthread_mutex_destroy(&cr->mtx);
    pthread_cond_destroy(&cr->empty);
    free(cr);

}

static void cr_expand_if_needed(CLIENT_REGISTRY *cr){
    if(cr->count<cr->cap){
        return;
    }

    size_t ncap;
    if(cr->cap>0){
        ncap=cr->cap*2;
    }else{
        ncap=16;
    }

    int *nfds=realloc(cr->fds,ncap*sizeof(int));
    if(!nfds){
        return;
    }

    cr->fds=nfds;
    cr->cap=ncap;

}

int creg_register(CLIENT_REGISTRY *cr,int fd){
    pthread_mutex_lock(&cr->mtx);

    for(size_t i=0;i<cr->count;i++){
        if(cr->fds[i]==fd){
            pthread_mutex_unlock(&cr->mtx);
            return 0;
        }

    }

    cr_expand_if_needed(cr);

    if(cr->count<cr->cap){
        cr->fds[cr->count]=fd;
        cr->count=cr->count+1;
    }

    pthread_mutex_unlock(&cr->mtx);
    return 0;

}

int creg_unregister(CLIENT_REGISTRY *cr,int fd){
    pthread_mutex_lock(&cr->mtx);

    size_t i=0;
    while(i<cr->count){
        if(cr->fds[i]==fd){
            break;
        }

        i=i+1;
    }

    if(i<cr->count){
        cr->fds[i]=cr->fds[cr->count-1];
        cr->count=cr->count-1;

        if(cr->count==0){
            pthread_cond_broadcast(&cr->empty);
        }

    }

    pthread_mutex_unlock(&cr->mtx);
    return 0;

}

void creg_wait_for_empty(CLIENT_REGISTRY *cr){
    pthread_mutex_lock(&cr->mtx);

    while(cr->count>0){
        pthread_cond_wait(&cr->empty,&cr->mtx);
    }

    pthread_mutex_unlock(&cr->mtx);

}

void creg_shutdown_all(CLIENT_REGISTRY *cr){
    pthread_mutex_lock(&cr->mtx);

    for(size_t i=0;i<cr->count;i++){
        shutdown(cr->fds[i],SHUT_RDWR);
    }

    pthread_mutex_unlock(&cr->mtx);

}
