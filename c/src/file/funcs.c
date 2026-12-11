#define _POSIX_C_SOURCE 200809L
#include <tangostd/file.h>

/* Funcs — file 패키지의 TANGO 호출 함수 (Upload, Download, Delete) */
static const toulmin_func_entry entries[] = {
    {"Upload", NULL, tangostd_file_upload, "\n"
                                           "in:\n"
                                           "  key: string\n"
                                           "  body: string\n"
                                           "out:\n"
                                           "  key: string\n"},
    {"Download", NULL, tangostd_file_download, "\n"
                                               "in:\n"
                                               "  key: string\n"
                                               "out:\n"
                                               "  body: string\n"},
    {"Delete", NULL, tangostd_file_delete, "\n"
                                           "in:\n"
                                           "  key: string\n"},
};

const toulmin_registry tangostd_file_funcs = {entries, sizeof entries / sizeof entries[0]};
