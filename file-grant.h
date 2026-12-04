#ifndef CORUNDUM_FILE_GRANT_H
#define CORUNDUM_FILE_GRANT_H

/* Open a selected regular file for reading. The caller owns the descriptor. */
int corundum_open_selected_file(const char *path);

#endif
