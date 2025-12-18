#include <criterion/criterion.h>
#include <criterion/logging.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <sys/types.h>

#include "ccheck.h"
#include "test_common.h"

#define TEST_SUITE file_suite

// ================= Helper Functions =================

/*
 * Helper to write a specific string to a file.
 * Useful for creating init files or populating stdin (ref_infile).
 */
static void write_to_file(const char* filepath, const char* content) {
    FILE *f = fopen(filepath, "w");
    cr_assert_not_null(f, "Could not open file %s for writing", filepath);
    fprintf(f, "%s", content);
    fclose(f);
}

/*
 * Helper to check if a file contains a specific substring.
 * Returns 1 if found, 0 if not found or file error.
 */
static int file_contains_string(const char* filepath, const char* search_str) {
    FILE *f = fopen(filepath, "r");
    if (!f) return 0;

    fseek(f, 0, SEEK_END); //grab the length to make a buffer
    long length = ftell(f);
    fseek(f, 0, SEEK_SET);

    char *buffer = malloc(length + 1);
    if (!buffer) { fclose(f); return 0; }

    fread(buffer, 1, length, f);
    buffer[length] = '\0';

    int found = (strstr(buffer, search_str) != NULL);

    free(buffer);
    fclose(f);
    return found;
}

// ================= Test Cases =================

//tests input by creating an input file with a set of moves and reading the stdout of ccheck to see if all of the moves have been processed
#define TEST_NAME test_input_flag
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_SHORT_TIMEOUT) {
    setup_test(QUOTE(TEST_NAME));

    // Redirect ref_infile to output dir
    FILE *f; size_t s;
    NEWSTREAM(f, s, ref_infile);
    fprintf(f, "%s/ref.in", test_output_dir);
    fclose(f);

    char init_file_path[256];
    snprintf(init_file_path, sizeof(init_file_path), "%s/init_game.txt", test_output_dir);
    // The exact sequence of 6 moves that results in the specific board state provided
    const char *game_moves =
        "1. white:B3-B4\n"
        "1. ... black:G9-G7\n"
        "2. white:A4-C4\n"
        "2. ... black:G7-F7\n"
        "3. white:B4-D4\n"
        "3. ... black:H8-F8-F6\n";

    write_to_file(init_file_path, game_moves);

    // Setup args: -d (ASCII Output) -i (Init File)
    char args[512];
    snprintf(args, sizeof(args), "-d -i %s", init_file_path);

    // Clear stdin
    write_to_file(ref_infile, "");

    // Run program
    run_using_system(PROGRAM_PATH, "", "", args, SHORT_LIMITS);

    // Assert: Verify the FINAL BOARD matches the expected ASCII art.
    // This string is constructed based on 'print.c' logic:
    // Indentation = Row Index spaces (I=8, A=0).
    const char *expected_board_state =
        "        I - - - - - B B B B\n"
        "       H - - - - - - B - B\n"
        "      G - - - - - - - B -\n"
        "     F - - - - - B B - B\n"
        "    E - - - - - - - - -\n"
        "   D W - - W - - - - -\n"
        "  C W W - W - - - - -\n"
        " B W W - - - - - - -\n"
        "A W W W - - - - - -\n"
        " 1 2 3 4 5 6 7 8 9\n";

    int matches = file_contains_string(test_outfile, expected_board_state);

    cr_assert(matches,
        "The final board state in stdout did not match the expected ASCII output.\n"
        "Expected to find:\n%s", expected_board_state);
}
#undef TEST_NAME


#define TEST_NAME test_output_flag
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_SHORT_TIMEOUT) {
    setup_test(QUOTE(TEST_NAME));

    // Redirect ref_infile to output dir to avoid write errors
    FILE *f; size_t s;
    NEWSTREAM(f, s, ref_infile);
    fprintf(f, "%s/ref.in", test_output_dir);
    fclose(f);

    // 1. Define the output transcript path.
    char out_transcript_path[256];
    snprintf(out_transcript_path, sizeof(out_transcript_path), "%s/transcript.out", test_output_dir);

    // 2. Setup args: -d (Interactive mode), -o (Transcript output)
    char args[512];
    snprintf(args, sizeof(args), "-d -o %s", out_transcript_path);

    // 3. Prepare STDIN (ref_infile) with valid moves.
    // CRITICAL: Interactive mode (-d) expects RAW coordinates (e.g., "A3-C3").
    // It does NOT support "white:" or "1." prefixes.
    // Jumps are entered as chain links (A-B-C).
    const char *interactive_input =
        "B3-B4\n"       // Move 1 White
        "G9-G7\n"       // Move 1 Black
        "A4-C4\n"       // Move 2 White
        "G7-F7\n"       // Move 2 Black
        "B4-D4\n"       // Move 3 White
        "H8-F8-F6\n";   // Move 3 Black (Double Jump)

    write_to_file(ref_infile, interactive_input);

    // 4. Run the program.
    run_using_system(PROGRAM_PATH, "", "", args, SHORT_LIMITS);

    // 5. Assert: Check the transcript file.

    // Check Move 1
    cr_assert(file_contains_string(out_transcript_path, "1. white:B3-B4"),
        "Transcript missing formatted Move 1 White");
    cr_assert(file_contains_string(out_transcript_path, "1. ... black:G9-G7"),
        "Transcript missing formatted Move 1 Black (with ellipses)");

    // Check Move 2
    cr_assert(file_contains_string(out_transcript_path, "2. white:A4-C4"),
        "Transcript missing formatted Move 2 White");
    cr_assert(file_contains_string(out_transcript_path, "2. ... black:G7-F7"),
        "Transcript missing formatted Move 2 Black");

    // Check Move 3 (Complex Jump)
    cr_assert(file_contains_string(out_transcript_path, "3. white:B4-D4"),
        "Transcript missing formatted Move 3 White");
    cr_assert(file_contains_string(out_transcript_path, "3. ... black:H8-F8-F6"),
        "Transcript missing formatted Move 3 Black (Double Jump)");
}
#undef TEST_NAME