#include <criterion/criterion.h>
#include <criterion/logging.h>
#include <signal.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

#include "ccheck.h"
#include "test_common.h"

#define TEST_SUITE tournament_suite

static void tournament_teardown();
static bool find_and_capture(int child_stdout, const char* prompt, int savefile);
static char* find_and_capture_move(int child_stdout, int savefile, const char* prompt);

static int child_pid = -1;
static int white_pid = -1;
static int black_pid = -1;

#define TEST_NAME tournament_one_turn
Test(TEST_SUITE, TEST_NAME, .fini=tournament_teardown, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    int child_stdin; int child_stdout;
    FILE* f; size_t s = 0; char* args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-b -d -a 2 -t"); fclose(f);
    child_pid = run_capture_stdio(PROGRAM_PATH, args, STANDARD_LIMITS, &child_stdin, &child_stdout);

    int save_out = open(test_outfile, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (save_out == -1) {
        cr_assert_fail("Failed to open test output file '%s' for writing.", test_outfile);
    }

    char* move = "A3-C3\n";
    write(child_stdin, move, strlen(move));

    bool move_received = find_and_capture(child_stdout, "@@@black", save_out);
    cr_assert(move_received, "Did not receive a response.");
}
#undef TEST_NAME

#define TEST_NAME tournament_stress_test
Test(TEST_SUITE, TEST_NAME, .fini=tournament_teardown, .timeout=TEST_TIMEOUT)
{
    setup_test(QUOTE(TEST_NAME));
    int white_stdin; int white_stdout;
    FILE* f; size_t s = 0; char* args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-w -d -a 1 -t"); fclose(f);
    white_pid = run_capture_stdio(PROGRAM_PATH, args, STANDARD_LIMITS, &white_stdin, &white_stdout);
    
    int black_stdin; int black_stdout;
    f = NULL; s = 0; args = NULL; NEWSTREAM(f, s, args);
    fprintf(f, "-b -d -a 1 -t"); fclose(f);
    black_pid = run_capture_stdio(PROGRAM_PATH, args, STANDARD_LIMITS, &black_stdin, &black_stdout);

    char white_outfile[256];
    snprintf(white_outfile, sizeof(white_outfile), "%s/tournament_white.out", test_output_dir);
    char black_outfile[256];
    snprintf(black_outfile, sizeof(black_outfile), "%s/tournament_black.out", test_output_dir);

    int white_out = open(white_outfile, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (white_out == -1) {
        cr_assert_fail("Failed to open test output file '%s' for writing.", white_outfile);
    }

    int black_out = open(black_outfile, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (black_out == -1) {
        cr_assert_fail("Failed to open test output file '%s' for writing.", black_outfile);
    }

    char* white_move;
    char* black_move;
    int num_turns = 5;
    for (int turn = 0; turn < num_turns; turn++) {
        // get white move
        fprintf(stderr, "[%s] Turn %d: Getting white move...\n", QUOTE(TEST_NAME), turn + 1);
        white_move = find_and_capture_move(white_stdout, white_out, "@@@white");
        cr_assert(white_move != NULL, "Did not receive a move from white.");
        // send white move to black
        fprintf(stderr, "[%s] Turn %d: Sending white move to black...\n", QUOTE(TEST_NAME), turn + 1);
        write(black_stdin, white_move, strlen(white_move));

        // get black move
        fprintf(stderr, "[%s] Turn %d: Getting black move...\n", QUOTE(TEST_NAME), turn + 1);
        black_move = find_and_capture_move(black_stdout, black_out, "@@@black");
        cr_assert(black_move != NULL, "Did not receive a move from black.");
        // send black move to white
        fprintf(stderr, "[%s] Turn %d: Sending black move to white...\n", QUOTE(TEST_NAME), turn + 1);
        write(white_stdin, black_move, strlen(black_move));
    }
}
#undef TEST_NAME

// ================= Helper Functions =================

static bool find_and_capture(int child_stdout, const char* prompt, int savefile) {
    char buf[BUF_SZ];
    ssize_t read_bytes = 0;
    char* acc = NULL;
    size_t acc_len = 0;
    bool found = false;

    while ((read_bytes = read(child_stdout, buf, BUF_SZ - 1)) > 0) {
        write(savefile, buf, read_bytes);
        char* new_acc = realloc(acc, acc_len + read_bytes + 1);
        if (new_acc == NULL) {
            free(acc);
            return false;
        }
        acc = new_acc;
        memcpy(acc + acc_len, buf, read_bytes);
        acc_len += read_bytes;
        acc[acc_len] = '\0';

        if (strstr(acc, prompt) != NULL) {
            found = true;
            break;
        }
    }
    free(acc);
    return found;
}

static char* find_and_capture_move(int child_stdout, int savefile, const char* prompt) {
    char buf[BUF_SZ];
    ssize_t read_bytes = 0;
    char* acc = NULL;
    size_t acc_len = 0;

    while ((read_bytes = read(child_stdout, buf, BUF_SZ - 1)) > 0) {
        write(savefile, buf, read_bytes);
        char* new_acc = realloc(acc, acc_len + read_bytes + 1);
        if (new_acc == NULL) {
            free(acc);
            return NULL;
        }
        acc = new_acc;
        memcpy(acc + acc_len, buf, read_bytes);
        acc_len += read_bytes;
        acc[acc_len] = '\0';

        char* at_pos = strstr(acc, prompt);
        if (at_pos != NULL) {
            char *move_start = strchr(at_pos, ':');
            if (move_start == NULL) {
                continue;
            }
            move_start++; // past ':'
            while (*move_start == ' ') move_start++;
            char *newline_pos = strchr(move_start, '\n');
            if (newline_pos != NULL) {
                size_t len = (size_t)(newline_pos - move_start) + 1; // include '\n'
                char *move = malloc(len + 1);
                if (move == NULL) { free(acc); return NULL; }
                memcpy(move, move_start, len);
                move[len] = '\0';
                free(acc);
                return move;
            }
        }
    }
    free(acc);
    return NULL;
}

static void tournament_teardown() {
    if (child_pid != -1) {
        int status;
        kill(child_pid, SIGKILL);
        waitpid(child_pid, &status, 0);
        child_pid = -1;
    }
    if (white_pid != -1) {
        kill(white_pid, SIGKILL);
        white_pid = -1;
    }
    if (black_pid != -1) {
        kill(black_pid, SIGKILL);
        black_pid = -1;
    }
}