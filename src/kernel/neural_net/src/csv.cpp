#include "csv.hpp"
#include <kernel/filesystem/tarfs/tarfs.h>
#include <kernel/libc/stdlib.h>

static int is_space(char c) {
    return c == ' ' || c == '\t' || c == '\r';
}

static int is_digit(char c) {
    return c >= '0' && c <= '9';
}

static int line_looks_numeric(const char* start, const char* end) {
    while (start < end && is_space(*start)) {
        ++start;
    }
    if (start >= end) {
        return 0;
    }

    char c = *start;
    return is_digit(c) || c == '-' || c == '+' || c == '.';
}

static float parse_float_token(const char* start, const char* end) {
    while (start < end && is_space(*start)) {
        ++start;
    }
    while (end > start && is_space(end[-1])) {
        --end;
    }
    if (start >= end) {
        return 0.0f;
    }

    float sign = 1.0f;
    if (*start == '-') {
        sign = -1.0f;
        ++start;
    } else if (*start == '+') {
        ++start;
    }

    float int_part = 0.0f;
    int seen_digit = 0;
    while (start < end && is_digit(*start)) {
        int_part = int_part * 10.0f + (float)(*start - '0');
        ++start;
        seen_digit = 1;
    }

    float frac_part = 0.0f;
    float frac_scale = 1.0f;
    if (start < end && *start == '.') {
        ++start;
        while (start < end && is_digit(*start)) {
            frac_part = frac_part * 10.0f + (float)(*start - '0');
            frac_scale *= 10.0f;
            ++start;
            seen_digit = 1;
        }
    }

    if (!seen_digit) {
        return 0.0f;
    }

    float value = int_part + (frac_part / frac_scale);

    if (start < end && (*start == 'e' || *start == 'E')) {
        ++start;
        int exp_sign = 1;
        if (start < end && *start == '-') {
            exp_sign = -1;
            ++start;
        } else if (start < end && *start == '+') {
            ++start;
        }

        int exp = 0;
        while (start < end && is_digit(*start)) {
            exp = exp * 10 + (*start - '0');
            ++start;
        }

        for (int i = 0; i < exp; ++i) {
            value = (exp_sign > 0) ? (value * 10.0f) : (value * 0.1f);
        }
    }

    return sign * value;
}

tensor load_csv(const char* path, int normalize_255) {
    tensor result;
    if (path == NULL) {
        return result;
    }

    struct tar_file file;
    if (tarfs_open(path, &file) != 0 || file.size <= 0) {
        return result;
    }

    char* content = (char*)malloc((size_t)file.size + 1U);
    if (content == NULL) {
        return result;
    }

    int bytes_read = tarfs_read(&file, content, file.size);
    if (bytes_read <= 0) {
        free(content);
        return result;
    }
    content[bytes_read] = '\0';

    int rows = 0;
    int cols = 0;
    int first_non_empty_checked = 0;

    const char* cursor = content;
    while (*cursor != '\0') {
        const char* line_start = cursor;
        while (*cursor != '\0' && *cursor != '\n') {
            ++cursor;
        }
        const char* line_end = cursor;
        if (*cursor == '\n') {
            ++cursor;
        }

        while (line_end > line_start && is_space(line_end[-1])) {
            --line_end;
        }
        while (line_start < line_end && is_space(*line_start)) {
            ++line_start;
        }
        if (line_start >= line_end) {
            continue;
        }

        if (!first_non_empty_checked) {
            first_non_empty_checked = 1;
            if (!line_looks_numeric(line_start, line_end)) {
                continue;
            }
        }

        int current_cols = 1;
        for (const char* p = line_start; p < line_end; ++p) {
            if (*p == ',') {
                ++current_cols;
            }
        }
        if (rows == 0) {
            cols = current_cols;
        }
        ++rows;
    }

    if (rows <= 0 || cols <= 0) {
        free(content);
        return result;
    }

    result.init(rows, cols, 0.0f);

    cursor = content;
    first_non_empty_checked = 0;
    int row = 0;

    while (*cursor != '\0' && row < rows) {
        const char* line_start = cursor;
        while (*cursor != '\0' && *cursor != '\n') {
            ++cursor;
        }
        const char* line_end = cursor;
        if (*cursor == '\n') {
            ++cursor;
        }

        while (line_end > line_start && is_space(line_end[-1])) {
            --line_end;
        }
        while (line_start < line_end && is_space(*line_start)) {
            ++line_start;
        }
        if (line_start >= line_end) {
            continue;
        }

        if (!first_non_empty_checked) {
            first_non_empty_checked = 1;
            if (!line_looks_numeric(line_start, line_end)) {
                continue;
            }
        }

        int col = 0;
        const char* token_start = line_start;
        for (const char* p = line_start; ; ++p) {
            if (p == line_end || *p == ',') {
                if (col < cols) {
                    float value = parse_float_token(token_start, p);
                    if (normalize_255) {
                        value *= (1.0f / 255.0f);
                    }
                    result[row, col] = value;
                }
                ++col;
                if (p == line_end) {
                    break;
                }
                token_start = p + 1;
            }
        }

        ++row;
    }

    free(content);
    return result;
}
