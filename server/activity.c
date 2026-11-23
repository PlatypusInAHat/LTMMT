#include "activity.h"
#include "storage.h"
#include "util.h"
#include <stdio.h>

void activity_log(const char *user, const char *action, const char *detail) {
    FILE *f;
    if (fopen_s(&f, ACTIVITY_FILE, "ab") != 0 || !f) return;
    char ts[32];
    util_now_iso(ts, sizeof(ts));
    fprintf(f, "%s|%s|%s|%s\n", ts, user ? user : "-", action ? action : "-", detail ? detail : "");
    fclose(f);
}
