#include <sys/stat.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <errno.h>

#include "test_common.h"
#include "mock_common.h"

int mock_to_proxy_fd = -1;
int mock_from_proxy_fd = -1;
char mock_to_proxy_name[PIPE_NAME_LEN];
char mock_from_proxy_name[PIPE_NAME_LEN];

void setup_mock_pipes(const char* test_name) {
    setup_mock_pipe(mock_from_proxy_name, test_name, "MOCK_PIPE_TO_TEST", O_RDONLY);
    setup_mock_pipe(mock_to_proxy_name, test_name, "MOCK_PIPE_FROM_TEST", O_WRONLY);
}

void setup_mock_pipe(char* pipe_name, const char* test_name, const char* env_var, int wr_flags) {
    snprintf(
        pipe_name, PIPE_NAME_LEN,
        "/tmp/mock_%d_%s_%d.pipe", getpid(), test_name, wr_flags
    );

    fprintf(stderr, "[%s] Setting up mock pipe: %s\n", test_name, pipe_name);
    if (setenv(env_var, pipe_name, 1) != 0) {
        cr_assert_fail("Failed to set environment variable %s", env_var);
    }

    unlink(pipe_name);
    fprintf(stderr, "[%s] mkfifo: %s\n", test_name, pipe_name);
    mkfifo(pipe_name, 0666);
}

void open_mock_pipes() {
    mock_to_proxy_fd = open(mock_to_proxy_name, O_WRONLY);
    cr_assert_neq(mock_to_proxy_fd, -1, "Failed to open mock pipe to proxy: %s", strerror(errno));

    mock_from_proxy_fd = open(mock_from_proxy_name, O_RDONLY);
    cr_assert_neq(mock_from_proxy_fd, -1, "Failed to open mock pipe from proxy: %s", strerror(errno));
}

void mock_fifo_teardown() {
    if (mock_to_proxy_fd != -1) {
        close(mock_to_proxy_fd);
        unlink(mock_to_proxy_name);
        mock_to_proxy_fd = -1;
    }
    if (mock_from_proxy_fd != -1) {
        close(mock_from_proxy_fd);
        unlink(mock_from_proxy_name);
        mock_from_proxy_fd = -1;
    }
}

void copy_mock_display() {
    char cmd[BUF_SZ];
    snprintf(cmd, sizeof(cmd), "cp -f %s %s", MOCK_DISP_PROXY, XDISP_PATH);
    int ret = system(cmd);
    cr_assert_eq(ret, 0, "Failed to copy mock display file from %s to %s", MOCK_DISP_PROXY, XDISP_PATH);
}

void restore_original_display() {
    char cmd[BUF_SZ];
    snprintf(cmd, sizeof(cmd), "cp -f %s %s", MOCK_DISP_ORIG, XDISP_PATH);
    int ret = system(cmd);
    cr_assert_eq(ret, 0, "Failed to restore original xdisp from %s to %s", MOCK_DISP_ORIG, XDISP_PATH);
}

ssize_t mock_handle_move(char* buf, size_t buf_size, char* test_name, bool is_verbose) {
    memset(buf, 0, buf_size);
    ssize_t n = read(mock_from_proxy_fd, buf, buf_size);
    cr_assert(n > 0, "Failed to read from mock pipe (mock process died?)");
    buf[n] = '\0';
    if (is_verbose) {
        fprintf(stderr, "[%s] Received from main: %s", test_name, buf);
    }
    write(mock_to_proxy_fd, "ACK\n", 4);
    return n;
}