#include <criterion/criterion.h>
#include <criterion/logging.h>
#include <sys/wait.h>
#include <signal.h>

#include "ccheck.h"
#include "test_common.h"
#include "mock_common.h"

#define TEST_SUITE display_suite

static int child_pid = -1;

static void display_teardown();

ReportHook(PRE_SUITE)(struct criterion_suite_set *test_set) {
    const char* suite_name = test_set->suite.name;
    if (strcmp(suite_name, QUOTE(TEST_SUITE)) == 0) {
        copy_mock_display();
    }
}

ReportHook(POST_SUITE)(struct criterion_suite_stats *suite_stats) {
    const char* suite_name = suite_stats->suite->name;
    if (strcmp(suite_name, QUOTE(TEST_SUITE)) == 0) {
        restore_original_display();
    }
}

#define TEST_NAME display_dont_ack_start
Test(TEST_SUITE, TEST_NAME, .fini=display_teardown, .timeout=TEST_SHORT_TIMEOUT)
{
    setup_mock_pipes(QUOTE(TEST_NAME));
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args); 
    fprintf(f, "-b -a 1"); fclose(f);
    child_pid = fork();

    if (child_pid == 0) {
        run_using_system(PROGRAM_PATH, "", "", args, SHORT_LIMITS);
        exit(0);
    }
    open_mock_pipes();

    char buf[BUF_SZ];
    ssize_t n = read(mock_from_proxy_fd, buf, sizeof(buf));
    cr_assert(n <= 0, "Display process received data before acknowledging: '%s'", buf);
}
#undef TEST_NAME

#define TEST_NAME display_dont_ack_move
Test(TEST_SUITE, TEST_NAME, .fini=display_teardown, .timeout=TEST_SHORT_TIMEOUT)
{
    setup_mock_pipes(QUOTE(TEST_NAME));
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args); 
    fprintf(f, "-w -a 1"); fclose(f);
    child_pid = fork();

    if (child_pid == 0) {
        run_using_system(PROGRAM_PATH, "", "", args, SHORT_LIMITS);
        exit(0);
    }
    open_mock_pipes();

    write(mock_to_proxy_fd, "ACK\n", 4);
    char buf[BUF_SZ] = {0};
    ssize_t n = read(mock_from_proxy_fd, buf, sizeof(buf));
    cr_assert(n > 0 && buf[0] == '>', "Main process did not send a move after display acknowledge");
    n = read(mock_from_proxy_fd, buf, sizeof(buf));
    cr_assert(n <= 0, "Display process received data before acknowledging the move: '%s'", buf);
}
#undef TEST_NAME

#define TEST_NAME display_expect_move
Test(TEST_SUITE, TEST_NAME, .fini=display_teardown, .timeout=TEST_SHORT_TIMEOUT)
{
    setup_mock_pipes(QUOTE(TEST_NAME));
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args); 
    fprintf(f, "-b -a 2"); fclose(f);
    child_pid = fork();

    if (child_pid == 0) {
        run_using_system(PROGRAM_PATH, "", "", args, SHORT_LIMITS);
        exit(0);
    }
    open_mock_pipes();

    write(mock_to_proxy_fd, "ACK\n", 4);
    char buf[BUF_SZ] = {0};
    ssize_t n = read(mock_from_proxy_fd, buf, sizeof(buf));
    cr_assert(n > 0 && buf[0] == '<', "Main process did not request a move after display acknowledge.");
}
#undef TEST_NAME

#define TEST_NAME display_stress_test
Test(TEST_SUITE, TEST_NAME, .fini=display_teardown, .timeout=TEST_SHORT_TIMEOUT)
{
    setup_mock_pipes(QUOTE(TEST_NAME));
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args); fclose(f);
    child_pid = fork();

    if (child_pid == 0) {
        run_using_system(PROGRAM_PATH, "", "", args, SHORT_LIMITS);
        exit(0);
    }
    open_mock_pipes();

    write(mock_to_proxy_fd, "ACK\n", 4);

    // Send a bunch of moves and see if main can keep up with the display
    const char* move_order[] = {
        ">white:A3-C3\n",
        ">white:C3-A3\n"
    };

    const char* black_moves[] = {
        ">black:H8-F8\n",
        ">black:F8-H8\n"
    };

    ssize_t bytes_read;
    char buf[BUF_SZ] = {0};
    const int NUM_TURNS = 1000;
    const int REPORT_INTERVAL = 100;
    for (int i = 0; i < NUM_TURNS; i++) {
        bool report = (i % REPORT_INTERVAL) == 0;
        int move_idx = i % 2;

        // White turn
        if (report) {
            fprintf(stderr, "[%s] (%d/%d) White to move\n", QUOTE(TEST_NAME), i+1, NUM_TURNS);
        }
        bytes_read = read(mock_from_proxy_fd, buf, sizeof(buf));
        cr_assert(bytes_read > 0 && buf[0] == '<', "(%d/%d) Main process did not request a move.", i+1, NUM_TURNS);
        write(mock_to_proxy_fd, move_order[move_idx], strlen(move_order[move_idx]));

        // Black turn
        if (report) {
            fprintf(stderr, "[%s] (%d/%d) Black to move\n", QUOTE(TEST_NAME), i+1, NUM_TURNS);
        }
        bytes_read = read(mock_from_proxy_fd, buf, sizeof(buf));

        cr_assert(bytes_read > 0 && buf[0] == '<', "(%d/%d) Main process did not request a move.", i+1, NUM_TURNS);
        write(mock_to_proxy_fd, black_moves[move_idx], strlen(black_moves[move_idx]));
    }
}
#undef TEST_NAME

static void display_teardown() {
    if (child_pid != -1) {
        int status;
        kill(child_pid, SIGKILL);
        waitpid(child_pid, &status, 0);
        child_pid = -1;
    }
    mock_fifo_teardown();
}