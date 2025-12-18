#include <criterion/criterion.h>
#include <criterion/logging.h>

#include "test_common.h"
#include "make_disk_image.h"

#define TEST_SUITE resolve_suite

/**
 * Resolve /usr/sys/ken/ to i-number
 * @brief PROGRAM_PATH -f rsrc/unix-v5-boot.img -r /usr/sys/ken/ -n
 */

#define TEST_NAME resolve_usr_sys_ken
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f rsrc/unix-v5-boot.img -r /usr/sys/ken/"); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_SUCCESS, status);
    // outfile should contain i-number
    assert_files_match(ref_outfile, test_outfile, NULL);
    // errfile should be empty
    assert_files_match(ref_errfile, test_errfile, NULL);
}
#undef TEST_NAME

/**
 * Map i-number 465 to /usr/sys/dmr
 * @brief PROGRAM_PATH -f rsrc/unix-v5-boot.img -p 465
 */

#define TEST_NAME canonical_path_465
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f rsrc/unix-v5-boot.img -p 465"); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_SUCCESS, status);
    // outfile should contain pathname
    assert_files_match(ref_outfile, test_outfile, NULL);
    // errfile should be empty
    assert_file_empty(test_errfile);
}
#undef TEST_NAME

/**
 * Map an out-of-range (2000) i-number to a canonical path
 * @brief PROGRAM_PATH -f rsrc/unix-v5-boot.img -p 2000
 */

#define TEST_NAME canonical_path_out_of_range
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f rsrc/unix-v5-boot.img -p 2000"); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_FAILURE, status);
    // outfile should be empty
    assert_file_empty(test_outfile);
    // errfile should be non-empty
    assert_file_non_empty(test_errfile);
}
#undef TEST_NAME

/**
 * Resolve /fort/../fort/fx/fx1.s to i-number
 * @brief PROGRAM_PATH -f rsrc/unix2-v6-rk.img -r /fort/../fort/fx/fx1.s -n
 */

#define TEST_NAME resolve_non_canonical_1
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f rsrc/unix2-v6-rk.img -r /fort/../fort/fx/fx1.s"); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_SUCCESS, status);
    // outfile should contain i-number
    assert_files_match(ref_outfile, test_outfile, NULL);
    // errfile should be empty
    assert_file_empty(ref_errfile);
}
#undef TEST_NAME

/**
 * Resolve //fort/fx////fx1.s to i-number
 * @brief PROGRAM_PATH -f rsrc/unix2-v6-rk.img -r //fort/fx////fx1.s -n
 */

#define TEST_NAME resolve_non_canonical_2
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f rsrc/unix2-v6-rk.img -r //fort/fx////fx1.s"); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_SUCCESS, status);
    // outfile should contain i-number
    assert_files_match(ref_outfile, test_outfile, NULL);
    // errfile should be empty
    assert_file_empty(ref_errfile);
}
#undef TEST_NAME

/**
 * Resolve root to i-number
 * @brief PROGRAM_PATH -f rsrc/unix2-v6-rk.img -r /. -n
 */

#define TEST_NAME resolve_root
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f rsrc/unix2-v6-rk.img -r /."); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_SUCCESS, status);
    // outfile should contain i-number
    assert_files_match(ref_outfile, test_outfile, NULL);
    // errfile should be empty
    assert_file_empty(ref_errfile);
}
#undef TEST_NAME

/**
 * Resolve non-existent file (/usr/source/s1/db.s) to i-number
 * @brief PROGRAM_PATH -f rsrc/unix-v5-boot.img -r /usr/source/s1/db.s -n
 */

#define TEST_NAME resolve_non_existent_file
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f rsrc/unix-v5-boot.img -r /usr/source/s1/db.s"); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_FAILURE, status);
    // outfile should be empty
    assert_file_empty(ref_outfile);
    // errfile should be nonempty
    assert_file_non_empty(ref_errfile);
}
#undef TEST_NAME

/**
 * Resolve non-existent path (/usr/source/s/) to i-number
 * @brief PROGRAM_PATH -f rsrc/unix-v5-boot.img -r /usr/source/s/ -n
 */

#define TEST_NAME resolve_non_existent_path
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f rsrc/unix-v5-boot.img -r /usr/source/s/"); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_FAILURE, status);
    // outfile should be empty
    assert_file_empty(ref_outfile);
    // errfile should be nonempty
    assert_file_non_empty(ref_errfile);
}
#undef TEST_NAME

#undef TEST_SUITE
