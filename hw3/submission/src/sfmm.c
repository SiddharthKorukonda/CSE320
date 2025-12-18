/**
 * Do not submit your assignment with a main function in this file.
 * If you submit with a main function in this file, you will get a zero.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <stdint.h>
#include <stddef.h>
#include "debug.h"
#include "sfmm.h"

int isInitialized=0;

// Extracts the block size from the block header
size_t bsize(sf_block *block){
    size_t result=block->header;
    result&=~(size_t)0xF;
    return result;
}

// Checks allocation status of current block or previous block
int allocation(sf_block *block,int checkPrev){
    size_t mask=0;
    
    if (checkPrev){
        mask=0x1;
    }else{
        mask=0x2;
    }
    
    size_t temp=block->header&mask;
    
    if (temp!=0){
        return 1;
    }else{
        return 0;
    }
}

// Sets the header of a block with size and allocation bits
void header(sf_block *block,size_t sizeValue,int allocBit,int prevAllocBit){
    size_t header_value=sizeValue&~(size_t)0xF;
    
    if (allocBit){
        header_value|=0x2;
    }
    
    if (prevAllocBit){
        header_value|=0x1;
    }
    
    block->header=header_value;
}

// Sets the footer of a free block to match its header
void footer(sf_block *block){
    size_t offset=bsize(block)-8;
    char *base=(char *)&block->header;
    char *address=base+offset;
    
    sf_footer *footer_ptr=(sf_footer *)address;
    *footer_ptr=block->header;
}

// Returns a pointer to the next block in the heap
sf_block *nextBlockPointer(sf_block *block){
    size_t block_size=bsize(block);
    size_t offset=block_size-8;
    
    char *base=(char *)&block->header;
    char *address=base+offset;
    
    return (sf_block *)address;
}

// Returns a pointer to the previous block in the heap
sf_block *prevBlockPointer(sf_block *block){
    size_t prevSize=block->prev_footer&~(size_t)0xF;
    char *address=(char *)block;
    char *previous=address-prevSize;
    
    return (sf_block *)previous;
}

// Aligns the requested payload size to meet alignment requirements
size_t alignBlock(size_t requestPayload){
    size_t total_needed=requestPayload+sizeof(sf_header);
    size_t aligned=total_needed+15;
    aligned&=~((size_t)15);
    
    if (aligned<32){
        aligned=32;
    }
    
    return aligned;
}

// Removes a block from its free list using search-based approach
void unlinkBlock(sf_block *block){
    sf_block *previous=block->body.links.prev;
    sf_block *next=block->body.links.next;
    
    previous->body.links.next=next;
    next->body.links.prev=previous;
    
    block->body.links.next=NULL;
    block->body.links.prev=NULL;
}

// Inserts a block at the front of a specific free list
void insertBlock(int listIndex,sf_block *block){
    sf_block *head=&sf_free_list_heads[listIndex];
    sf_block *first=head->body.links.next;
    
    block->body.links.next=first;
    block->body.links.prev=head;
    
    first->body.links.prev=block;
    head->body.links.next=block;
}

// Adds a free block to the appropriate segregated free list
void add(sf_block *block){
    size_t block_size=bsize(block);
    int prevStatus=allocation(block,1);
    
    header(block,block_size,0,prevStatus);
    footer(block);
    
    size_t offset=block_size;
    char *base=(char *)&block->header;
    char *nextAddr=base+offset;
    sf_header *next_header=(sf_header *)nextAddr;
    
    size_t nextSize=(*next_header)&~0xF;
    int index=0;
    
    if (nextSize==0){
        index=NUM_FREE_LISTS-1;
    }else{
        if (block_size<=32){
            index=0;
        }else{
            size_t bound=32;
            int i=1;
            
            for (i=1;i<NUM_FREE_LISTS-2;i++){
                bound<<=1;
                
                if (block_size<=bound){
                    index=i;
                    break;
                }
            }
            
            if (i==NUM_FREE_LISTS-2){
                index=NUM_FREE_LISTS-2;
            }
        }
    }
    
    if (index==NUM_FREE_LISTS-1){
        sf_block *head=&sf_free_list_heads[index];
        sf_block *it=head->body.links.next;
        
        int keepGoing=1;
        
        while (keepGoing){
            if (it==head){
                keepGoing=0;
            }else{
                sf_block *next_block=it->body.links.next;
                unlinkBlock(it);
                
                size_t itSize=bsize(it);
                int properClass=0;
                
                if (itSize<=32){
                    properClass=0;
                }else{
                    size_t bound=32;
                    int j=1;
                    
                    for (j=1;j<NUM_FREE_LISTS-2;j++){
                        bound<<=1;
                        
                        if (itSize<=bound){
                            properClass=j;
                            break;
                        }
                    }
                    
                    if (j==NUM_FREE_LISTS-2){
                        properClass=NUM_FREE_LISTS-2;
                    }
                }
                
                insertBlock(properClass,it);
                it=next_block;
            }
        }
    }
    
    insertBlock(index,block);
}

// Merges a free block with adjacent free blocks
sf_block *coalesce(sf_block *block){
    size_t block_size=bsize(block);
    int canMergePrev=!allocation(block,1);
    
    if (canMergePrev){
        sf_block *previous=prevBlockPointer(block);
        unlinkBlock(previous);
        
        size_t prevSize=bsize(previous);
        block_size+=prevSize;
        block=previous;
    }
    
    sf_block *next=nextBlockPointer(block);
    int canMergeNext=!allocation(next,0);
    
    if (canMergeNext){
        unlinkBlock(next);
        
        size_t nextSize=bsize(next);
        block_size+=nextSize;
    }
    
    int prevStatus=allocation(block,1);
    header(block,block_size,0,prevStatus);
    footer(block);
    
    sf_block *after=nextBlockPointer(block);
    after->prev_footer=block->header;
    
    size_t preserved=after->header&0xE;
    size_t sizePart=after->header&~0xF;
    after->header=preserved|sizePart;
    
    return block;
}

// Extends the heap by requesting additional memory from the system
sf_block *heap(){
    if (isInitialized){
        char *oldEnd=(char *)sf_mem_end();
        void *growth=sf_mem_grow();
        
        if (growth==NULL){
            return NULL;
        }
        
        int wilderness_index=NUM_FREE_LISTS-1;
        sf_block *wilderness_head=sf_free_list_heads[wilderness_index].body.links.next;
        sf_block *sentinel=&sf_free_list_heads[wilderness_index];
        
        if (wilderness_head==sentinel){
            // No wilderness block exists
            size_t offset=16;
            char *newAddr=oldEnd-offset;
            sf_block *new_block=(sf_block *)newAddr;
            
            size_t epiOffset=8;
            char *epiAddr=oldEnd-epiOffset;
            sf_header *oldEpi=(sf_header *)epiAddr;
            
            size_t prevBit=(*oldEpi)&0x1;
            int prev_allocated=prevBit!=0?1:0;
            
            header(new_block,PAGE_SZ,0,prev_allocated);
            footer(new_block);
            
            char *newEnd=(char *)sf_mem_end();
            size_t newEpiOffset=8;
            char *newEpiAddr=newEnd-newEpiOffset;
            sf_header *epilogue=(sf_header *)newEpiAddr;
            *epilogue=0x2;
            
            sf_block *merged=coalesce(new_block);
            add(merged);
            
            return merged;
        }
        
        // Extend existing wilderness block
        unlinkBlock(wilderness_head);
        
        size_t oldSize=bsize(wilderness_head);
        size_t newSize=oldSize+PAGE_SZ;
        int prevStatus=allocation(wilderness_head,1);
        
        header(wilderness_head,newSize,0,prevStatus);
        footer(wilderness_head);
        
        char *newEnd=(char *)sf_mem_end();
        size_t epiOffset=8;
        char *epiAddr=newEnd-epiOffset;
        sf_header *epilogue=(sf_header *)epiAddr;
        *epilogue=0x2;
        
        add(wilderness_head);
        
        return wilderness_head;
    }
    
    // Initialize heap for the first time
    for (int i=0;i<NUM_FREE_LISTS;i++){
        sf_block *head=&sf_free_list_heads[i];
        head->header=0;
        head->prev_footer=0;
        head->body.links.next=head;
        head->body.links.prev=head;
    }
    
    void *growth=sf_mem_grow();
    
    if (growth==NULL){
        sf_errno=ENOMEM;
        return NULL;
    }
    
    char *start=(char *)sf_mem_start();
    char *end=(char *)sf_mem_end();
    
    sf_block *prologue=(sf_block *)start;
    prologue->prev_footer=0;
    header(prologue,32,1,0);
    
    size_t proOffset=32-sizeof(sf_footer);
    char *proBase=(char *)&prologue->header;
    char *firstAddr=proBase+proOffset;
    
    sf_block *first=(sf_block *)firstAddr;
    
    char *freeBase=(char *)&first->header;
    size_t available=end-freeBase;
    size_t freeSize=available-sizeof(sf_header);
    
    header(first,freeSize,0,1);
    footer(first);
    
    size_t epiOffset=8;
    char *epiAddr=end-epiOffset;
    sf_header *epilogue=(sf_header *)epiAddr;
    *epilogue=0x2;
    
    sf_block *after=nextBlockPointer(first);
    after->prev_footer=first->header;
    
    add(first);
    
    isInitialized=1;
    
    return first;
}

// Finds a suitable free block for the requested size
sf_block *fitBlock(size_t needSize){
    
    size_t aligned=needSize;
    int startIndex=0;
    
    if (aligned<=32){
        startIndex=0;
    }else{
        size_t bound=32;
        int i=1;
        
        for (i=1;i<NUM_FREE_LISTS-2;i++){
            bound<<=1;
            
            if (aligned<=bound){
                startIndex=i;
                break;
            }
        }
        
        if (i==NUM_FREE_LISTS-2){
            startIndex=NUM_FREE_LISTS-2;
        }
    }
    
    for (int list_idx=startIndex;list_idx<NUM_FREE_LISTS-1;list_idx++){
        sf_block *head=&sf_free_list_heads[list_idx];
        sf_block *current=head->body.links.next;
        
        while (current!=head){
            size_t block_size=bsize(current);
            
            if (block_size>=needSize){
                return current;
            }
            
            current=current->body.links.next;
        }
    }
    
    int wilderness_index=NUM_FREE_LISTS-1;
    sf_block *wilderness_block=sf_free_list_heads[wilderness_index].body.links.next;
    
    if (wilderness_block==&sf_free_list_heads[wilderness_index]){
        wilderness_block=heap();
        
        if (wilderness_block==NULL){
            return NULL;
        }
    }
    
    int keepExtending=1;
    int loopCount=0;
    
    while (keepExtending){
        if (loopCount>9999){
            keepExtending=0;
        }else{
            size_t wildSize=bsize(wilderness_block);
            
            if (wildSize>=needSize){
                keepExtending=0;
            }else{
                wilderness_block=heap();
                
                if (wilderness_block==NULL){
                    return NULL;
                }
                
                loopCount++;
            }
        }
    }
    
    return wilderness_block;
}

// Allocates a block and splits it if enough space remains
sf_block *placeBlock(size_t needSize){
    sf_block *block=fitBlock(needSize);
    
    if (block==NULL){
        return NULL;
    }
    
    size_t block_size=bsize(block);
    unlinkBlock(block);
    
    size_t remainder=block_size-needSize;
    
    if (block_size>=needSize+32){
        int prevStatus=allocation(block,1);
        header(block,needSize,1,prevStatus);
        
        char *base=(char *)block;
        char *remainder_address=base+needSize;
        sf_block *remainder_block=(sf_block *)remainder_address;
        
        header(remainder_block,remainder,0,1);
        footer(remainder_block);
        
        sf_block *after=nextBlockPointer(remainder_block);
        after->prev_footer=remainder_block->header;
        
        size_t preserved=after->header&0xE;
        size_t sizePart=after->header&~0xF;
        after->header=preserved|sizePart;
        
        add(remainder_block);
    }else{
        int prevStatus=allocation(block,1);
        header(block,block_size,1,prevStatus);
        
        sf_block *after=nextBlockPointer(block);
        after->prev_footer=block->header;
        after->header|=0x1;
    }
    
    return block;
}

void *sf_malloc(size_t size){
    if (size==0){
        return NULL;
    }
    
    if (!isInitialized){
        sf_block *result=heap();
        
        if (result==NULL){
            return NULL;
        }
    }
    
    size_t needSize=alignBlock(size);
    sf_block *fit=placeBlock(needSize);
    
    if (fit==NULL){
        sf_errno=ENOMEM;
        return NULL;
    }
    
    void *result=fit->body.payload;
    
    return result;
}

void sf_free(void *pp){
    if (pp==NULL){
        abort();
    }
    
    size_t address=(size_t)pp;
    size_t check=address&15;
    
    if (check!=0){
        abort();
    }
    
    size_t offset=offsetof(sf_block,body);
    char *ptr=(char *)pp;
    char *blockAddr=ptr-offset;
    
    sf_block *block=(sf_block *)blockAddr;
    
    void *heapStart=sf_mem_start();
    void *heapEnd=sf_mem_end();
    
    if ((void *)block<heapStart){
        abort();
    }
    
    if ((void *)block>=heapEnd){
        abort();
    }
    
    size_t block_size=bsize(block);
    
    if (block_size<32){
        abort();
    }
    
    size_t alignCheck=block_size&15;
    
    if (alignCheck!=0){
        abort();
    }
    
    int isAlloc=allocation(block,0);
    
    if (!isAlloc){
        abort();
    }
    
    int prevStatus=allocation(block,1);
    header(block,block_size,0,prevStatus);
    footer(block);
    
    sf_block *after=nextBlockPointer(block);
    after->prev_footer=block->header;
    
    size_t preserved=after->header&0xE;
    size_t sizePart=after->header&~0xF;
    after->header=preserved|sizePart;
    
    int canMergePrev=!allocation(block,1);
    
    if (canMergePrev){
        sf_block *previous=prevBlockPointer(block);
        unlinkBlock(previous);
        
        size_t prevSize=bsize(previous);
        block_size+=prevSize;
        block=previous;
        
        prevStatus=allocation(block,1);
        header(block,block_size,0,prevStatus);
        footer(block);
    }
    
    sf_block *next=nextBlockPointer(block);
    size_t nextSize=next->header&~0xF;
    
    if (nextSize!=0){
        int isNextAlloc=allocation(next,0);
        
        if (!isNextAlloc){
            unlinkBlock(next);
            
            size_t next_block_size=bsize(next);
            block_size+=next_block_size;
            
            prevStatus=allocation(block,1);
            header(block,block_size,0,prevStatus);
            footer(block);
        }
    }
    
    after=nextBlockPointer(block);
    after->prev_footer=block->header;
    
    preserved=after->header&0xE;
    sizePart=after->header&~0xF;
    after->header=preserved|sizePart;
    
    add(block);
}

void *sf_realloc(void *pp,size_t rsize){
    if (pp==NULL){
        return sf_malloc(rsize);
    }
    
    if (rsize==0){
        sf_free(pp);
        return NULL;
    }
    
    size_t address=(size_t)pp;
    size_t check=address&15;
    
    if (check!=0){
        return NULL;
    }
    
    size_t offset=offsetof(sf_block,body);
    char *ptr=(char *)pp;
    char *blockAddr=ptr-offset;
    
    sf_block *block=(sf_block *)blockAddr;
    
    void *heapStart=sf_mem_start();
    void *heapEnd=sf_mem_end();
    
    if ((void *)block<heapStart){
        return NULL;
    }
    
    if ((void *)block>=heapEnd){
        return NULL;
    }
    
    int isAlloc=allocation(block,0);
    
    if (!isAlloc){
        return NULL;
    }
    
    size_t oldSize=bsize(block);
    size_t want=alignBlock(rsize);
    
    if (want<=oldSize){
        size_t remainder=oldSize-want;
        
        if (remainder>=32){
            int prevStatus=allocation(block,1);
            header(block,want,1,prevStatus);
            
            char *base=(char *)block;
            char *remainder_address=base+want;
            sf_block *remainder_block=(sf_block *)remainder_address;
            
            header(remainder_block,remainder,0,1);
            footer(remainder_block);
            
            sf_block *after=nextBlockPointer(remainder_block);
            after->prev_footer=remainder_block->header;
            
            size_t preserved=after->header&0xE;
            size_t sizePart=after->header&~0xF;
            after->header=preserved|sizePart;
            
            sf_block *coalesced=coalesce(remainder_block);
            add(coalesced);
        }
        
        return pp;
    }
    
    sf_block *next=nextBlockPointer(block);
    size_t nextSize=next->header&~0xF;
    
    if (nextSize!=0){
        int isNextAlloc=allocation(next,0);
        
        if (!isNextAlloc){
            size_t next_block_size=bsize(next);
            size_t combo=oldSize+next_block_size;
            
            if (combo>=want){
                unlinkBlock(next);
                
                size_t remainder=combo-want;
                int prevStatus=allocation(block,1);
                
                header(block,want,1,prevStatus);
                
                if (remainder>=32){
                    char *base=(char *)block;
                    char *remainder_address=base+want;
                    sf_block *remainder_block=(sf_block *)remainder_address;
                    
                    header(remainder_block,remainder,0,1);
                    footer(remainder_block);
                    
                    sf_block *after=nextBlockPointer(remainder_block);
                    after->prev_footer=remainder_block->header;
                    
                    size_t preserved=after->header&0xE;
                    size_t sizePart=after->header&~0xF;
                    after->header=preserved|sizePart;
                    
                    sf_block *coalesced=coalesce(remainder_block);
                    add(coalesced);
                }else{
                    sf_block *after=nextBlockPointer(block);
                    after->prev_footer=block->header;
                    after->header|=0x1;
                }
                
                void *result=block->body.payload;
                
                return result;
            }
        }
    }
    
    void *new_pointer=sf_malloc(rsize);
    
    if (new_pointer==NULL){
        return NULL;
    }
    
    size_t headerSize=sizeof(sf_header);
    size_t oldPayload=oldSize-headerSize;
    
    size_t copySize=0;
    
    if (rsize<oldPayload){
        copySize=rsize;
    }else{
        copySize=oldPayload;
    }
    
    memcpy(new_pointer,pp,copySize);
    sf_free(pp);
    
    return new_pointer;
}
