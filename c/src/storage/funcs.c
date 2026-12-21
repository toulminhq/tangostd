#define _POSIX_C_SOURCE 200809L
#include <tangstd/storage.h>

static const tangine_func_entry entries[] = {
    {"UploadFile", NULL, tangstd_storage_upload_file, "\nin:\n  bucket: string\n  key: string\n  data: \"[]byte\"\n  content-type: string\n  endpoint: string\n  region: string\nout:\n  url: string\n"},
    {"DeleteFile", NULL, tangstd_storage_delete_file, "\nin:\n  bucket: string\n  key: string\n  endpoint: string\n  region: string\n"},
    {"PresignURL", NULL, tangstd_storage_presign_url, "\nin:\n  bucket: string\n  key: string\n  expires-in: int64\n  endpoint: string\n  region: string\nout:\n  url: string\n"},
};

const tangine_registry tangstd_storage_funcs = {entries, sizeof entries / sizeof entries[0]};
