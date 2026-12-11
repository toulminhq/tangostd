#define _POSIX_C_SOURCE 200809L
#include "client_internal.h"

#include <stdbool.h>
#include <string.h>

static bool has(const char *ua, const char *s) { return strstr(ua, s) != NULL; }

/* browserOf: 순서가 중요하다. Edge·Opera·Samsung Internet UA에도 "Chrome/"이 있고, Chrome UA에는 "Safari/"가 있다. */
const char *tangostd__client_browser_of(const char *ua) {
    if (!ua || ua[0] == '\0') return "";
    if (has(ua, "Edg/") || has(ua, "EdgA/") || has(ua, "EdgiOS/")) return "Edge";
    if (has(ua, "OPR/") || has(ua, "Opera")) return "Opera";
    if (has(ua, "SamsungBrowser/")) return "Samsung Internet";
    if (has(ua, "Firefox/") || has(ua, "FxiOS/")) return "Firefox";
    if (has(ua, "CriOS/") || has(ua, "Chrome/") || has(ua, "Chromium/")) return "Chrome";
    if (has(ua, "Safari/") && (has(ua, "Version/") || has(ua, "Mobile/"))) return "Safari";
    if (strncmp(ua, "curl/", 5) == 0) return "curl";
    if (strncmp(ua, "hurl/", 5) == 0) return "Hurl";
    return "";
}

/* osOf: iPad UA에도 "Mac OS X"가 있어 iOS를 macOS보다 먼저 본다. */
const char *tangostd__client_os_of(const char *ua) {
    if (!ua || ua[0] == '\0') return "";
    if (has(ua, "Windows")) return "Windows";
    if (has(ua, "iPhone") || has(ua, "iPad") || has(ua, "iPod")) return "iOS";
    if (has(ua, "Android")) return "Android";
    if (has(ua, "CrOS")) return "ChromeOS";
    if (has(ua, "Macintosh") || has(ua, "Mac OS X")) return "macOS";
    if (has(ua, "Linux")) return "Linux";
    return "";
}

/* deviceOf: tablet, mobile, OS를 알면 desktop, 아니면 "". */
const char *tangostd__client_device_of(const char *ua, const char *os) {
    if (!ua) ua = "";
    if (has(ua, "iPad") || has(ua, "Tablet") || (has(ua, "Android") && !has(ua, "Mobile"))) return "tablet";
    if (has(ua, "iPhone") || has(ua, "iPod") || has(ua, "Mobile")) return "mobile";
    if (os && os[0] != '\0') return "desktop";
    return "";
}
