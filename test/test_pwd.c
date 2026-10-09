// Host unit test for the firmware password code (soniclear_pwd.c).
// Build & run: make -C .. test     (or: cc -I.. ../soniclear_pwd.c test_pwd.c -o t && ./t)
#include "soniclear_pwd.h"
#include <stdio.h>
#include <string.h>

struct vec {
    const char* name;
    uint8_t uid[7];
    const char* mfg;
    uint8_t pwd[4];
};

// Synthetic regression vector (not a real head) - kept in sync with
// soniclear.py --selftest. Guards the CRC16 chain + byte-swap.
static const struct vec vectors[] = {
    {"synthetic",
     {0x04, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06},
     "010203 99Z",
     {0x80, 0xB0, 0x22, 0xC1}},
};

// Cross-check mode (`test_pwd -`): read "UIDHEX<TAB>MFG<TAB>PWDHEX" lines from stdin (produced
// by test/cross_check.py from the Python implementation) and compare each one.
static int cross_check(void) {
    char ln[128];
    int n = 0, fails = 0;
    while(fgets(ln, sizeof(ln), stdin)) {
        char* uid_s = strtok(ln, "\t");
        char* mfg = strtok(NULL, "\t");
        char* pwd_s = strtok(NULL, "\t\r\n");
        if(!uid_s || !mfg || !pwd_s || strlen(uid_s) != 14 || strlen(pwd_s) != 8) {
            printf("bad vector line\n");
            return 1;
        }
        uint8_t uid[7], want[4], out[4];
        for(int i = 0; i < 7; i++) sscanf(uid_s + 2 * i, "%2hhx", &uid[i]);
        for(int i = 0; i < 4; i++) sscanf(pwd_s + 2 * i, "%2hhx", &want[i]);
        soniclear_pwd_compute(uid, (const uint8_t*)mfg, strlen(mfg), out);
        if(memcmp(out, want, 4) != 0) {
            printf("MISMATCH uid=%s mfg='%s' python=%s\n", uid_s, mfg, pwd_s);
            fails++;
        }
        n++;
    }
    printf("cross-check: %d vectors, %d mismatch(es)\n", n, fails);
    return (fails || n == 0) ? 1 : 0;
}

int main(int argc, char** argv) {
    if(argc > 1 && strcmp(argv[1], "-") == 0) return cross_check();
    int fails = 0;
    for(size_t i = 0; i < sizeof(vectors) / sizeof(vectors[0]); i++) {
        const struct vec* v = &vectors[i];
        uint8_t out[4];
        soniclear_pwd_compute(v->uid, (const uint8_t*)v->mfg, strlen(v->mfg), out);
        int ok = memcmp(out, v->pwd, 4) == 0;
        printf(
            "%-10s got %02X%02X%02X%02X  %s\n",
            v->name,
            out[0],
            out[1],
            out[2],
            out[3],
            ok ? "OK" : "FAIL");
        fails += !ok;
    }
    if(fails) {
        printf("%d test(s) FAILED\n", fails);
        return 1;
    }
    printf("all password tests passed\n");
    return 0;
}
