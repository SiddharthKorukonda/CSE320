#include <criterion/criterion.h>
#include <criterion/logging.h>

#include "test_common.h"
#include "make_disk_image.h"

#define TEST_SUITE extract_suite

/**
 * Extract /etc/passwd (small file)
 * @brief PROGRAM_PATH -f rsrc/unix-v5-boot.img -x /etc/passwd -n
 */

#define TEST_NAME extract_etc_passwd
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f rsrc/unix-v5-boot.img -x /etc/passwd -n"); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_SUCCESS, status);
    // outfile should contain contents of /etc/passwd
    assert_files_match(ref_outfile, test_outfile, NULL);
    // errfile should be empty
    assert_files_match(ref_errfile, test_errfile, NULL);
}
#undef TEST_NAME

/**
 * Extract /usr/source/s2/sort.c (large file)
 * @brief PROGRAM_PATH -f rsrc/unix-v5-boot.img -x /usr/source/s2/sort.c -n
 */

#define TEST_NAME extract_usr_source_s2_sort
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f rsrc/unix-v5-boot.img -x /usr/source/s2/sort.c -n"); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_SUCCESS, status);
    // outfile should contain contents of /usr/source/s2/sort.c
    assert_files_match(ref_outfile, test_outfile, NULL);
    // errfile should be empty
    assert_files_match(ref_errfile, test_errfile, NULL);
}
#undef TEST_NAME

/**
 * Extract /usr/sys/ken/text.c
 * @brief PROGRAM_PATH -f rsrc/unix-v5-boot.img -x /usr/sys/ken/text.c -n
 */

#define TEST_NAME extract_usr_sys_ken_text
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f rsrc/unix-v5-boot.img -x /usr/sys/ken/text.c -n"); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_SUCCESS, status);
    // outfile should contain contents of /usr/sys/ken/text.c
    assert_files_match(ref_outfile, test_outfile, NULL);
    // errfile should be empty
    assert_files_match(ref_errfile, test_errfile, NULL);
}
#undef TEST_NAME

/**
 * Extract /usr/source/s1/ls.c (large file)
 * @brief PROGRAM_PATH -f rsrc/unix-v5-boot.img -x /usr/source/s1/ls.c -n
 */

#define TEST_NAME extract_usr_source_s1_ls
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f rsrc/unix-v5-boot.img -x /usr/source/s1/ls.c -n"); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_SUCCESS, status);
    // outfile should contain contents of /usr/source/s1/ls.c
    assert_files_match(ref_outfile, test_outfile, NULL);
    // errfile should be empty
    assert_files_match(ref_errfile, test_errfile, NULL);
}
#undef TEST_NAME

#undef TEST_SUITE
