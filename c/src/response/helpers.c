#define _POSIX_C_SOURCE 200809L
#include "response_internal.h"
#include "../internal/internal.h"

#include <stdlib.h>
#include <string.h>

/* 순수 도우미: contentTypeOf, hasDotDot, isRedirectStatus, parseSameSite, %q, optBool, optStrings. */

/* Go mime 내장 표(Go 1.27 builtinTypesLower). 시스템 mime 파일은 읽지 않는다. */
static const struct { const char *ext, *type; } mime_types[] = {
    {".ai", "application/postscript"},
    {".apk", "application/vnd.android.package-archive"},
    {".apng", "image/apng"},
    {".avif", "image/avif"},
    {".bin", "application/octet-stream"},
    {".bmp", "image/bmp"},
    {".com", "application/octet-stream"},
    {".css", "text/css; charset=utf-8"},
    {".csv", "text/csv; charset=utf-8"},
    {".doc", "application/msword"},
    {".docx", "application/vnd.openxmlformats-officedocument.wordprocessingml.document"},
    {".ehtml", "text/html; charset=utf-8"},
    {".eml", "message/rfc822"},
    {".eps", "application/postscript"},
    {".exe", "application/octet-stream"},
    {".flac", "audio/flac"},
    {".gif", "image/gif"},
    {".gz", "application/gzip"},
    {".htm", "text/html; charset=utf-8"},
    {".html", "text/html; charset=utf-8"},
    {".ico", "image/vnd.microsoft.icon"},
    {".ics", "text/calendar; charset=utf-8"},
    {".jfif", "image/jpeg"},
    {".jpeg", "image/jpeg"},
    {".jpg", "image/jpeg"},
    {".js", "text/javascript; charset=utf-8"},
    {".json", "application/json"},
    {".m4a", "audio/mp4"},
    {".mjs", "text/javascript; charset=utf-8"},
    {".mp3", "audio/mpeg"},
    {".mp4", "video/mp4"},
    {".oga", "audio/ogg"},
    {".ogg", "audio/ogg"},
    {".ogv", "video/ogg"},
    {".opus", "audio/ogg"},
    {".pdf", "application/pdf"},
    {".pjp", "image/jpeg"},
    {".pjpeg", "image/jpeg"},
    {".png", "image/png"},
    {".ppt", "application/vnd.ms-powerpoint"},
    {".pptx", "application/vnd.openxmlformats-officedocument.presentationml.presentation"},
    {".ps", "application/postscript"},
    {".rdf", "application/rdf+xml"},
    {".rtf", "application/rtf"},
    {".shtml", "text/html; charset=utf-8"},
    {".svg", "image/svg+xml"},
    {".text", "text/plain; charset=utf-8"},
    {".tif", "image/tiff"},
    {".tiff", "image/tiff"},
    {".txt", "text/plain; charset=utf-8"},
    {".vtt", "text/vtt; charset=utf-8"},
    {".wasm", "application/wasm"},
    {".wav", "audio/wav"},
    {".weba", "audio/webm"},
    {".webm", "video/webm"},
    {".webp", "image/webp"},
    {".xbl", "text/xml; charset=utf-8"},
    {".xbm", "image/x-xbitmap"},
    {".xht", "application/xhtml+xml"},
    {".xhtml", "application/xhtml+xml"},
    {".xls", "application/vnd.ms-excel"},
    {".xlsx", "application/vnd.openxmlformats-officedocument.spreadsheetml.sheet"},
    {".xml", "text/xml; charset=utf-8"},
    {".xsl", "text/xml; charset=utf-8"},
    {".zip", "application/zip"},
};

/* filepath.Ext: 마지막 '/' 뒤의 마지막 '.'부터 */
static const char *path_ext(const char *name) {
    for (size_t i = strlen(name); i > 0; i--) {
        if (name[i - 1] == '/') break;
        if (name[i - 1] == '.') return name + i - 1;
    }
    return "";
}

static const char *mime_lookup(const char *ext) {
    for (size_t i = 0; i < sizeof mime_types / sizeof mime_types[0]; i++)
        if (strcmp(mime_types[i].ext, ext) == 0) return mime_types[i].type;
    return NULL;
}

const char *tangostd__response_content_type_of(const char *name) {
    const char *ext = path_ext(name ? name : "");
    if (*ext) {
        const char *t = mime_lookup(ext);
        if (t) return t;
        char lower[32];
        size_t n = strlen(ext);
        if (n < sizeof lower) {
            for (size_t i = 0; i <= n; i++) {
                char c = ext[i];
                lower[i] = (c >= 'A' && c <= 'Z') ? (char)(c + 32) : c;
            }
            t = mime_lookup(lower);
            if (t) return t;
        }
    }
    return "application/octet-stream";
}

bool tangostd__response_has_dot_dot(const char *p) {
    const char *start = p;
    for (const char *s = p;; s++) {
        if (*s == '/' || *s == '\\' || *s == '\0') {
            if (s - start == 2 && start[0] == '.' && start[1] == '.') return true;
            if (*s == '\0') return false;
            start = s + 1;
        }
    }
}

bool tangostd__response_is_redirect_status(int64_t s) {
    return s == 301 || s == 302 || s == 303 || s == 307 || s == 308;
}

char *tangostd__response_quote(const char *s) {
    /* strconv.Quote의 ASCII 부분: \" \\ \a\b\f\n\r\t\v, 그 밖 제어 글자는 \xNN. UTF-8 바이트는 그대로. */
    tangostd__buf b = {0};
    tangostd__buf_putc(&b, '"');
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
        const char *esc = NULL;
        switch (*p) {
        case '"': esc = "\\\""; break;
        case '\\': esc = "\\\\"; break;
        case '\a': esc = "\\a"; break;
        case '\b': esc = "\\b"; break;
        case '\f': esc = "\\f"; break;
        case '\n': esc = "\\n"; break;
        case '\r': esc = "\\r"; break;
        case '\t': esc = "\\t"; break;
        case '\v': esc = "\\v"; break;
        default: break;
        }
        if (esc) tangostd__buf_puts(&b, esc);
        else if (*p < 0x20 || *p == 0x7f) tangostd__buf_printf(&b, "\\x%02x", *p);
        else tangostd__buf_putc(&b, (char)*p);
    }
    tangostd__buf_putc(&b, '"');
    return tangostd__buf_take(&b);
}

toulmin_error *tangostd__response_parse_same_site(const char *s, int *out) {
    *out = 0;
    size_t n = strlen(s);
    char *l = malloc(n + 1);
    if (!l) return toulmin_errorf("out of memory");
    for (size_t i = 0; i <= n; i++) l[i] = (s[i] >= 'A' && s[i] <= 'Z') ? (char)(s[i] + 32) : s[i];
    toulmin_error *e = NULL;
    if (l[0] == '\0' || strcmp(l, "lax") == 0) {
        *out = TANGOSTD_RESPONSE_SAME_SITE_LAX_MODE;
    } else if (strcmp(l, "strict") == 0) {
        *out = TANGOSTD_RESPONSE_SAME_SITE_STRICT_MODE;
    } else if (strcmp(l, "none") == 0) {
        *out = TANGOSTD_RESPONSE_SAME_SITE_NONE_MODE;
    } else {
        char *q = tangostd__response_quote(s);
        e = toulmin_errorf("response: Cookie: same-site %s is not lax, strict or none", q ? q : s);
        free(q);
    }
    free(l);
    return e;
}

toulmin_error *tangostd__response_opt_bool(toulmin_context *ctx, toulmin_spec *const *specs, size_t n,
                                           const char *name, bool def, bool *out) {
    toulmin_value *v = NULL;
    if (!toulmin_specs_get(ctx, specs, n, name, &v)) {
        *out = def;
        return NULL;
    }
    toulmin_value_release(v);
    return tangostd__opt_bool(ctx, specs, n, name, out);
}

toulmin_error *tangostd__response_opt_strings(toulmin_context *ctx, toulmin_spec *const *specs, size_t n,
                                              const char *const *names, size_t k, char **out) {
    for (size_t i = 0; i < k; i++) out[i] = NULL;
    for (size_t i = 0; i < k; i++) {
        toulmin_error *e = tangostd__opt_string(ctx, specs, n, names[i], &out[i]);
        if (e) {
            for (size_t j = 0; j < k; j++) { free(out[j]); out[j] = NULL; }
            return e;
        }
    }
    return NULL;
}
