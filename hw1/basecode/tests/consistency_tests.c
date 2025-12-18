#include <criterion/criterion.h>
#include <criterion/logging.h>

#include "test_common.h"
#include "make_disk_image.h"

#define IMG_CONSISTENCY_TMP "tests/temp/tmp.img"

#define IMG_CONSISTENCY_BAD_ENTRY "tests/temp/unix-v5-boot-cons0.img"
#define IMG_CONSISTENCY_BAD_ENTRY_BASE "rsrc/unix-v5-boot.img"

#define IMG_CONSISTENCY_BAD_LINK_COUNT "tests/temp/unix-v5-boot-cons1.img"
#define IMG_CONSISTENCY_BAD_LINK_COUNT_BASE "rsrc/unix-v5-boot.img"

#define IMG_CONSISTENCY_MULTI_PARENT "tests/temp/unix-v5-boot-cons2.img"
#define IMG_CONSISTENCY_MULTI_PARENT_BASE "rsrc/unix-v5-boot.img"

#define IMG_CONSISTENCY_LOST_INODE "tests/temp/unix-v5-boot-cons3.img"
#define IMG_CONSISTENCY_LOST_INODE_BASE "rsrc/unix-v5-boot.img"

#define IMG_CONSISTENCY_MIXED_ERRORS "tests/temp/unix-v5-boot-cons4.img"
#define IMG_CONSISTENCY_MIXED_ERRORS_BASE "rsrc/unix-v5-boot.img"

int create_image_all();
void destroy_image_all();
char* get_disk_image_name_for_test(char *test_name);
int create_image_bad_entry(char* img_name, char* base);
int create_image_bad_link_count(char* img_name, char* base);
int create_image_multi_parent(char* img_name, char* base);
int create_image_lost_inode(char* img_name, char* base);
int create_image_mixed_errors(char* img_name, char* base);
int create_image_no_dotdot();
int create_image_dangling_inode();
int create_image_bad_block_small_files();
int create_image_bad_block_large_files();
int create_image_duplicate_block_different_inode_small_files(); 
int create_image_duplicate_block_different_inode_large_files();
int create_image_duplicate_block_same_file();
int create_image_lost_block();
int create_image_bad_free_blocks();

#define TEST_SUITE consistency_suite

ReportHook(PRE_ALL)(struct criterion_test_set *set) {
    (void)set;
    fprintf(stderr, "start global init PRE_ALL pid=%d\n", getpid());
    create_image_all();
    fprintf(stderr, "finish global init PRE_ALL pid=%d\n", getpid());
}

ReportHook(POST_ALL)(struct criterion_global_stats *set) {
    (void)set;
    fprintf(stderr, "start global teardown POST_ALL pid=%d\n", getpid());
    destroy_image_all();
    fprintf(stderr, "finish global teardown POST_ALL pid=%d\n", getpid());
}

/**
 * Consistency check disk with no known errors
 * @brief PROGRAM_PATH -f rsrc/unix-v5-boot.img -c
 */

#define TEST_NAME consistency_no_errors
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f rsrc/unix-v5-boot.img -c"); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_SUCCESS, status);
    // outfile should be empty
    assert_file_empty(test_outfile);
    // errfile should be empty
    assert_file_empty(test_errfile);
}
#undef TEST_NAME

/**
 * Consistency check disk with bad entry at inode 64 (/etc) index 5
 * @brief PROGRAM_PATH -f ${IMG_CONSISTENCY_BAD_ENTRY} -c
 */

#define TEST_NAME consistency_bad_entry
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f " IMG_CONSISTENCY_BAD_ENTRY " -c"); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_FAILURE, status);
    assert_files_match_sorted(ref_outfile, test_outfile, "BAD-ENTRY.*");
    assert_file_empty(test_errfile);
}
#undef TEST_NAME

/**
 * Consistency check disk with bad link count at inode 455 (/usr/sys)
 * @brief PROGRAM_PATH -f ${IMG_CONSISTENCY_BAD_LINK_COUNT} -c
 */

#define TEST_NAME consistency_bad_link_count
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f " IMG_CONSISTENCY_BAD_LINK_COUNT " -c"); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_FAILURE, status);
    assert_files_match_sorted(ref_outfile, test_outfile, "BAD-LINK-COUNT.*");
    assert_file_empty(test_errfile);
}
#undef TEST_NAME

/**
 * Consistency check disk with a multi-parent node 91 (/tmp)
 * @brief PROGRAM_PATH -f ${IMG_CONSISTENCY_MULTI_PARENT} -c
 */

#define TEST_NAME consistency_multi_parent
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f " IMG_CONSISTENCY_MULTI_PARENT " -c"); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_FAILURE, status);
    assert_files_match_sorted(ref_outfile, test_outfile, "MULTI-PARENT.*");
    assert_file_empty(test_errfile);
}
#undef TEST_NAME

/**
 * Consistency check disk with a lost-inode 461 (/usr/sys/conf/mch.s)
 * @brief PROGRAM_PATH -f ${IMG_CONSISTENCY_LOST_INODE} -c
 */

#define TEST_NAME consistency_lost_inode
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f " IMG_CONSISTENCY_LOST_INODE " -c"); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_FAILURE, status);
    assert_files_match_sorted(ref_outfile, test_outfile, "LOST-INODE.*");
    assert_file_empty(test_errfile);
}

#undef TEST_NAME
#define TEST_NAME consistency_no_dotdot
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT) {
    setup_test(QUOTE(TEST_NAME));
    char *test_name = QUOTE(TEST_NAME);
    char *disk_image_name = get_disk_image_name_for_test(test_name);

    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f %s -c", disk_image_name); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_FAILURE, status);
    assert_files_match_sorted(ref_outfile, test_outfile, "BAD-DOTS.*");
    free(disk_image_name);
}

#undef TEST_NAME

#define TEST_NAME consistency_dangling_inode
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT) {
    setup_test(QUOTE(TEST_NAME));
    char *test_name = QUOTE(TEST_NAME);
    char *disk_image_name = get_disk_image_name_for_test(test_name);
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f %s -c", disk_image_name); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_FAILURE, status);
    assert_files_match_sorted(ref_outfile, test_outfile, "DANGLING.*");
    free(disk_image_name);
}
#undef TEST_NAME

#define TEST_NAME consistency_bad_block_small_files
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT) {
    setup_test(QUOTE(TEST_NAME));
    char *test_name = QUOTE(TEST_NAME);
    char *disk_image_name = get_disk_image_name_for_test(test_name);
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f %s -c", disk_image_name); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_FAILURE, status);
    assert_files_match_sorted(ref_outfile, test_outfile, "BAD-BLOCK.*");
    free(disk_image_name);
}
#undef TEST_NAME

#define TEST_NAME consistency_bad_block_large_files
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT) {
    setup_test(QUOTE(TEST_NAME));
    char *test_name = QUOTE(TEST_NAME);
    char *disk_image_name = get_disk_image_name_for_test(test_name);
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f %s -c", disk_image_name); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_FAILURE, status);
    assert_files_match_sorted(ref_outfile, test_outfile, "BAD-BLOCK.*");
    free(disk_image_name);
}
#undef TEST_NAME

#define TEST_NAME consistency_duplicate_block_different_inodes_small_files
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT) {
    setup_test(QUOTE(TEST_NAME));
    char *test_name = QUOTE(TEST_NAME);
    char *disk_image_name = get_disk_image_name_for_test(test_name);
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f %s -c", disk_image_name); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_FAILURE, status);
    assert_files_match_sorted(ref_outfile, test_outfile, "DUPLICATE.*");
    free(disk_image_name);
}
#undef TEST_NAME

#define TEST_NAME consistency_duplicate_block_different_inodes_large_files
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT) {
    setup_test(QUOTE(TEST_NAME));
    char *test_name = QUOTE(TEST_NAME);
    char *disk_image_name = get_disk_image_name_for_test(test_name);
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f %s -c", disk_image_name); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_FAILURE, status);
    assert_files_match_sorted(ref_outfile, test_outfile, "DUPLICATE.*");
    free(disk_image_name);
}
#undef TEST_NAME

#define TEST_NAME consistency_duplicate_block_same_file
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT) {
    setup_test(QUOTE(TEST_NAME));
    char *test_name = QUOTE(TEST_NAME);
    char *disk_image_name = get_disk_image_name_for_test(test_name);
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f %s -c", disk_image_name); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_FAILURE, status);
    assert_files_match_sorted(ref_outfile, test_outfile, "DUPLICATE.*");
    free(disk_image_name);
}
#undef TEST_NAME

#define TEST_NAME consistency_lost_block
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT) {
    setup_test(QUOTE(TEST_NAME));
    char *test_name = QUOTE(TEST_NAME);
    char *disk_image_name = get_disk_image_name_for_test(test_name);
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f %s -c", disk_image_name); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_FAILURE, status);
    assert_files_match_sorted(ref_outfile, test_outfile, "LOST-BLOCK.*");
    free(disk_image_name);
}
#undef TEST_NAME

#define TEST_NAME consistency_bad_free_blocks
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT) {
    setup_test(QUOTE(TEST_NAME));
    char *test_name = QUOTE(TEST_NAME);
    char *disk_image_name = get_disk_image_name_for_test(test_name);
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f %s -c", disk_image_name); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_FAILURE, status);
    assert_files_match_sorted(ref_outfile, test_outfile, "BAD-FREE.*");
    free(disk_image_name);
}
#undef TEST_NAME

/**
 * Consistency check disk with the following errors: bad entry, bad link count, multi parent, and list inode
 * @brief PROGRAM_PATH -f ${IMG_CONSISTENCY_MIXED_ERRORS} -c
 */

#define TEST_NAME consistency_mixed_errors
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f " IMG_CONSISTENCY_MIXED_ERRORS " -c"); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_FAILURE, status);
    assert_files_match_sorted(ref_outfile, test_outfile, "(BAD-ENTRY.*|BAD-LINK-COUNT.*|MULTI-PARENT.*|LOST-INODE.*)");
    assert_file_empty(test_errfile);
}
#undef TEST_NAME

#undef TEST_SUITE

/*
 * Create all disk images necessary for consistency check tests
 */
int create_image_all() {
    system("mkdir -p tests/temp");
    int res;

    res = create_image_bad_entry(IMG_CONSISTENCY_BAD_ENTRY, IMG_CONSISTENCY_BAD_ENTRY_BASE);
    if (res != 0) {
        fprintf(stderr, "Could not create consistency bad entry with error code %d\n", res);
        return res;
    }

    res = create_image_bad_link_count(IMG_CONSISTENCY_BAD_LINK_COUNT, IMG_CONSISTENCY_BAD_LINK_COUNT_BASE);
    if (res != 0) {
        fprintf(stderr, "Could not create consistency image bad link count with error code %d\n", res);
        return res;
    }

    res = create_image_multi_parent(IMG_CONSISTENCY_MULTI_PARENT, IMG_CONSISTENCY_MULTI_PARENT_BASE);
    if (res != 0) {
        fprintf(stderr, "Could not create consistency image multi parent with error code %d\n", res);
        return res;
    }

    res = create_image_lost_inode(IMG_CONSISTENCY_LOST_INODE, IMG_CONSISTENCY_LOST_INODE_BASE);
    if (res != 0) {
        fprintf(stderr, "Could not create consistency image lost inode with error code %d\n", res);
        return res;
    }

    res = create_image_mixed_errors(IMG_CONSISTENCY_MIXED_ERRORS, IMG_CONSISTENCY_MIXED_ERRORS_BASE);
    if (res != 0) {
        fprintf(stderr, "Could not create consistency image mixed errors with error code %d\n", res);
        return res;
    }

    res = create_image_no_dotdot();
    if (res != 0) {
        fprintf(stderr, "Could not create consistency image no dotdot with error code %d\n", res);
        return res;
    }

    res = create_image_dangling_inode();
    if (res != 0) {
        fprintf(stderr, "Could not create consistency image dangling inode with error code %d\n", res);
        return res;
    }

    res = create_image_bad_block_small_files();
    if (res != 0) {
        fprintf(stderr, "Could not create consistency image bad block small files with error code %d\n", res);
        return res;
    }

    res = create_image_bad_block_large_files();
    if (res != 0) {
        fprintf(stderr, "Could not create consistency image bad block large files with error code %d\n", res);
        return res;
    }

    res = create_image_duplicate_block_different_inode_small_files();
    if (res != 0) {
        fprintf(stderr, "Could not create consistency image duplicate block different inodes with error code %d\n", res);
        return res;
    }

    res = create_image_duplicate_block_different_inode_large_files();
    if (res != 0) {
        fprintf(stderr, "Could not create consistency image duplicate block different inodes with error code %d\n", res);
        return res;
    }

    res = create_image_duplicate_block_same_file();
    if (res != 0) {
        fprintf(stderr, "Could not create consistency image duplicate block same inode with error code %d\n", res);
        return res;
    }

    res = create_image_lost_block();
    if (res != 0) {
        fprintf(stderr, "Could not create consistency image lost block with error code %d\n", res);
        return res;
    }

    res = create_image_bad_free_blocks();
    if (res != 0) {
        fprintf(stderr, "Could not create consistency image bad free blocks with error code %d\n", res);
        return res;
    }

    return 0;
}

/*
 * Destroy all disk images used in tests
 */
void destroy_image_all() {
    system("rm -r tests/temp");
}

char* get_disk_image_name_for_test(char* test_name) {
    // All tests in this file start with "consistency_"
    test_name += strlen("consistency_");
    char *disk_image = malloc(strlen("tests/temp/unix2-v6-rk-") + strlen(test_name) + strlen(".img") + 1);
    sprintf(disk_image, "tests/temp/unix2-v6-rk-%s.img", test_name);
    return disk_image;
}

/*
 * Create an image that has the following errors:
 * - BAD-ENTRY 64 (/etc) 5 
 */
int create_image_bad_entry(char* img_name, char* base) {
    struct bad_entry_args_t args;
    args.bad_idx = 5;
    args.bad_val = 9999;

    int inodes_to_inject[] = {64};
    return create_broken_disk_image_inodes(base, inodes_to_inject, sizeof(inodes_to_inject) / sizeof(int), 
            inject_bad_entry, &args, img_name);
}


/*
 * Create an image that has the following errors:
 * - BAD-LINK-COUNT 455
 */
int create_image_bad_link_count(char* img_name, char* base) {
    struct bad_link_count_args_t args;
    args.bad_nlink_val = 1;

    int inodes_to_inject[] = {455};
    return create_broken_disk_image_inodes(base, inodes_to_inject, sizeof(inodes_to_inject) / sizeof(int), 
            inject_bad_link_count, &args, img_name);
}

/*
 * Create an image that has the following errors:
 * - MULTI-PARENT 91 
 * This is achieved by replacing the 10th child of 77 (/lib) with a directory entry of 91 (/tmp)
 */
int create_image_multi_parent(char* img_name, char* base) {
    struct multi_parent_args_t args;
    args.bad_child_idx = 10;
    args.multi_parent_node_data.inum = 91;
    strcpy(args.multi_parent_node_data.name, "tmp");

    int inodes_to_inject[] = {77};
    return create_broken_disk_image_inodes(base, inodes_to_inject, sizeof(inodes_to_inject) / sizeof(int), 
            inject_multi_parent, &args, img_name);
}

/*
 * Create an image that has the following errors:
 * - LOST-INODE 461
 * This is achieved by replacing the 4th child 461 (/usr/sys/conf/mch.s) of 458 (/usr/sys/conf)
 */
int create_image_lost_inode(char* img_name, char* base) {
    struct lost_inode_args_t args;
    args.lost_idx = 4;

    int inodes_to_inject[] = {458};
    return create_broken_disk_image_inodes(base, inodes_to_inject, sizeof(inodes_to_inject) / sizeof(int), 
            inject_lost_inode, &args, img_name);
}

/*
 * Create an image that has the following errors:
 * - BAD-ENTRY 64 (/etc) 5 
 * - BAD-LINK-COUNT 455
 * - MULTI-PARENT 91 
 * - LOST-INODE 461
 */
int create_image_mixed_errors(char* img_name, char* base) {
    int res = 0;
    res |= create_image_bad_entry(IMG_CONSISTENCY_TMP, base);
    res |= create_image_bad_link_count(img_name, IMG_CONSISTENCY_TMP);
    res |= create_image_multi_parent(IMG_CONSISTENCY_TMP, img_name);
    res |= create_image_lost_inode(img_name, IMG_CONSISTENCY_TMP);
    return res;
}

/**
 * Create an image removing the '..' entries from 
 * inode 66 - /fort/f1/
 * inode 3 - /as/
 * inode 572 - /tmg/tmgb/
 */
int create_image_no_dotdot() {
    char *new_disk_image = "tests/temp/unix2-v6-rk-no_dotdot.img";
    char *existing_disk_image = "rsrc/unix2-v6-rk.img";
    int directory_inodes_to_inject[] = {66, 3, 572};
    return disk_img_no_dotdot(existing_disk_image, directory_inodes_to_inject, 
        sizeof(directory_inodes_to_inject) / sizeof(int), new_disk_image);
}

/**
 * Create an image with a dangling inode ie, a reachable inode that is not allocated
 * 13 - /as/as21.s
 * 282 - /rat/r1.c
 * 287 - /s1/ar.s
 * 483 - /s4/run/ 
 */
int create_image_dangling_inode() {
    char *new_disk_image = "tests/temp/unix2-v6-rk-dangling_inode.img";
    char *existing_disk_image = "rsrc/unix2-v6-rk.img";
    int inode_list[] = {13, 282, 287, 483};
    return disk_img_dangling_inode(existing_disk_image, inode_list, 
        sizeof(inode_list) / sizeof(int), new_disk_image);
}

/**
 * Create an image with a bad block in a regular file or directory
 * 31 - /c/c0t.s
 * 301 - /s1/cmp.c
 * 78 - /fort/f2/f24.s
 */
int create_image_bad_block_small_files() {
    char *new_disk_image = "tests/temp/unix2-v6-rk-bad_block_small_files.img";
    char *existing_disk_image = "rsrc/unix2-v6-rk.img";
    int inode_list[] = {31, 301, 78}; // Small files
    uint16_t bad_block_list[] = {9999, 1, 50};
    return disk_img_bad_block(existing_disk_image, inode_list, 
        sizeof(inode_list) / sizeof(int), bad_block_list, new_disk_image);
}

/**
 * Create an image with a bad block in a large file
 * 38 - /c/c20.c
 * 57 - /cref/src/dr.c
 * 294 - /s1/cc.c
 */
int create_image_bad_block_large_files() {
    char *new_disk_image = "tests/temp/unix2-v6-rk-bad_block_large_files.img";
    char *existing_disk_image = "rsrc/unix2-v6-rk.img";
    int inode_list[] = {38, 57, 294}; // Large files
    uint16_t bad_block_list[] = {9999, 1, 50};
    return disk_img_bad_block(existing_disk_image, inode_list, 
        sizeof(inode_list) / sizeof(int), bad_block_list, new_disk_image);
}

int create_image_duplicate_block_different_inode_small_files() {
    char *new_disk_image = "tests/temp/unix2-v6-rk-duplicate_block_different_inodes_small_files.img";
    char *existing_disk_image = "rsrc/unix2-v6-rk.img";
    int inode_list[] = {31, 78, 304}; // Small files
    int inodes_to_duplicate[] = {330, 347, 351}; 

    return disk_img_duplicate_block(existing_disk_image, inode_list,
        sizeof(inode_list) / sizeof(int), inodes_to_duplicate, new_disk_image);
}

int create_image_duplicate_block_different_inode_large_files() {
    char *new_disk_image = "tests/temp/unix2-v6-rk-duplicate_block_different_inodes_large_files.img";
    char *existing_disk_image = "rsrc/unix2-v6-rk.img";
    int inode_list[] = {38, 57, 294}; // Large files
    int inodes_to_duplicate[] = {330, 347, 351}; 

    return disk_img_duplicate_block(existing_disk_image, inode_list,
        sizeof(inode_list) / sizeof(int), inodes_to_duplicate, new_disk_image);
}

int create_image_duplicate_block_same_file() {
    char *new_disk_image = "tests/temp/unix2-v6-rk-duplicate_block_same_file.img";
    char *existing_disk_image = "rsrc/unix2-v6-rk.img";
    int inode_list[] = {38, 57, 294, 31, 78, 304}; // Large and small files

    return disk_img_duplicate_block_same_inode(existing_disk_image, inode_list,
        sizeof(inode_list) / sizeof(int), new_disk_image);
}

int create_image_lost_block() {
    char *new_disk_image = "tests/temp/unix2-v6-rk-lost_block.img";
    char *existing_disk_image = "rsrc/unix2-v6-rk.img";
    int inode_list[] = {38, 57, 294, 31, 78, 304}; // Large and small files

    return disk_img_lost_block(existing_disk_image, inode_list,
        sizeof(inode_list) / sizeof(int), new_disk_image);
}

int create_image_bad_free_blocks() {
    char *new_disk_image = "tests/temp/unix2-v6-rk-bad_free_blocks.img";
    char *existing_disk_image = "rsrc/unix2-v6-rk.img";
    int inode_list[] = {38, 57, 294, 31, 78, 304}; // Large and small files
    uint16_t free_block_list[] =  {3566, 3458, 3376, 3297, 3237, 3174};
    return disk_img_bad_block(existing_disk_image, inode_list,
        sizeof(inode_list) / sizeof(int), free_block_list, new_disk_image);
}