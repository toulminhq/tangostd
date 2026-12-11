#define _POSIX_C_SOURCE 200809L
#include "policy_internal.h"

#include <arpa/inet.h>
#include <string.h>

/* net/netip.Addr 대응: 4바이트(IPv4) 또는 16바이트(IPv6) + 영역(zone, IPv6만). */
typedef struct ip_addr {
    int           bits;     /* 32 또는 128 */
    unsigned char b[16];
    const char   *zone;     /* s 안을 가리킨다("" = 없음) */
    size_t        zone_len;
} ip_addr;

/* netip.ParseAddr: ':'가 있으면 IPv6(빈 영역은 오류), '.'가 있으면 IPv4. 그 밖은 오류. */
static bool parse_addr(const char *s, ip_addr *out) {
    memset(out, 0, sizeof *out);
    out->zone = "";
    char host[64];
    if (strchr(s, ':')) {
        const char *pct = strchr(s, '%');
        size_t n = pct ? (size_t)(pct - s) : strlen(s);
        if (n >= sizeof host) return false;
        if (pct) {
            if (pct[1] == '\0') return false;
            out->zone = pct + 1;
            out->zone_len = strlen(pct + 1);
        }
        memcpy(host, s, n);
        host[n] = '\0';
        out->bits = 128;
        return inet_pton(AF_INET6, host, out->b) == 1;
    }
    if (strchr(s, '.')) {
        out->bits = 32;
        return inet_pton(AF_INET, s, out->b) == 1;
    }
    return false;
}

/* Addr.Unmap: IPv4-mapped IPv6(::ffff:a.b.c.d)는 IPv4로(영역은 버린다). */
static void unmap(ip_addr *a) {
    static const unsigned char prefix[12] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff};
    if (a->bits != 128 || memcmp(a->b, prefix, sizeof prefix) != 0) return;
    memmove(a->b, a->b + 12, 4);
    memset(a->b + 4, 0, 12);
    a->bits = 32;
    a->zone = "";
    a->zone_len = 0;
}

bool tangostd__policy_same_ip(const char *a, const char *b) {
    if (!a || !b || a[0] == '\0' || b[0] == '\0') return false;
    ip_addr pa, pb;
    if (!parse_addr(a, &pa) || !parse_addr(b, &pb)) return strcmp(a, b) == 0;
    unmap(&pa);
    unmap(&pb);
    return pa.bits == pb.bits && memcmp(pa.b, pb.b, sizeof pa.b) == 0 && pa.zone_len == pb.zone_len &&
           memcmp(pa.zone, pb.zone, pa.zone_len) == 0;
}
