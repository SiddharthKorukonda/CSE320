#include <criterion/criterion.h>
#include <criterion/logging.h>

#include "test_common.h"
#include "make_disk_image.h"

#define TEST_SUITE args_suite

/**
 * empty_args
 * @brief PROGRAM_PATH
 */

#define TEST_NAME empty_args
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "%s", ""); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    // Error: Disk file must be specified with -f
    assert_expected_status(EXIT_FAILURE, status);
    // outfile must be empty
    assert_files_match(ref_outfile, test_outfile, NULL);
    // Contents of errfile are unspecified.
}
#undef TEST_NAME

/**
 * help_only
 * @brief PROGRAM_PATH -h
 */

#define TEST_NAME help_only
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-h"); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_SUCCESS, status);
    // outfile must be empty
    assert_files_match(ref_outfile, test_outfile, NULL);
    // errfile to contain Usage message in unspecified format
}
#undef TEST_NAME

/**
 * args_extract_no_i_or_n
 * @brief PROGRAM_PATH -f rsrc/unix-v5-boot.img -x
 */
#define TEST_NAME args_extract_no_i_or_n
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f rsrc/unix-v5-boot.img -x"); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_FAILURE, status);
    // outfile must be empty
    assert_files_match(ref_outfile, test_outfile, NULL);
    // errfile to contain some error message in unspecified format
    assert_file_non_empty(test_errfile);
}
#undef TEST_NAME

/**
 * args_list_both_i_and_n
 * @brief PROGRAM_PATH -f rsrc/unix-v5-boot.img -l -i 72 -n /etc/passwd 
 * @note 72 = i number of /etc/passwd. Just to be sure that all other arguments are valid
 */
#define TEST_NAME args_list_both_i_and_n
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f rsrc/unix-v5-boot.img -l -i 72 -n /etc/passwd"); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_FAILURE, status);
    // outfile must be empty
    assert_files_match(ref_outfile, test_outfile, NULL);
    // errfile to contain some error message in unspecified format
    assert_file_non_empty(test_errfile);
}
#undef TEST_NAME

/**
 * args_no_file_name
 * @brief PROGRAM_PATH -f
 */
#define TEST_NAME args_no_file_name
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f"); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_FAILURE, status);
    // outfile must be empty
    assert_files_match(ref_outfile, test_outfile, NULL);
    // errfile to contain some error message in unspecified format
    assert_file_non_empty(test_errfile);
}
#undef TEST_NAME

/**
 * args_multiple_options
 * @brief PROGRAM_PATH -f rsrc/unix-v5-boot.img -r /etc/passwd -p 72
 * @note 72 = i number of etc/passwd. Just to be sure that all other arguments are valid
 */
#define TEST_NAME args_multiple_options
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f rsrc/unix-v5-boot.img -r /etc/passwd -p 72 "); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_FAILURE, status);
    // outfile must be empty
    assert_files_match(ref_outfile, test_outfile, NULL);
    // errfile to contain some error message in unspecified format
    assert_file_non_empty(test_errfile);
}
#undef TEST_NAME

/**
 * args_invalid_file
 * @brief PROGRAM_PATH -f invalid/file -r file
 */
#define TEST_NAME args_invalid_file
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f invalid/file -r file"); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_FAILURE, status);
    // outfile must be empty
    assert_files_match(ref_outfile, test_outfile, NULL);
    // errfile to contain some error message about being unable to open file
    assert_file_non_empty(test_errfile);
}
#undef TEST_NAME

/**
 * args_list_multiple_paths
 * @brief PROGRAM_PATH -f rsrc/unix-v5-boot.img -l -n /etc/ /usr/
 */
#define TEST_NAME args_list_multiple_paths
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f rsrc/unix-v5-boot.img -l -n /etc/ /usr/"); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_FAILURE, status);
    // outfile must be empty
    assert_files_match(ref_outfile, test_outfile, NULL);
    // errfile to contain some error message about being unable to open file
    assert_file_non_empty(test_errfile);
}
#undef TEST_NAME

/**
 * args_list_multiple_inums
 * @brief PROGRAM_PATH -f rsrc/unix-v5-boot.img -l -i 64 92
 */
#define TEST_NAME args_list_multiple_inums
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f rsrc/unix-v5-boot.img -l -i 64 92"); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_FAILURE, status);
    // outfile must be empty
    assert_files_match(ref_outfile, test_outfile, NULL);
    // errfile to contain some error message about being unable to open file
    assert_file_non_empty(test_errfile);
}
#undef TEST_NAME

/**
 * args_extract_multiple_paths
 * @brief PROGRAM_PATH -f rsrc/unix-v5-boot.img -x -n /etc/passwd /etc/passwd
 */
#define TEST_NAME args_extract_multiple_paths
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f rsrc/unix-v5-boot.img -x -n /etc/passwd /etc/passwd"); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_FAILURE, status);
    // outfile must be empty
    assert_files_match(ref_outfile, test_outfile, NULL);
    // errfile to contain some error message about being unable to open file
    assert_file_non_empty(test_errfile);
}
#undef TEST_NAME


/**
 * args_extract_multiple_inums
 * @brief PROGRAM_PATH -f rsrc/unix-v5-boot.img -x -i 64 92
 */
#define TEST_NAME args_extract_multiple_inums
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f rsrc/unix-v5-boot.img -x -i 64 92"); fclose(f);
    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_FAILURE, status);
    // outfile must be empty
    assert_files_match(ref_outfile, test_outfile, NULL);
    // errfile to contain some error message about being unable to open file
    assert_file_non_empty(test_errfile);
}
#undef TEST_NAME


#undef TEST_SUITE
