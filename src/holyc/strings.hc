int hstr_len(const char *s) {
    int i = 0;
    if (!s) return 0;
    while (s[i]) i++;
    return i;
}

int hstr_cmp(const char *a, const char *b) {
    int i = 0;
    if (a == b) return 0;
    if (!a) return -1;
    if (!b) return 1;
    while (a[i] && b[i]) {
        unsigned char ca = (unsigned char)a[i];
        unsigned char cb = (unsigned char)b[i];
        if (ca != cb) return ca - cb;
        i++;
    }
    return (unsigned char)a[i] - (unsigned char)b[i];
}

char *hstr_copy(char *dst, const char *src) {
    int i = 0;
    if (!dst) return dst;
    if (!src) { dst[0] = '\0'; return dst; }
    while (src[i]) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
    return dst;
}
