#include <criterion/criterion.h>
#include <criterion/logging.h>
#include <signal.h>
#include <sys/wait.h>
#include <errno.h>

#include "ccheck.h"
#include "test_common.h"

static char *child_pid_file = "ccheck_child_pids.out";
static char *undead_pid_file = "ccheck_undead_pids.out";
static pid_t ccheck_driver_pid;

static void write_child_pids_to_file(pid_t parent_pid, const char* filename);
static void write_undead_pids_to_file(const char* child_pid_file, const char* undead_pid_file);
static void handler_teardown();
static int count_lines_in_file(const char* filename);
static pid_t get_engine_pid_from_file(const char* filename);

#define TEST_SUITE handler_suite

#define TEST_NAME handler_sigint
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT, .fini=handler_teardown)
{
  setup_test(QUOTE(TEST_NAME));
  ccheck_driver_pid = fork();
  
  if (ccheck_driver_pid == 0) {
    execlp(PROGRAM_PATH, PROGRAM_PATH, "-w", (char *)NULL);
  }
  
  sleep(1);

  // Get the number of child processes spawned by ccheck
  write_child_pids_to_file(ccheck_driver_pid, child_pid_file);
  int num_children = count_lines_in_file(child_pid_file);

  kill(ccheck_driver_pid, SIGINT);

  // No longer needed as waitpid blocks until process exits
  // sleep(1);

  int status;
  // WNOHANG removed. We must wait for the process to die to avoid zombies.
  // If it hangs, Criterion timeout will kill the test.
  waitpid(ccheck_driver_pid, &status, 0);
  
  // Decoupled WIFEXITED and WIFSIGNALED checks.
  int ccheck_exited = WIFEXITED(status);
  int ccheck_terminated_by_signal = WIFSIGNALED(status);

  // Check if the engine and display processes terminated
  write_undead_pids_to_file(child_pid_file, undead_pid_file);
  int num_undead = count_lines_in_file(undead_pid_file);

  cr_assert(ccheck_exited != 0, "ccheck did not exit gracefully on SIGINT");
  cr_assert_eq(ccheck_terminated_by_signal, 0, "ccheck terminated due to a signal instead of exiting gracefully");
  cr_assert_eq(num_children, 2, "ccheck did not spawn exactly 2 child processes");
  cr_assert_eq(num_undead, 0, "One or more child processes did not terminate after ccheck exited");
}
#undef TEST_NAME

#define TEST_NAME handler_sighup
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT, .fini=handler_teardown)
{
  setup_test(QUOTE(TEST_NAME));
  ccheck_driver_pid = fork();

  if (ccheck_driver_pid == 0) {
    execlp(PROGRAM_PATH, PROGRAM_PATH, "-w", (char *)NULL);
  }
  
  sleep(1);

  write_child_pids_to_file(ccheck_driver_pid, child_pid_file);
  int num_children = count_lines_in_file(child_pid_file);

  kill(ccheck_driver_pid, SIGHUP);

  // No longer needed as waitpid blocks until process exits
  // sleep(1);

  int status;
  waitpid(ccheck_driver_pid, &status, 0); // Removed WNOHANG
  
  int ccheck_exited = WIFEXITED(status);
  int ccheck_terminated_by_signal = WIFSIGNALED(status); // Decoupled logic

  write_undead_pids_to_file(child_pid_file, undead_pid_file);
  int num_undead = count_lines_in_file(undead_pid_file);

  cr_assert(ccheck_exited != 0, "ccheck did not exit gracefully on SIGHUP");
  cr_assert_eq(ccheck_terminated_by_signal, 0, "ccheck terminated due to a signal instead of exiting gracefully");
  cr_assert_eq(num_children, 2, "ccheck did not spawn exactly 2 child processes");
  cr_assert_eq(num_undead, 0, "One or more child processes did not terminate after ccheck exited");
}
#undef TEST_NAME

#define TEST_NAME handler_sigpipe
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT, .fini=handler_teardown)
{
  setup_test(QUOTE(TEST_NAME));
  ccheck_driver_pid = fork();

  if (ccheck_driver_pid == 0) {
    execlp(PROGRAM_PATH, PROGRAM_PATH, "-w", (char *)NULL);
  }
  
  sleep(1);

  write_child_pids_to_file(ccheck_driver_pid, child_pid_file);
  int num_children = count_lines_in_file(child_pid_file);

  kill(ccheck_driver_pid, SIGPIPE);

  // No longer needed as waitpid blocks until process exits
  // sleep(1);

  int status;
  waitpid(ccheck_driver_pid, &status, 0); // Removed WNOHANG
  
  int ccheck_exited = WIFEXITED(status);
  int ccheck_terminated_by_signal = WIFSIGNALED(status); // Decoupled logic

  write_undead_pids_to_file(child_pid_file, undead_pid_file);
  int num_undead = count_lines_in_file(undead_pid_file);

  cr_assert(ccheck_exited != 0, "ccheck did not exit gracefully on SIGPIPE");
  cr_assert_eq(ccheck_terminated_by_signal, 0, "ccheck terminated due to a signal instead of exiting gracefully");
  cr_assert_eq(num_children, 2, "ccheck did not spawn exactly 2 child processes");
  cr_assert_eq(num_undead, 0, "One or more child processes did not terminate after ccheck exited");
}
#undef TEST_NAME

#define TEST_NAME handler_sigchld
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT, .fini=handler_teardown)
{
  setup_test(QUOTE(TEST_NAME));
  ccheck_driver_pid = fork();
  if (ccheck_driver_pid == 0) {
    execlp(PROGRAM_PATH, PROGRAM_PATH, "-w", (char *)NULL);
  }

  sleep(1);
  
  write_child_pids_to_file(ccheck_driver_pid, child_pid_file);
  int num_children = count_lines_in_file(child_pid_file);

  kill(ccheck_driver_pid, SIGCHLD);

  // No longer needed as waitpid blocks until process exits
  // sleep(1);

  int status;
  waitpid(ccheck_driver_pid, &status, 0); // Removed WNOHANG

  int ccheck_exited = WIFEXITED(status);
  int ccheck_terminated_by_signal = WIFSIGNALED(status); // Decoupled logic

  write_undead_pids_to_file(child_pid_file, undead_pid_file);
  int num_undead = count_lines_in_file(undead_pid_file);

  cr_assert(ccheck_exited != 0, "ccheck did not exit gracefully on SIGCHLD");
  cr_assert_eq(ccheck_terminated_by_signal, 0, "ccheck terminated due to a signal instead of exiting gracefully");
  cr_assert_eq(num_children, 2, "ccheck did not spawn exactly 2 child processes");
  cr_assert_eq(num_undead, 0, "One or more child processes did not terminate after ccheck exited");
}
#undef TEST_NAME

#define TEST_NAME handler_kill_engine
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT, .fini=handler_teardown)
{
  setup_test(QUOTE(TEST_NAME));
  ccheck_driver_pid = fork();
  if (ccheck_driver_pid == 0) {
    execlp(PROGRAM_PATH, PROGRAM_PATH, "-w", (char *)NULL);
  }

  sleep(1);
  
  write_child_pids_to_file(ccheck_driver_pid, child_pid_file);
  int num_children = count_lines_in_file(child_pid_file);

  cr_assert_eq(num_children, 2, "ccheck did not spawn exactly 2 child processes");
  
  pid_t engine_pid = get_engine_pid_from_file(child_pid_file);
  kill(engine_pid, SIGKILL);

  // No longer needed as waitpid blocks until process exits
  // sleep(1);

  int status;
  waitpid(ccheck_driver_pid, &status, 0); // Removed WNOHANG

  int ccheck_exited = WIFEXITED(status);
  int ccheck_terminated_by_signal = WIFSIGNALED(status); // Decoupled logic

  write_undead_pids_to_file(child_pid_file, undead_pid_file);
  int num_undead = count_lines_in_file(undead_pid_file);

  cr_assert(ccheck_exited != 0, "ccheck did not exit gracefully on killing engine");
  cr_assert_eq(ccheck_terminated_by_signal, 0, "ccheck terminated due to a signal instead of exiting gracefully");
  cr_assert_eq(num_undead, 0, "One or more child processes did not terminate after ccheck exited");
}
#undef TEST_NAME

#define TEST_NAME handler_multiple_signals
Test(TEST_SUITE, TEST_NAME, .timeout=TEST_TIMEOUT, .fini=handler_teardown)
{
  setup_test(QUOTE(TEST_NAME));
  ccheck_driver_pid = fork();
  if (ccheck_driver_pid == 0) {
    execlp(PROGRAM_PATH, PROGRAM_PATH, "-w", (char *)NULL);
  }

  sleep(1);

  write_child_pids_to_file(ccheck_driver_pid, child_pid_file);
  int num_children = count_lines_in_file(child_pid_file);
  cr_assert_eq(num_children, 2, "ccheck did not spawn exactly 2 child processes");

  kill(ccheck_driver_pid, SIGPIPE);
  kill(ccheck_driver_pid, SIGHUP);
  kill(ccheck_driver_pid, SIGINT);

  // No longer needed as waitpid blocks until process exits
  // sleep(1);

  int status;
  waitpid(ccheck_driver_pid, &status, 0); // Removed WNOHANG

  int ccheck_exited = WIFEXITED(status);
  int ccheck_terminated_by_signal = WIFSIGNALED(status); // Decoupled logic

  write_undead_pids_to_file(child_pid_file, undead_pid_file);
  int num_undead = count_lines_in_file(undead_pid_file);

  cr_assert(ccheck_exited != 0, "ccheck did not exit gracefully on multiple signals");
  cr_assert_eq(ccheck_terminated_by_signal, 0, "ccheck terminated due to a signal instead of exiting gracefully");
  cr_assert_eq(num_undead, 0, "One or more child processes did not terminate after ccheck exited");
}

// ================= Helper Functions =================

static pid_t get_engine_pid_from_file(const char* filename) {
    char filepath[256];
    snprintf(filepath, sizeof(filepath), "%s/%s", test_output_dir, filename);
    FILE* file = fopen(filepath, "r");
    if (!file) {
        return -1;
    }
    pid_t engine_pid = -1;
    pid_t pid;
    while (fscanf(file, "%d", &pid) != EOF) {
      if (pid > engine_pid)
        engine_pid = pid; // The engine process is assumed to have the higher PID
    }
    fclose(file);

    fprintf(stderr, "Identified engine PID: %d\n", engine_pid);

    return engine_pid;
}

static void write_child_pids_to_file(pid_t parent_pid, const char* filename) {
    char cmd[256];
    snprintf(cmd, sizeof(cmd), "pgrep -P %d > %s/%s", parent_pid, test_output_dir, filename);
    fprintf(stderr, "Running: %s\n", cmd);
    system(cmd);
}

static void write_undead_pids_to_file(const char* child_pid_file, const char* undead_pid_file) {
    char cmd[256];
    snprintf(cmd, sizeof(cmd), "pgrep -F %s/%s > %s/%s", test_output_dir, child_pid_file, test_output_dir, undead_pid_file);
    fprintf(stderr, "Running: %s\n", cmd);
    system(cmd);
}

static void handler_teardown() {
  fprintf(stderr, "Running clean up of undead processes...\n");
  
  if (ccheck_driver_pid != 0) {
    int status;
    kill(ccheck_driver_pid, SIGKILL);
    waitpid(ccheck_driver_pid, &status, 0);
    ccheck_driver_pid = -1;
  }

  char cmd[256];
  if (count_lines_in_file(undead_pid_file) != 0) {
    snprintf(cmd, sizeof(cmd), "pkill -F %s/%s", test_output_dir, undead_pid_file);
    fprintf(stderr, "Running clean up: %s\n", cmd);
    system(cmd);
  }

  // A better detection or a force clean like this necessary because
  // children may have DIED before we even detected them (please vet these changes @Amogh)
  snprintf(cmd, sizeof(cmd), "pkill -9 -x ccheck || true"); // Notice the -x, so we dont kill the tester
  system(cmd);
  snprintf(cmd, sizeof(cmd), "pkill -9 xdisp || true");
  system(cmd);
}

static int count_lines_in_file(const char* filename) {
    char filepath[256];
    snprintf(filepath, sizeof(filepath), "%s/%s", test_output_dir, filename);
    FILE* file = fopen(filepath, "r");
    if (!file) {
        return 0;
    }
    int count = 0;
    char buffer[256];
    while (fgets(buffer, sizeof(buffer), file)) {
        count++;
    }
 
   fclose(file);
    return count;
}