#include <criterion/criterion.h>
#include <criterion/logging.h>
#include <signal.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <unistd.h>

#include "ccheck.h"
#include "test_common.h"

int child_pid = -1;

static void engine_teardown();
static long read_proc_ticks(pid_t pid, long *out_ticks);
static double measure_cpu_seconds(pid_t pid, useconds_t interval_us);

#define TEST_SUITE engine_suite

#define TEST_NAME engine_acknowledge
Test(TEST_SUITE, TEST_NAME, .fini=engine_teardown, .timeout=TEST_SHORT_TIMEOUT)
{
    init_globals_default();

    Board* board = newbd();
    int to_engine[2];
    int from_engine[2];
    pipe(to_engine);
    pipe(from_engine);

    char buf[BUF_SZ];

    child_pid = fork();

    // Child
    if (child_pid == 0) {
        setup_pipes_child(to_engine, from_engine);
        engine(board);
        cr_assert_fail("Engine returned unexpectedly");
    } 

    // Parent
    setup_pipes_parent(to_engine, from_engine);
    int bytes_read = read(from_engine[PIPE_RD], buf, BUF_SZ);
    cr_assert(bytes_read > 0, "Did not receive acknowledgement from engine");
}
#undef TEST_NAME

#define TEST_NAME engine_move_generate
Test(TEST_SUITE, TEST_NAME, .fini=engine_teardown, .timeout=TEST_SHORT_TIMEOUT)
{
    init_globals_default();
    avgtime = TEST_SHORT_TIMEOUT;

    Board* board = newbd();
    int to_engine[2];
    int from_engine[2];
    pipe(to_engine);
    pipe(from_engine);

    char buf[BUF_SZ];

    child_pid = fork();

    // Child
    if (child_pid == 0) {
        setup_pipes_child(to_engine, from_engine);
        engine(board);
        cr_assert_fail("Engine returned unexpectedly");
    } 

    setup_pipes_parent(to_engine, from_engine);
    int bytes_read = read(from_engine[PIPE_RD], buf, BUF_SZ);
    cr_assert(bytes_read > 0, "Did not receive initial acknowledgement from engine");

    REQUEST_MOVE(child_pid, to_engine);

    FILE* from_engine_file = fdopen(from_engine[PIPE_RD], "r");
    Move m = read_move_from_pipe(from_engine_file, board);
    cr_assert(m != 0, "Did not receive move from engine");
}
#undef TEST_NAME

#define TEST_NAME engine_move_accept
Test(TEST_SUITE, TEST_NAME, .fini=engine_teardown, .timeout=TEST_SHORT_TIMEOUT)
{
    init_globals_default();
    const char* TEST_MOVE = ">white:A3-C3\n";
    avgtime = TEST_SHORT_TIMEOUT;

    Board* board = newbd();
    int to_engine[2];
    int from_engine[2];
    pipe(to_engine);
    pipe(from_engine);

    char buf[BUF_SZ];

    child_pid = fork();

    // Child
    if (child_pid == 0) {
        setup_pipes_child(to_engine, from_engine);
        engine(board);
        cr_assert_fail("Engine returned unexpectedly");
    } 

    setup_pipes_parent(to_engine, from_engine);
    int bytes_read = read(from_engine[PIPE_RD], buf, BUF_SZ);
    cr_assert(bytes_read > 0, "Did not receive initial acknowledgement from engine");

    write(to_engine[PIPE_WR], TEST_MOVE, strlen(TEST_MOVE));
    kill(child_pid, SIGHUP);

    bytes_read = read(from_engine[PIPE_RD], buf, BUF_SZ);
    cr_assert(bytes_read > 0, "Did not receive acknowledgement from engine after sending move");
}
#undef TEST_NAME

#define TEST_NAME engine_move_stress
Test(TEST_SUITE, TEST_NAME, .fini=engine_teardown, .timeout=TEST_TIMEOUT)
{
    init_globals_default();
    avgtime = 0;

    Board* board = newbd();
    int to_engine[2];
    int from_engine[2];
    pipe(to_engine);
    pipe(from_engine);

    char buf[BUF_SZ];

    child_pid = fork();

    // Child
    if (child_pid == 0) {
        setup_pipes_child(to_engine, from_engine);
        engine(board);
        cr_assert_fail("Engine returned unexpectedly");
    } 

    setup_pipes_parent(to_engine, from_engine);
    int bytes_read = read(from_engine[PIPE_RD], buf, BUF_SZ);
    cr_assert(bytes_read > 0, "Did not receive initialization acknowledgement from engine");

    FILE* from_engine_file = fdopen(from_engine[PIPE_RD], "r");
    const int NUM_MOVES = 25;
    int moves_received = 0;
    for (int i = 0; i < NUM_MOVES; i++) {
        REQUEST_MOVE(child_pid, to_engine);

        Move m = read_move_from_pipe(from_engine_file, board);
        if (m == 0) {
            break;
        }
        moves_received++;
        apply(board, m);
    }

    cr_assert(moves_received == NUM_MOVES, "Only received %d moves from engine, expected %d", moves_received, NUM_MOVES);
}
#undef TEST_NAME

#define TEST_NAME engine_think_opponent_turn
Test(TEST_SUITE, TEST_NAME, .fini=engine_teardown, .timeout=TEST_SHORT_TIMEOUT)
{
    init_globals_default();
    avgtime = TEST_SHORT_TIMEOUT;

    Board* board = newbd();
    int to_engine[2];
    int from_engine[2];
    pipe(to_engine);
    pipe(from_engine);

    char buf[BUF_SZ];

    child_pid = fork();

    // Child
    if (child_pid == 0) {
        setup_pipes_child(to_engine, from_engine);
        engine(board);
        cr_assert_fail("Engine returned unexpectedly");
    } 

    setup_pipes_parent(to_engine, from_engine);
    int bytes_read = read(from_engine[PIPE_RD], buf, BUF_SZ);
    cr_assert(bytes_read > 0, "Did not receive initialization acknowledgement from engine");

    FILE* from_engine_file = fdopen(from_engine[PIPE_RD], "r");
    REQUEST_MOVE(child_pid, to_engine);

    const double THINK_INTERVAL_USEC = 1000000; // 1 second
    Move m = read_move_from_pipe(from_engine_file, board);
    double usage = measure_cpu_seconds(child_pid, THINK_INTERVAL_USEC);

    if (m == 0) {
        cr_assert_fail("Did not receive move from engine");
    }

    const double CPU_USAGE_THRESHOLD_SEC = 0.7;
    cr_assert(usage > CPU_USAGE_THRESHOLD_SEC, "Engine did not think during opponent's turn (CPU usage: %.3f seconds)", usage);
}
#undef TEST_NAME

// ================= Helper Functions =================

static void engine_teardown() {
    if (child_pid != -1) {
        int status;
        kill(child_pid, SIGKILL);
        waitpid(child_pid, &status, 0);
        child_pid = -1;
    }
}

static long read_proc_ticks(pid_t pid, long *out_ticks) {
    char path[64];
    snprintf(path, sizeof(path), "/proc/%d/stat", (int)pid);

    FILE *f = fopen(path, "r");
    if (!f) {
        return -1;
    }

    int dummy_int;
    unsigned long dummy_ul;
    char comm[256], state;
    unsigned long utime = 0, stime = 0;

    if (fscanf(f, "%d %255s %c", &dummy_int, comm, &state) != 3) {
        fclose(f);
        return -1;
    }

    for (int i = 0; i < 10; i++) {
        if (fscanf(f, "%lu", &dummy_ul) != 1) {
            fclose(f);
            return -1;
        }
    }

    if (fscanf(f, "%lu %lu", &utime, &stime) != 2) {
        fclose(f);
        return -1;
    }

    fclose(f);
    *out_ticks = (long)(utime + stime);
    return 0;
}

double measure_cpu_seconds(pid_t pid, useconds_t interval_us) {
    long t0 = 0, t1 = 0;
    long clk_tck = sysconf(_SC_CLK_TCK);

    if (clk_tck <= 0) {
        return 0.0;
    }

    if (read_proc_ticks(pid, &t0) != 0) {
        return 0.0;
    }

    usleep(interval_us);
    if (read_proc_ticks(pid, &t1) != 0) {
        return 0.0;
    }

    long dt_ticks = t1 - t0;
    if (dt_ticks <= 0) {
        return 0.0;
    }

    double dt_sec_cpu = (double)dt_ticks / (double)clk_tck;

    return dt_sec_cpu;
}