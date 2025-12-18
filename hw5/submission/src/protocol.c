#include <errno.h>
#include <unistd.h>
#include <string.h>
#include <time.h>
#include <arpa/inet.h>
#include <stdlib.h>
#include "protocol.h"
#include "debug.h"

static ssize_t writen(int fd,const void *vptr,size_t n){
    size_t nleft=n;
    const char *ptr=(const char*)vptr;

    while(nleft>0){
        ssize_t nw=write(fd,ptr,nleft);
        if(nw<0){
            if(errno==EINTR){
                continue;
            }

            return -1;
        }

        if(nw==0){
            continue;
        }

        nleft=(size_t)(nleft-(size_t)nw);
        ptr=ptr+nw;
    }

    return (ssize_t)n;

}

static ssize_t readn(int fd,void *vptr,size_t n){
    size_t nleft=n;
    char *ptr=(char*)vptr;

    while(nleft>0){
        ssize_t nr=read(fd,ptr,nleft);
        if(nr<0){
            if(errno==EINTR){
                continue;
            }

            return -1;
        }

        if(nr==0){
            return (ssize_t)(n-nleft);
        }

        nleft=(size_t)(nleft-(size_t)nr);
        ptr=ptr+nr;
    }

    return (ssize_t)n;

}

int proto_send_packet(int fd,BRS_PACKET_HEADER *hdr,void *payload){
    if(!hdr){
        errno=EINVAL;
        return -1;
    }

    struct timespec ts;
    if(clock_gettime(CLOCK_REALTIME,&ts)==0){
        hdr->timestamp_sec=htonl((uint32_t)ts.tv_sec);
        hdr->timestamp_nsec=htonl((uint32_t)ts.tv_nsec);
    }

    size_t payload_size=ntohs(hdr->size);
    if(payload_size>0){
        if(payload==NULL){
            errno=EINVAL;
            return -1;
        }

    }

    if(writen(fd,hdr,sizeof(*hdr))<0){
        return -1;
    }

    if(payload_size>0){
        if(writen(fd,payload,payload_size)<0){
            return -1;
        }

    }

    return 0;

}

int proto_recv_packet(int fd,BRS_PACKET_HEADER *hdr,void **payloadp){
    if(!hdr){
        return -1;
    }

    if(!payloadp){
        return -1;
    }

    *payloadp=NULL;

    ssize_t nr=readn(fd,hdr,sizeof(*hdr));
    if(nr==0){
        errno=ECONNRESET;
        return -1;
    }

    if(nr<0){
        return -1;
    }

    if((size_t)nr<sizeof(*hdr)){
        errno=EPROTO;
        return -1;
    }

    uint16_t nsize=ntohs(hdr->size);
    if(nsize>0){
        void *buf=malloc(nsize);
        if(!buf){
            errno=ENOMEM;
            return -1;
        }

        ssize_t pr=readn(fd,buf,nsize);
        if(pr<0){
            free(buf);
            return -1;
        }

        if((size_t)pr<nsize){
            free(buf);
            errno=EPROTO;
            return -1;
        }

        *payloadp=buf;
    }

    return 0;

}
