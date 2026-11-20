#include "storage.h"
#include <windows.h>
#include <stdio.h>
#include <string.h>

int storage_init(void) {
    CreateDirectoryA(DATA_DIR, NULL);
    FILE *f;
    const char *files[] = { USERS_FILE, PLACES_FILE, FRIENDS_FILE, TAGS_FILE, ACTIVITY_FILE };
    for (int i = 0; i < 5; i++) {
        if (fopen_s(&f, files[i], "ab") == 0 && f) fclose(f);
    }
    return 0;
}

int places_next_id(void) {
    FILE *f;
    if (fopen_s(&f, PLACES_FILE, "rb") != 0 || !f) return 1;
    int maxid = 0;
    char line[2048];
    while (fgets(line, sizeof(line), f)) {
        int id = atoi(line);
        if (id > maxid) maxid = id;
    }
    fclose(f);
    return maxid + 1;
}
