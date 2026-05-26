# ifndef WEBPAGE_SERVER_H
# define WEBPAGE_SERVER_H

void purge();
void forceStop();
void mix(int recipe_idx);
void webpageServerBegin(const char* wifiSsid, const char* wifiPassword);
void webpageServerLoop();

# endif  // WEBPAGE_SERVER_H