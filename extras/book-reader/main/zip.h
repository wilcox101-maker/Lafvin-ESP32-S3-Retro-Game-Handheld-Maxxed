#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// The files in a ZIP archive, which is what an EPUB is
typedef struct zip zip_t;

zip_t *zip_open(const char *path, const char **error);
void zip_close(zip_t *zip);
int zip_find(const zip_t *zip, const char *name);           // number of the file, -1: not there
uint32_t zip_size(const zip_t *zip, int file);              // unpacked
char *zip_read(zip_t *zip, int file, size_t max, size_t *size); // the whole file with a 0 behind it, NULL: broken or too large
