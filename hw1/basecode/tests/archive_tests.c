#include <criterion/criterion.h>
#include <criterion/logging.h>

#include "test_common.h"
#include "make_disk_image.h"

#define TEST_SUITE archive_suite

#define TEST_NAME archive_oneDirectory
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f rsrc/unix-v5-boot.img -a"); fclose(f);

    REDIRECT_STDIN;

    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_SUCCESS, status);
    // outfile shouldn't be empty
    assert_file_non_empty(test_outfile);

    //create file for cpio output
    char *cpio_output_file = NULL;
    NEWSTREAM(f, s, cpio_output_file);
    fprintf(f, "%s/cpio_listing.txt", test_output_dir);
    fclose(f);

    //write the cpio command
    args = NULL;
    NEWSTREAM(f, s, args);
    fprintf(f, "cpio -tv < %s > %s 2>/dev/null", test_outfile, cpio_output_file);
    fclose(f);

    //run the cpio
    int cpio_status = system(args);
    cr_assert_eq(cpio_status, 0, "cpio failed for one directory");

    //ensure contents in cpio output match
    assert_files_match_strip_slashes(ref_outfile, cpio_output_file);

    // errfile should be empty
    assert_file_empty(test_errfile);
}
#undef TEST_NAME

#define TEST_NAME archive_oneFile
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f rsrc/unix-v5-boot.img -a"); fclose(f);

    REDIRECT_STDIN;

    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_SUCCESS, status);
    // outfile shouldn't be empty
    assert_file_non_empty(test_outfile);

    //create file for cpio output
    char *cpio_output_file = NULL;
    NEWSTREAM(f, s, cpio_output_file);
    fprintf(f, "%s/cpio_listing.txt", test_output_dir);
    fclose(f);

    //write the cpio command
    args = NULL;
    NEWSTREAM(f, s, args);
    fprintf(f, "cpio -tv < %s > %s 2>/dev/null", test_outfile, cpio_output_file);
    fclose(f);

    //run the cpio
    int cpio_status = system(args);
    cr_assert_eq(cpio_status, 0, "cpio failed for one file");

    //ensure contents in cpio output match
    assert_files_match_strip_slashes(ref_outfile, cpio_output_file);

    // errfile should be empty
    assert_file_empty(test_errfile);
}
#undef TEST_NAME

#define TEST_NAME archive_Bad
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f rsrc/unix-v5-boot.img -aa"); fclose(f);

    REDIRECT_STDIN;

    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_FAILURE, status);
    // outfile shouldn't be empty
    // assert_file_non_empty(test_outfile);

    // //create file for cpio output
    // char *cpio_output_file = NULL;
    // NEWSTREAM(f, s, cpio_output_file);
    // fprintf(f, "%s/cpio_listing.txt", test_output_dir);
    // fclose(f);

    // //write the cpio command
    // args = NULL;
    // NEWSTREAM(f, s, args);
    // fprintf(f, "cpio -tv < %s > %s 2>/dev/null", test_outfile, cpio_output_file);
    // fclose(f);

    // //run the cpio
    // int cpio_status = system(args);
    // cr_assert_eq(cpio_status, 0, "cpio failed for one file");

    // errfile should not be empty
    assert_file_non_empty(test_errfile);

    //outfile should be empty
    assert_file_empty(test_outfile);
}
#undef TEST_NAME

#define TEST_NAME archive_manyFolders
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f rsrc/unix-v5-boot.img -a"); fclose(f);

    REDIRECT_STDIN;

    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_SUCCESS, status);
    // outfile shouldn't be empty
    assert_file_non_empty(test_outfile);

    //create file for cpio output
    char *cpio_output_file = NULL;
    NEWSTREAM(f, s, cpio_output_file);
    fprintf(f, "%s/cpio_listing.txt", test_output_dir);
    fclose(f);

    //write the cpio command
    args = NULL;
    NEWSTREAM(f, s, args);
    fprintf(f, "cpio -tv < %s > %s 2>/dev/null", test_outfile, cpio_output_file);
    fclose(f);

    //run the cpio
    int cpio_status = system(args);
    cr_assert_eq(cpio_status, 0, "cpio failed for many Folders");

    // ensure contents in cpio output match after removing leading and trailing
    // slashes from pathnames
    assert_files_match_strip_slashes(ref_outfile, cpio_output_file);

    // errfile should be empty
    assert_file_empty(test_errfile);
}
#undef TEST_NAME

#define TEST_NAME archive_manyFiles
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-f rsrc/unix-v5-boot.img -a"); fclose(f);

    REDIRECT_STDIN;

    int status = run_using_system(PROGRAM_PATH, "", "", args, STANDARD_LIMITS);
    assert_expected_status(EXIT_SUCCESS, status);
    // outfile shouldn't be empty
    assert_file_non_empty(test_outfile);

    //create file for cpio output
    char *cpio_output_file = NULL;
    NEWSTREAM(f, s, cpio_output_file);
    fprintf(f, "%s/cpio_listing.txt", test_output_dir);
    fclose(f);

    //write the cpio command
    args = NULL;
    NEWSTREAM(f, s, args);
    fprintf(f, "cpio -tv < %s > %s 2>/dev/null", test_outfile, cpio_output_file);
    fclose(f);

    //run the cpio
    int cpio_status = system(args);
    cr_assert_eq(cpio_status, 0, "cpio failed for many Folders");

    //ensure contents in cpio output match
    assert_files_match_strip_slashes(ref_outfile, cpio_output_file);

    // errfile should be empty
    assert_file_empty(test_errfile);
}
#undef TEST_NAME

#undef TEST_SUITE
