#include <criterion/criterion.h>
#include <criterion/logging.h>
#include <sys/wait.h>
#include <signal.h>
#include <time.h>

#include "ccheck.h"
#include "test_common.h"
#include "mock_common.h"

#define TEST_SUITE timing_suite

static int child_pid = -1;
static int engine_pid = -1;

static void timing_teardown();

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

#define TEST_NAME timing_delay_match
Test(TEST_SUITE, TEST_NAME, .fini=timing_teardown, .timeout=TEST_LONG_TIMEOUT)
{
    setup_mock_pipes(QUOTE(TEST_NAME));
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args); 
    fprintf(f, "-b -a 1"); fclose(f);
    child_pid = fork();

    if (child_pid == 0) {
        run_using_system(PROGRAM_PATH, "", "", args, LONG_LIMITS);
        exit(0);
    }
    open_mock_pipes();
    write(mock_to_proxy_fd, "ACK\n", 4);

    init_globals_default();
    avgtime = 1;
    Board* board = newbd();
    int to_engine[2];
    int from_engine[2];
    pipe(to_engine);
    pipe(from_engine);

    engine_pid = fork();
    if (engine_pid == 0) {
        setup_pipes_child(to_engine, from_engine);
        engine(board);
        cr_assert_fail("Engine returned unexpectedly");
    } 

    char buf[BUF_SZ];
    setup_pipes_parent(to_engine, from_engine);

    FILE* to_engine_file = fdopen(to_engine[PIPE_WR], "w");
    FILE* from_engine_file = fdopen(from_engine[PIPE_RD], "r");
    FILE* mock_to_proxy_file = fdopen(mock_to_proxy_fd, "w");
    FILE* mock_from_proxy_file = fdopen(mock_from_proxy_fd, "r");

    WAIT_ACK(from_engine_file);

    const int NUM_MOVES = 20;
    time_t start_time = time(NULL);
    for (int i = 0; i < NUM_MOVES; i++) {
        // Get request from main process
        ssize_t n = read(mock_from_proxy_fd, buf, sizeof(buf));
        cr_assert(n > 0 && buf[0] == '<', "Main process did not request a move for white (forked child engine)");

        // Get move from engine
        REQUEST_MOVE(engine_pid, to_engine);
        Move m = read_move_from_pipe(from_engine_file, board);
        cr_assert(m != 0, "Did not receive move from engine");

        // Send move to main process
        SEND_MOVE(mock_to_proxy_file, board, m);
        apply(board, m);

        // Get move from main process
        m = read_move_from_pipe(mock_from_proxy_file, board);
        cr_assert(m != 0, "Did not receive move from main process for black (forked child ccheck)");

        // Acknowledge move receipt
        write(mock_to_proxy_fd, "ACK\n", 4);

        // Send move to engine
        SEND_MOVE(to_engine_file, board, m);
        kill(engine_pid, SIGHUP);
        apply(board, m);

        // Wait for engine to acknowledge move receipt
        WAIT_ACK(from_engine_file);
    }
    time_t end_time = time(NULL);
    double elapsed_time = difftime(end_time, start_time);
    fprintf(stderr, "[%s] Elapsed time for %d moves: %f seconds\n", QUOTE(TEST_NAME), NUM_MOVES, elapsed_time);

    const double EXPECTED_TIME = NUM_MOVES * 1.2; // 1 second per move with 20% tolerance
    cr_assert(elapsed_time <= EXPECTED_TIME, "Timing delay exceeded: expected at most %f seconds, but took %f seconds", EXPECTED_TIME, elapsed_time);
}
#undef TEST_NAME

#define TEST_NAME timing_benchmark
Test(TEST_SUITE, TEST_NAME, .fini=timing_teardown, .timeout=TEST_LONG_TIMEOUT)
{
    setup_mock_pipes(QUOTE(TEST_NAME));
    setup_test(QUOTE(TEST_NAME));
    FILE *f; size_t s = 0; char *args = NULL; NEWSTREAM(f, s, args); 
    fprintf(f, "-b -a 0"); fclose(f);
    child_pid = fork();

    if (child_pid == 0) {
        run_using_system(PROGRAM_PATH, "", "", args, LONG_LIMITS);
        exit(0);
    }
    open_mock_pipes();
    write(mock_to_proxy_fd, "ACK\n", 4);

    init_globals_default();
    avgtime = 0;
    Board* board = newbd();
    int to_engine[2];
    int from_engine[2];
    pipe(to_engine);
    pipe(from_engine);

    engine_pid = fork();
    if (engine_pid == 0) {
        setup_pipes_child(to_engine, from_engine);
        engine(board);
        cr_assert_fail("Engine returned unexpectedly");
    } 

    char buf[BUF_SZ];
    setup_pipes_parent(to_engine, from_engine);

    FILE* to_engine_file = fdopen(to_engine[PIPE_WR], "w");
    FILE* from_engine_file = fdopen(from_engine[PIPE_RD], "r");
    FILE* mock_to_proxy_file = fdopen(mock_to_proxy_fd, "w");
    FILE* mock_from_proxy_file = fdopen(mock_from_proxy_fd, "r");

    WAIT_ACK(from_engine_file);

    const int NUM_MOVES = 50; // Games usually last 60 turns (i.e., 120 moves total)
    time_t start_time = time(NULL);
    for (int i = 0; i < NUM_MOVES; i++) {
        // Get request from main process
        fprintf(stderr, "[%s] (%d/%d) Waiting for white to move (forked child engine)\n", QUOTE(TEST_NAME), i+1, NUM_MOVES);
        ssize_t n = read(mock_from_proxy_fd, buf, sizeof(buf));
        cr_assert(n > 0 && buf[0] == '<', "Main process did not request a move for white (grader)");

        // Get move from engine
        REQUEST_MOVE(engine_pid, to_engine);
        Move m = read_move_from_pipe(from_engine_file, board);
        cr_assert(m != 0, "Did not receive move from engine");

        // Send move to main process
        fprintf(stderr, "[%s] (%d/%d) Waiting for black to move (forked child ccheck)\n", QUOTE(TEST_NAME), i+1, NUM_MOVES);
        SEND_MOVE(mock_to_proxy_file, board, m);
        apply(board, m);

        // Get move from main process
        m = read_move_from_pipe(mock_from_proxy_file, board);
        cr_assert(m != 0, "Did not receive move from main process for black (student)");

        // Acknowledge move receipt
        write(mock_to_proxy_fd, "ACK\n", 4);

        // Send move to engine
        SEND_MOVE(to_engine_file, board, m);
        kill(engine_pid, SIGHUP);
        apply(board, m);

        // Wait for engine to acknowledge move receipt
        WAIT_ACK(from_engine_file);
    }
    time_t end_time = time(NULL);
    double elapsed_time = difftime(end_time, start_time);
    fprintf(stderr, "[%s] Elapsed time for %d moves: %f seconds\n", QUOTE(TEST_NAME), NUM_MOVES, elapsed_time);
}
#undef TEST_NAME

static void timing_teardown() {
    int status;
    if (child_pid != -1) {
        kill(child_pid, SIGKILL);
        waitpid(child_pid, &status, 0);
        child_pid = -1;
    }
    if (engine_pid != -1) {
        kill(engine_pid, SIGKILL);
        waitpid(engine_pid, &status, 0);
        engine_pid = -1;
    }
    mock_fifo_teardown();
}