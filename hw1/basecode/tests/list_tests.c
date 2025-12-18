#include <criterion/criterion.h>
#include <criterion/logging.h>

#include "test_common.h"
#include "make_disk_image.h"

#define TEST_SUITE list_suite

/**
 * List /usr/sys
 * @brief PROGRAM_PATH -f rsrc/unix-v5-boot.img -l /usr/sys -n
 */

#define TEST_NAME list_usr_sys
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f rsrc/unix-v5-boot.img -l /usr/sys -n"); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_SUCCESS, status);
    // outfile should contain listing of /usr/sys
    assert_files_match(ref_outfile, test_outfile, NULL);
    // errfile should be empty
    assert_files_match(ref_errfile, test_errfile, NULL);
}
#undef TEST_NAME

/**
 * List i-number 490 (/usr/sys/ken)
 * @brief PROGRAM_PATH -f rsrc/unix-v5-boot.img -l 490 -i
 */

#define TEST_NAME list_usr_sys_ken_inode
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f rsrc/unix-v5-boot.img -l 490 -i"); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_SUCCESS, status);
    // outfile should contain listing of /usr/sys/ken
    assert_files_match(ref_outfile, test_outfile, NULL);
    // errfile should be empty
    assert_files_match(ref_errfile, test_errfile, NULL);
}
#undef TEST_NAME

/**
 * List non-integer i-number
 * @brief PROGRAM_PATH -f rsrc/unix-v5-boot.img -l 45asd -i
 */

#define TEST_NAME list_non_int_inode
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f rsrc/unix-v5-boot.img -l /45asd -i"); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_FAILURE, status);
    // outfile should be empty
    assert_files_match(ref_outfile, test_outfile, NULL);
}
#undef TEST_NAME

/**
 * List non-existent pathname
 * @brief PROGRAM_PATH -f rsrc/unix-v5-boot.img -l /usr/local -n
 */

#define TEST_NAME list_non_exs_path
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f rsrc/unix-v5-boot.img -l /usr/local -n"); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_FAILURE, status);
    // outfile should be empty
    assert_files_match(ref_outfile, test_outfile, NULL);
}
#undef TEST_NAME

/**
 * List non-directory i-number
 * @brief PROGRAM_PATH -f rsrc/unix-v5-boot.img -l 456 -i
 */

#define TEST_NAME list_non_dir_inode
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f rsrc/unix-v5-boot.img -l 456 -i"); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_FAILURE, status);
    // outfile should be empty
    assert_files_match(ref_outfile, test_outfile, NULL);
}
#undef TEST_NAME


/**
 * List non-directory path
 * @brief PROGRAM_PATH -f rsrc/unix-v5-boot.img -l /usr/sys/ken/alloc.c -p
 */

 #define TEST_NAME list_non_dir_path
 Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
 {
     setup_test(QUOTE(TEST_NAME));
     FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
     fprintf(f, "-f rsrc/unix-v5-boot.img -l /usr/sys/ken/alloc.c -p"); fclose(f);
     int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
     assert_expected_status(EXIT_FAILURE, status);
     // outfile should be empty
     assert_files_match(ref_outfile, test_outfile, NULL);
 }
 #undef TEST_NAME

#undef TEST_SUITE
