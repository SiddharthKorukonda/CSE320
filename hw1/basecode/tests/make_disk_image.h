#ifndef MAKE_DISK_IMAGE_H
#define MAKE_DISK_IMAGE_H

#include "ufs.h"

#include <stdint.h>
/** 
 * Function type to modify an inode in place
 * @param inode The inode to modify
 * @param modifier_args Additional arguments needed for modification, passed as a pointer to a 
 * struct holding the arguments specific to the modification function.
 * @return 0 on success, -1 on failure
 * 
 * Example usage:
 * 
 * typedef struct {
 *     int invalid_block_number;
 * } bad_block_args_t;
 * 
 * int modifier_bad_block(void *inode_v, void *args_v) {
 *  struct inode *ip = (struct inode *)inode_v;
 *  bad_block_args_t *bb_args = (bad_block_args_t *)args_v;
 *  inode->i_addr[0] = bb_args->invalid_block_number;
 *  return 0;
 * }
 */ 
typedef int (*inode_modifier_fn)(FILE *new_disk_img, void *inode, void *modifier_args);

int create_broken_disk_image_inodes(char *existing_disk_image, int *inum_list, int inum_list_size, 
    inode_modifier_fn modify_inode, void *modifier_args, char *new_disk_image);

// Consistency error injection args
struct bad_entry_args_t {
    int bad_idx;
    int bad_val;
};

struct bad_link_count_args_t {
    int bad_nlink_val;
};

// Overwrite an existing file with an existing (duplicate) directory
struct multi_parent_args_t {
    int bad_child_idx;
    struct dirent multi_parent_node_data;
};

// Delete the entry at lost_idx by shifting every other dirent
struct lost_inode_args_t {
    int lost_idx;
};

// Consistency error injection functions
int inject_bad_entry(FILE *img, void *inode_v, void *args_v);
int inject_bad_link_count(FILE *img, void *inode_v, void *args_v);
int inject_multi_parent(FILE *img, void *inode_v, void *args_v);
int inject_lost_inode(FILE *img, void *inode_v, void *args_v);

int disk_img_no_dotdot(char *existing_disk_image, int* directory_inode_list, int directory_inode_list_size, char *new_disk_image);
int disk_img_dangling_inode(char *existing_disk_image, int *inum_list, int inum_list_size, char *new_disk_image);
int disk_img_bad_block(char *existing_disk_image, int *inum_list, int inum_list_size,
     uint16_t *bad_block_list, char *new_disk_image);
int disk_img_duplicate_block(char *existing_disk_image, int *inum_list, int inum_list_size,
     int *inodes_to_duplicate, char *new_disk_image);
int disk_img_duplicate_block_same_inode(char *existing_disk_image, int *inum_list, int inum_list_size, 
    char *new_disk_image);
int disk_img_lost_block(char *existing_disk_image, int *inum_list, int inum_list_size, char *new_disk_image); 
     
#endif // MAKE_DISK_IMAGE_H