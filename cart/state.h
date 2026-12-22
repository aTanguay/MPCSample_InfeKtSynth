// SPDX-License-Identifier: AGPL-3.0-only
#include "config.h"
// Each instrument supplies N and the portable patch's min/max table.
static int cart_parse(const char *s, int *values, int *user) {
    if (strncmp(s, CART_MAGIC, 4))
        return 0;
    s += 4;
    for (int i = 0; i < N; i++) {
        if (*s != ' ' || s[1] < '0' || s[1] > '9')
            return 0;
        char *end;
        long x = strtol(s + 1, &end, 10);
        if (x < mins[i] || x > maxs[i])
            return 0;
        values[i] = x;
        s = end;
    }
    *user = 0;
    if (s[0] == ' ' && s[1] == 'U') {
        char *end;
        long x = strtol(s + 2, &end, 10);
        if (x < 1 || x > CART_SIZE)
            return 0;
        *user = x;
        s = end;
    }
    return !*s;
}
