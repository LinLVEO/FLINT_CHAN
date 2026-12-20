#ifndef FLINT_STAMP_H
#define FLINT_STAMP_H

#include <stddef.h>

void stamp_set_enabled(int enabled);
void stamp_set_sidecar(int enabled);
void stamp_record_source(const char *path, const void *data, size_t size);
const unsigned char *stamp_blob(size_t *size);
int stamp_write(const char *out_path, const void *artifact, size_t artifact_size, int argc, char **argv);

#endif
