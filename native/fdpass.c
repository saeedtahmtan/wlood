#define _GNU_SOURCE

/* SCM_RIGHTS fd passing for the Wayland wire (Blood has no
 * recvmsg/sendmsg-with-ancillary binding). Mirrors the design
 * wlroots gets from libwayland-client:
 *  - recvmsg blocks (flags 0) so a poll-then-read never loses
 *    ancillary data; EINTR retried.
 *  - sendmsg uses MSG_NOSIGNAL; ancillary data rides only the
 *    first chunk of a short-write loop.
 * ABI: (fd, buf, len, fds, maxfds, *nfds_out) -> bytes read or -1.
 */
#include <errno.h>
#include <sys/socket.h>
#include <sys/uio.h>
#include <stddef.h>
#include <string.h>
#include <unistd.h>

long wlood_recv_fds(int fd, void *buf, unsigned long len,
                    int *fds, unsigned long maxfds, unsigned long *nfds_out) {
    char cbuf[CMSG_SPACE(sizeof(int) * 32)];
    struct iovec iov = { .iov_base = buf, .iov_len = len };
    struct msghdr msg;
    memset(&msg, 0, sizeof(msg));
    msg.msg_iov = &iov;
    msg.msg_iovlen = 1;
    msg.msg_control = cbuf;
    msg.msg_controllen = sizeof(cbuf);
    ssize_t n;
    do {
        n = recvmsg(fd, &msg, 0);
    } while (n < 0 && errno == EINTR);
    *nfds_out = 0;
    if (n < 0)
        return -1;
    for (struct cmsghdr *cmsg = CMSG_FIRSTHDR(&msg); cmsg != NULL;
         cmsg = CMSG_NXTHDR(&msg, cmsg)) {
        if (cmsg->cmsg_level == SOL_SOCKET && cmsg->cmsg_type == SCM_RIGHTS) {
            unsigned long count = (cmsg->cmsg_len - CMSG_LEN(0)) / sizeof(int);
            int *data = (int *)CMSG_DATA(cmsg);
            for (unsigned long i = 0; i < count; i++) {
                if (*nfds_out < maxfds)
                    fds[(*nfds_out)++] = data[i];
                else
                    close(data[i]);
            }
        }
    }
    return (long)n;
}

long wlood_send_fds(int fd, const void *buf, unsigned long len,
                    const int *fds, unsigned long nfds) {
    const char *p = (const char *)buf;
    unsigned long remaining = len;
    int first = 1;
    while (remaining > 0) {
        char cbuf[CMSG_SPACE(sizeof(int) * 32)];
        struct iovec iov = { .iov_base = (void *)p, .iov_len = remaining };
        struct msghdr msg;
        memset(&msg, 0, sizeof(msg));
        msg.msg_iov = &iov;
        msg.msg_iovlen = 1;
        if (first && nfds > 0) {
            msg.msg_control = cbuf;
            msg.msg_controllen = CMSG_SPACE(sizeof(int) * nfds);
            struct cmsghdr *cmsg = CMSG_FIRSTHDR(&msg);
            cmsg->cmsg_level = SOL_SOCKET;
            cmsg->cmsg_type = SCM_RIGHTS;
            cmsg->cmsg_len = CMSG_LEN(sizeof(int) * nfds);
            memcpy(CMSG_DATA(cmsg), fds, sizeof(int) * nfds);
        }
        ssize_t n;
        do {
            n = sendmsg(fd, &msg, MSG_NOSIGNAL);
        } while (n < 0 && errno == EINTR);
        if (n < 0)
            return -1;
        if (n == 0)
            return -1;
        p += n;
        remaining -= (unsigned long)n;
        first = 0;
    }
    return (long)len;
}

/* Server-side socket helpers for the compositor (compositor/server). */

#include <stdlib.h>
#include <sys/un.h>
#include <sys/stat.h>
#include <signal.h>
#include <sys/wait.h>

static int copy_bounded(char *dst, const char *src, unsigned long len,
                        unsigned long cap) {
    if (len >= cap)
        return -1;
    memcpy(dst, src, len);
    dst[len] = '\0';
    return 0;
}

static void mkdir_p_parent(const char *path) {
    // mkdir -p for the socket's parent directory (mode 0700,
    // XDG_RUNTIME_DIR semantics); best-effort, bind reports
    // any real failure.
    char buf[1024];
    size_t len = strlen(path);
    if (len >= sizeof(buf))
        return;
    memcpy(buf, path, len + 1);
    for (size_t i = 1; i < len; i++) {
        if (buf[i] == '/') {
            buf[i] = '\0';
            mkdir(buf, 0700);
            buf[i] = '/';
        }
    }
}

int wlood_listen_unix(const char *path, unsigned long len) {
    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    if (copy_bounded(addr.sun_path, path, len, sizeof(addr.sun_path)) < 0)
        return -1;
    mkdir_p_parent(addr.sun_path);
    int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (fd < 0)
        return -1;
    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        if (errno != EADDRINUSE) {
            close(fd);
            return -1;
        }
        // Address in use: only steal it if nobody is listening
        // (stale socket file from a crashed compositor). A live
        // peer (e.g. the host compositor sharing this runtime
        // dir) must never be unlinked — fail so the caller can
        // try the next socket name.
        int probe = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
        if (probe < 0) {
            close(fd);
            return -1;
        }
        int live = connect(probe, (struct sockaddr *)&addr, sizeof(addr)) == 0;
        close(probe);
        if (live) {
            close(fd);
            return -1;
        }
        unlink(addr.sun_path);
        if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
            close(fd);
            return -1;
        }
    }
    if (listen(fd, 16) < 0) {
        close(fd);
        return -1;
    }
    return fd;
}

int wlood_accept(int fd) {
    int cfd;
    do {
        cfd = accept4(fd, NULL, NULL, SOCK_CLOEXEC);
    } while (cfd < 0 && errno == EINTR);
    return cfd;
}

int wlood_spawn_shell(const char *cmd, unsigned long cmd_len,
                      const char *env_name, unsigned long name_len,
                      const char *env_val, unsigned long val_len) {
    char cmd_buf[4096], name_buf[256], val_buf[4096];
    if (copy_bounded(cmd_buf, cmd, cmd_len, sizeof(cmd_buf)) < 0)
        return -1;
    if (copy_bounded(name_buf, env_name, name_len, sizeof(name_buf)) < 0)
        return -1;
    if (copy_bounded(val_buf, env_val, val_len, sizeof(val_buf)) < 0)
        return -1;
    setenv(name_buf, val_buf, 1);
    pid_t pid = fork();
    if (pid < 0)
        return -1;
    if (pid == 0) {
        execl("/bin/sh", "sh", "-c", cmd_buf, (char *)NULL);
        _exit(127);
    }
    return (int)pid;
}

int wlood_setenv(const char *name, unsigned long name_len,
                 const char *val, unsigned long val_len) {
    char name_buf[256], val_buf[4096];
    if (copy_bounded(name_buf, name, name_len, sizeof(name_buf)) < 0)
        return -1;
    if (copy_bounded(val_buf, val, val_len, sizeof(val_buf)) < 0)
        return -1;
    return setenv(name_buf, val_buf, 1) == 0 ? 0 : -1;
}

int wlood_getpid(void) {
    return (int)getpid();
}

int wlood_kill(int pid, int sig) {
    return kill(pid, sig) == 0 ? 0 : -1;
}

int wlood_pid_exited(int pid) {
    int status = 0;
    pid_t r = waitpid(pid, &status, WNOHANG);
    if (r > 0)
        return 1;
    if (r == 0)
        return 0;
    return -1;
}

long wlood_pread(int fd, void *buf, unsigned long len, long offset) {
    ssize_t n;
    do {
        n = pread(fd, buf, len, offset);
    } while (n < 0 && errno == EINTR);
    return (long)n;
}

long wlood_pwrite(int fd, const void *buf, unsigned long len, long offset) {
    ssize_t n;
    do {
        n = pwrite(fd, buf, len, offset);
    } while (n < 0 && errno == EINTR);
    return (long)n;
}

/* --- spawn helpers (labwc common/spawn.c) ---
 * argv arrives joined with \x1f separators (Blood-side
 * g_shell_parse_argv equivalent); mode 4 takes a raw shell
 * command for /bin/sh -c. Modes: 0 async double-fork+setsid,
 * 1 sync fork+wait, 2 primary (close stdin, return pid),
 * 3 piped async (stdin=pipe, stdout/stderr=/dev/null),
 * 4 piped shell (stdout=pipe). Pipe fd for 3/4 via
 * wlood_spawn_pipe_fd(). */
#include <fcntl.h>
#include <signal.h>
#include <stdlib.h>
#include <sys/wait.h>

static int g_spawn_pipe_fd = -1;

static void spawn_reset_signals(void) {
    sigset_t set;
    sigemptyset(&set);
    sigprocmask(SIG_SETMASK, &set, NULL);
    signal(SIGPIPE, SIG_DFL);
}

static int spawn_set_cloexec(int fd) {
    int flags = fcntl(fd, F_GETFD);
    if (flags == -1) return -1;
    return fcntl(fd, F_SETFD, flags | FD_CLOEXEC);
}

static int spawn_set_nonblock(int fd) {
    int flags = fcntl(fd, F_GETFL);
    if (flags == -1) return -1;
    return fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

static int split_argv(char *buf, char **argv, int max) {
    int n = 0;
    char *p = buf;
    while (n < max - 1) {
        argv[n++] = p;
        char *sep = strchr(p, '\x1f');
        if (!sep) break;
        *sep = '\0';
        p = sep + 1;
    }
    argv[n] = NULL;
    return n;
}

int wlood_spawn_pipe_fd(void) { return g_spawn_pipe_fd; }

int wlood_spawn_close_fd(int fd) { return close(fd); }

int wlood_spawn_argv(const char *joined, unsigned long len,
                     const char *env_name, unsigned long nlen,
                     const char *env_val, unsigned long vlen, int mode) {
    char buf[4096], nbuf[256], vbuf[4096];
    if (copy_bounded(buf, joined, len, sizeof(buf)) < 0) return -1;
    if (nlen > 0) {
        if (copy_bounded(nbuf, env_name, nlen, sizeof(nbuf)) < 0) return -1;
        if (copy_bounded(vbuf, env_val, vlen, sizeof(vbuf)) < 0) return -1;
        setenv(nbuf, vbuf, 1);
    }
    char *argv[256];
    int pipe_rw[2] = { -1, -1 };
    if (mode == 3 || mode == 4) {
        if (pipe(pipe_rw) != 0) return -1;
    }
    pid_t child = fork();
    if (child < 0) return -1;
    if (child == 0) {
        spawn_reset_signals();
        if (mode == 0) {
            setsid();
            pid_t g = fork();
            if (g == 0) {
                split_argv(buf, argv, 256);
                execvp(argv[0], argv);
            }
            _exit(0);
        }
        if (mode == 2) close(STDIN_FILENO);
        if (mode == 3) {
            close(pipe_rw[1]);
            dup2(pipe_rw[0], STDIN_FILENO);
            close(pipe_rw[0]);
            int dn = open("/dev/null", O_WRONLY);
            if (dn >= 0) {
                dup2(dn, STDOUT_FILENO);
                dup2(dn, STDERR_FILENO);
                close(dn);
            } else {
                close(STDOUT_FILENO);
                close(STDERR_FILENO);
            }
        }
        if (mode == 4) {
            dup2(pipe_rw[1], STDOUT_FILENO);
            close(pipe_rw[0]);
            close(pipe_rw[1]);
            int dn = open("/dev/null", O_RDWR);
            if (dn >= 0) {
                dup2(dn, STDIN_FILENO);
                dup2(dn, STDERR_FILENO);
                close(dn);
            } else {
                close(STDIN_FILENO);
                close(STDERR_FILENO);
            }
            execl("/bin/sh", "sh", "-c", buf, (char *)NULL);
            _exit(1);
        }
        split_argv(buf, argv, 256);
        execvp(argv[0], argv);
        _exit(1);
    }
    if (mode == 0 || mode == 1) {
        int status;
        while (waitpid(child, &status, 0) < 0 && errno == EINTR) {}
        return (int)child;
    }
    if (mode == 2) return (int)child;
    if (mode == 3) {
        close(pipe_rw[0]);
        spawn_set_nonblock(pipe_rw[1]);
        spawn_set_cloexec(pipe_rw[1]);
        g_spawn_pipe_fd = pipe_rw[1];
        return (int)child;
    }
    /* mode 4 */
    close(pipe_rw[1]);
    spawn_set_cloexec(pipe_rw[0]);
    g_spawn_pipe_fd = pipe_rw[0];
    return (int)child;
}
