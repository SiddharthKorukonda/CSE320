#ifndef MOCK_COMMON_H
#define MOCK_COMMON_H

#define XDISP_PATH      "util/xdisp"
#define MOCK_DISP_PROXY "tests/rsrc/xdisp_proxy"
#define MOCK_DISP_ORIG  "tests/rsrc/xdisp_original"
#define MOCK_DISP_SEM   "/xdisp.sem"
#define PIPE_NAME_LEN   64

// Every translation unit including this header will have its own
// instance of these variables and functions.
extern int mock_to_proxy_fd;
extern int mock_from_proxy_fd;
extern char mock_to_proxy_name[PIPE_NAME_LEN];
extern char mock_from_proxy_name[PIPE_NAME_LEN];

void setup_mock_pipes(const char* testname);
void setup_mock_pipe(char* pipe_name, const char* test_name, const char* env_var, int wr_flags);
void open_mock_pipes();
void copy_mock_display();
void restore_original_display();
void mock_fifo_teardown();
ssize_t mock_handle_move(char* buf, size_t buf_size, char* test_name, bool is_verbose);

#endif // MOCK_COMMON_H