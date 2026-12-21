#define _POSIX_C_SOURCE 200809L
#include <tangstd/file.h>

/* Funcs — file 패키지의 TANGDOWN 호출 함수 (Upload, Download, Delete) */
static const tangine_func_entry entries[] = {
    {"Upload", NULL, tangstd_file_upload, "\n"
                                           "in:\n"
                                           "  key: string\n"
                                           "  body: string\n"
                                           "out:\n"
                                           "  key: string\n"},
    {"Download", NULL, tangstd_file_download, "\n"
                                               "in:\n"
                                               "  key: string\n"
                                               "out:\n"
                                               "  body: string\n"},
    {"Delete", NULL, tangstd_file_delete, "\n"
                                           "in:\n"
                                           "  key: string\n"},
};

const tangine_registry tangstd_file_funcs = {entries, sizeof entries / sizeof entries[0]};
