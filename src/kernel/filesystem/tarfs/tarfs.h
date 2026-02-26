#pragma once

#ifdef __cplusplus
extern "C" {
#endif

struct tar_file {
    unsigned char* data;
    int size;
};

extern unsigned char *archive;

int tarfs_open(const char* path, struct tar_file* out_file);
int tarfs_read(const struct tar_file* file, char* return_data, int read_length);
int init_tarfs();

#ifdef __cplusplus
}
#endif
