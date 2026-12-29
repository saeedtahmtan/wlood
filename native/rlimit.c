/* RLIMIT_NOFILE get/set shim for labwc fd-util.c port.
 * ABI (Blood FFI slices are (ptr,len) pairs):
 *   wlood_rlimit_get_nofile(u64 *cur, ulong cur_len,
 *                           u64 *max, ulong max_len) -> 1 ok
 *   wlood_rlimit_set_nofile(u64 cur, u64 max) -> 1 ok
 */
#include <sys/resource.h>
#include <stdint.h>

int wlood_rlimit_get_nofile(unsigned long *cur, unsigned long cur_len,
                            unsigned long *max, unsigned long max_len) {
    struct rlimit rl;
    if (!cur || !max || cur_len < 1 || max_len < 1) return 0;
    if (getrlimit(RLIMIT_NOFILE, &rl) != 0) return 0;
    *cur = (unsigned long)rl.rlim_cur;
    *max = (unsigned long)rl.rlim_max;
    return 1;
}

int wlood_rlimit_set_nofile(unsigned long cur, unsigned long max) {
    struct rlimit rl;
    rl.rlim_cur = cur;
    rl.rlim_max = max;
    return setrlimit(RLIMIT_NOFILE, &rl) == 0;
}
