#include "../filesystem.h"
#include "tarfs.h"
#include "../../libc/string.h"
#include "../../libc/stdlib.h"
#include "../../libc/stdio.h"
#include "../../kernel.h"
#include <stdint.h>

// Code adapted from https://wiki.osdev.org/USTAR

unsigned char *archive = NULL;

int oct2bin(unsigned char *str, int size) {
    int n = 0;
    unsigned char *c = str;
    while (size-- > 0) {
        n *= 8;
        n += *c - '0';
        c++;
    }
    return n;
}

static int tarfs_find_file(const char* path, unsigned char** file_data, int* file_size) {
    if (archive == NULL || path == NULL || file_data == NULL || file_size == NULL) {
        return -1;
    }

    size_t path_len = strlen(path);
    if (path_len + 2 > 256) {
        return -1;
    }

    char tarPath[256];
    tarPath[0] = '.';
    strcpy(tarPath + 1, path);

    unsigned char *ptr = archive;
    while (!memcmp(ptr + 257, "ustar", 5)) {
        int filesize = oct2bin(ptr + 0x7c, 11);
        if (!memcmp(ptr, tarPath, strlen(tarPath) + 1)) {
            *file_data = ptr + 512;
            *file_size = filesize;
            return 0;
        }
        ptr += (((filesize + 511) / 512) + 1) * 512;
    }

    return -1;
}

int tarfs_open(const char* path, struct tar_file* out_file) {
    if (out_file == NULL) {
        return -1;
    }

    out_file->data = NULL;
    out_file->size = 0;

    return tarfs_find_file(path, &out_file->data, &out_file->size);
}

int tarfs_read(const struct tar_file* file, char* return_data, int read_length) {
    if (file == NULL || file->data == NULL || return_data == NULL || read_length <= 0) {
        return -1;
    }

    int bytes_to_copy = (file->size < read_length) ? file->size : read_length;
    memcpy(return_data, file->data, bytes_to_copy);
    return bytes_to_copy;
}

int tarfsRead(char* path, char* return_data, int read_length) {
    struct tar_file file;
    if (tarfs_open(path, &file) != 0) {
        return -1;
    }
    return tarfs_read(&file, return_data, read_length);
}


int tarfsWrite(__attribute__ ((unused)) char* path, __attribute__ ((unused)) char* write_data, __attribute__ ((unused))  int write_length) {
    return -1;
}

int init_tarfs() {
    if (module_request.response && module_request.response->module_count > 0) {
        for (uint64_t i = 0; i < module_request.response->module_count; i++ ) {
            if (strcmp(module_request.response->modules[i]->path, "/initramfs.tar") == 0) {
                archive = module_request.response->modules[i]->address;
            }
        }
    }

    if(archive == NULL) {
        return -1;
    }

    struct filesystem* tarfs = malloc(sizeof(struct filesystem));
    strcpy(tarfs->rootPath, "/");
    tarfs->read = tarfsRead;
    tarfs->write = tarfsWrite;

    register_fs(tarfs);
    return 0;
}
