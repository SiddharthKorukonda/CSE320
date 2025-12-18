#include <criterion/criterion.h>
#include <criterion/logging.h>

#include "test_common.h"
#include "make_disk_image.h"

#define TEST_SUITE path_suite

/**
 * I-num 62 to path /etc/
 * @brief PROGRAM_PATH -f rsrc/unix-v5-boot.img -p 64
 */

#define TEST_NAME path_valid_node
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f rsrc/unix-v5-boot.img -p 64"); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_SUCCESS, status);
    // outfile should contain pathname, /etc/
    assert_files_match(ref_outfile, test_outfile, NULL);
    // errfile should be empty
    assert_files_match(ref_errfile, test_errfile, NULL);
}
#undef TEST_NAME

/**
 * Resolve i-num 196 to /usr/source/s1/
 * @brief PROGRAM_PATH -f rsrc/unix-v5-boot.img -p 196
 */
#define TEST_NAME path_valid_node_2
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f rsrc/unix-v5-boot.img -p 196"); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_SUCCESS, status);
    // outfile should contain pathname, /usr/source/s1/
    assert_files_match(ref_outfile, test_outfile, NULL);
    // errfile should be empty
    assert_files_match(ref_errfile, test_errfile, NULL);
}
#undef TEST_NAME

/**
 * I-num 0 out of range, throw error
 * @brief PROGRAM_PATH -f rsrc/unix-v5-boot.img -p 0
 */
#define TEST_NAME path_node_out_of_range
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f rsrc/unix-v5-boot.img -p 0"); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_FAILURE, status);
    // outfile should be empty
    assert_files_match(ref_outfile, test_outfile, NULL);
    // errfile should contain some message
    assert_file_non_empty(test_errfile);
}
#undef TEST_NAME

/**
 * Pathname of i-node 72, which is not a directory, but file /etc/passwd
 * @brief PROGRAM_PATH -f rsrc/unix-v5-boot.img -p 72
 */
#define TEST_NAME path_not_directory
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f rsrc/unix-v5-boot.img -p 72"); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_FAILURE, status);
    // outfile should be empty
    assert_files_match(ref_outfile, test_outfile, NULL);
    // errfile should contain some message
    assert_file_non_empty(test_errfile);
}
#undef TEST_NAME


#undef TEST_SUITE