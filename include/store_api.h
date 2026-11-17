#ifndef STORE_API_H
#define STORE_API_H

int place_get(int id, char *out_owner, int ocap, char *out_name, int ncap, char *out_addr, int acap);
int friends_are_accepted(const char *a, const char *b);

#endif
