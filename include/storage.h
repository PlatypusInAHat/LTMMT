#ifndef STORAGE_H
#define STORAGE_H

#define DATA_DIR "data"
#define USERS_FILE "data/users.txt"
#define PLACES_FILE "data/places.txt"
#define FRIENDS_FILE "data/friends.txt"
#define TAGS_FILE "data/tags.txt"
#define ACTIVITY_FILE "data/activity.log"

int storage_init(void);
int places_next_id(void);

#endif
