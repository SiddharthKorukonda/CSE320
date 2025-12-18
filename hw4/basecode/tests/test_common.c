#include <sys/stat.h>
#include <wordexp.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>

#include "ccheck.h"
#include "test_common.h"

char* test_output_dir;
char* test_outfile;
char* test_errfile;
char* alt_outfile;

char* ref_dir;
char* ref_infile;
char* ref_outfile;
char* ref_errfile;

/*
 * Sets up to run a test.
 * Initialize various filenames, using the name of the test as a base,
 * and then initialize and run a command to remove old output from this test
 * and to make sure that the test output directory exists.
 */
int setup_test(char* name)
{
    FILE* f;
    size_t s;
    char* cmd = NULL;

    // Output directory in which to write test results.
    NEWSTREAM(f, s, test_output_dir);
    fprintf(f, "%s/%s", TEST_OUTPUT_DIR, name);
    fclose(f);

    // File in which to capture normal output from the test.
    NEWSTREAM(f, s, test_outfile);
    fprintf(f, "%s/test.out", test_output_dir);
    fclose(f);

    // File in which to capture error output from the test.
    NEWSTREAM(f, s, test_errfile);
    fprintf(f, "%s/test.err", test_output_dir);
    fclose(f);

    // File in which to alternate output from the test.
    NEWSTREAM(f, s, alt_outfile);
    fprintf(f, "%s/test.alt", test_output_dir);
    fclose(f);

    // Directory containing reference files.
    NEWSTREAM(f, s, ref_dir);
    fprintf(f, "%s/%s", TEST_RSRC_DIR, name);
    fclose(f);

    // Read-only reference input file for the test.
    NEWSTREAM(f, s, ref_infile);
    fprintf(f, "%s/ref.in", ref_dir);
    fclose(f);

    // Read-only reference normal output file for the test.
    NEWSTREAM(f, s, ref_outfile);
    fprintf(f, "%s/ref.out", ref_dir);
    fclose(f);

    // Read-only reference error output file for the test.
    NEWSTREAM(f, s, ref_errfile);
    fprintf(f, "%s/ref.err", ref_dir);
    fclose(f);

    // Run command to set up for test.
    // Right now this just deletes any existing test output directory
    // and creates a new one.
    NEWSTREAM(f, s, cmd);
    f = open_memstream(&cmd, &s);
    fprintf(f, "chmod -fR u+w %s; rm -fr %s; mkdir -p %s",
    test_output_dir, test_output_dir, test_output_dir);
    fclose(f);

    //fprintf(stderr, "setup(%s)\n", cmd);
    int ret = system(cmd);
    free(cmd);
    return ret;
}

/*
 * Run the program as a "black box" using system().
 * A shell command is constructed and run that first performs test setup,
 * then runs the program to be tested with input redirected from a test input
 * file and standard and error output redirected to separate output files.
 *
 * It is assumed that setup_test() has previously been called.
 */
int run_using_system(char* program_path, char* pre_cmd, char* valgrind_cmd,
                     char* program_options, char* limits)
{
    FILE *f;
    size_t s;
    char *cmd = NULL;
    struct stat sbuf;

    int staterr = stat(ref_infile, &sbuf);
    NEWSTREAM(f, s, cmd);
    fprintf(
        f, "%s%s%s %s %s < %s > %s 2> %s",
        limits, pre_cmd, valgrind_cmd,
        program_path, program_options,
        staterr ? "/dev/null" : ref_infile,
        test_outfile, test_errfile
    );
    fclose(f);
    fprintf(stderr, "run(%s)\n", cmd);
    int ret = system(cmd);
    free(cmd);
    return ret;
}

/* 
 * Run the program, capturing its stdio via pipes.
 * The caller is responsible for reading and writing to the child's stdio
 * using the file descriptors returned in child_stdin and child_stdout.
 */

int run_capture_stdio(char* program_path, char* program_options, char* limits,
                      int* child_stdin, int* child_stdout)
{
    // Run the program and allow us to capture its stdio via pipes.
    int to_child[2];
    int from_child[2];
    pipe(to_child);
    pipe(from_child);

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        exit(1);
    }
    
    if (pid == 0) {
        // Child process
        setup_pipes_child(to_child, from_child);

        char cmd[BUF_SZ];
        snprintf(cmd, BUF_SZ, "%s %s %s 2> %s", limits, program_path, program_options, test_errfile);

        fprintf(stderr, "exec(%s)\n", cmd);
        int ret_val = execl("/bin/sh", "sh", "-c", cmd, (char *)NULL);
        exit(ret_val);
    }

    // Parent process
    setup_pipes_parent(to_child, from_child);
    *child_stdin = to_child[PIPE_WR];
    *child_stdout = from_child[PIPE_RD];

    return pid;
}

/*
 * Set up pipes for child process stdio redirection.
 */

void setup_pipes_child(int from_parent[2], int to_parent[2]) {
    dup2(from_parent[PIPE_RD], STDIN_FILENO);
    dup2(to_parent[PIPE_WR], STDOUT_FILENO);
    close(from_parent[PIPE_RD]);
    close(from_parent[PIPE_WR]);
    close(to_parent[PIPE_RD]);
    close(to_parent[PIPE_WR]);
}

/*
 * Set up pipes for parent process stdio redirection.
 */

void setup_pipes_parent(int to_child[2], int from_child[2]) {
    close(to_child[PIPE_RD]);
    close(from_child[PIPE_WR]);
}

/*
 * Initialize ccheck global variables to default values.
 */

void init_globals_default() {
    avgtime = 5;
    randomized = 0;
    verbose = 0;
}
