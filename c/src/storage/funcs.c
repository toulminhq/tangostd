#define _POSIX_C_SOURCE 200809L
#include <tangostd/storage.h>

static const toulmin_func_entry entries[] = {
    {"UploadFile", NULL, tangostd_storage_upload_file, "\nin:\n  bucket: string\n  key: string\n  data: \"[]byte\"\n  content-type: string\n  endpoint: string\n  region: string\nout:\n  url: string\n"},
    {"DeleteFile", NULL, tangostd_storage_delete_file, "\nin:\n  bucket: string\n  key: string\n  endpoint: string\n  region: string\n"},
    {"PresignURL", NULL, tangostd_storage_presign_url, "\nin:\n  bucket: string\n  key: string\n  expires-in: int64\n  endpoint: string\n  region: string\nout:\n  url: string\n"},
};

const toulmin_registry tangostd_storage_funcs = {entries, sizeof entries / sizeof entries[0]};
