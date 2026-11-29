#include "auth.h"
#include "../kernel/lib/kstring.h"

static UserAccount g_active_user;

static const uint32_t k256[64] = {
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
};

static inline uint32_t rotr(uint32_t x, uint32_t n) { return (x >> n) | (x << (32 - n)); }

void zeno_sha256_salted(const char* salt, const char* password, char out_hex[65]) {
    uint8_t msg[128];
    k_memset(msg, 0, sizeof(msg));

    size_t pos = 0;
    while (salt && *salt && pos < 50) msg[pos++] = (uint8_t)(*salt++);
    msg[pos++] = ':';
    while (password && *password && pos < 110) msg[pos++] = (uint8_t)(*password++);

    uint64_t bit_len = (uint64_t)pos * 8ULL;
    msg[pos++] = 0x80;

    /* Single-block (<=55 bytes) or two-block padding */
    int blocks = (pos <= 56) ? 1 : 2;
    size_t len_off = (size_t)(blocks * 64 - 8);
    for (int i = 0; i < 8; i++) {
        msg[len_off + (size_t)i] = (uint8_t)((bit_len >> ((7 - i) * 8)) & 0xFF);
    }

    uint32_t h[8] = {
        0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,
        0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19
    };

    for (int blk = 0; blk < blocks; blk++) {
        uint32_t w[64];
        const uint8_t* b = &msg[blk * 64];
        for (int i = 0; i < 16; i++) {
            w[i] = ((uint32_t)b[i*4] << 24) | ((uint32_t)b[i*4+1] << 16) |
                   ((uint32_t)b[i*4+2] << 8) | (uint32_t)b[i*4+3];
        }
        for (int i = 16; i < 64; i++) {
            uint32_t s0 = rotr(w[i-15], 7) ^ rotr(w[i-15], 18) ^ (w[i-15] >> 3);
            uint32_t s1 = rotr(w[i-2], 17) ^ rotr(w[i-2], 19) ^ (w[i-2] >> 10);
            w[i] = w[i-16] + s0 + w[i-7] + s1;
        }
        uint32_t a=h[0], c_b=h[1], c=h[2], d=h[3], e=h[4], f=h[5], g=h[6], hh=h[7];
        for (int i = 0; i < 64; i++) {
            uint32_t S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
            uint32_t ch = (e & f) ^ ((~e) & g);
            uint32_t t1 = hh + S1 + ch + k256[i] + w[i];
            uint32_t S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
            uint32_t maj = (a & c_b) ^ (a & c) ^ (c_b & c);
            uint32_t t2 = S0 + maj;
            hh = g; g = f; f = e; e = d + t1;
            d = c; c = c_b; c_b = a; a = t1 + t2;
        }
        h[0]+=a; h[1]+=c_b; h[2]+=c; h[3]+=d; h[4]+=e; h[5]+=f; h[6]+=g; h[7]+=hh;
    }

    static const char hex[] = "0123456789abcdef";
    for (int i = 0; i < 8; i++) {
        for (int n = 0; n < 8; n++) {
            out_hex[i * 8 + n] = hex[(h[i] >> ((7 - n) * 4)) & 0xF];
        }
    }
    out_hex[64] = 0;
}

int auth_validate_email(const char* email) {
    if (!email) return 0;
    int at_pos = -1, dot_after = -1, len = 0;
    while (email[len]) {
        if (email[len] == ' ') return 0;
        if (email[len] == '@') {
            if (at_pos != -1) return 0;
            at_pos = len;
        }
        if (email[len] == '.' && at_pos != -1 && len > at_pos + 1) {
            dot_after = len;
        }
        len++;
    }
    return (at_pos >= 1 && dot_after > at_pos + 1 && dot_after < len - 1);
}

int auth_validate_account(const char* name, const char* email, const char* device,
                          const char* pass, const char* confirm, char* err_out, int err_max) {
    if (k_strlen(name) < 2) {
        k_strcpy(err_out, "Full Name is required (min 2 chars).", (size_t)err_max);
        return 0;
    }
    if (!auth_validate_email(email)) {
        k_strcpy(err_out, "Enter a valid email (e.g. user@domain.com).", (size_t)err_max);
        return 0;
    }
    if (k_strlen(device) < 2) {
        k_strcpy(err_out, "Device Name is required.", (size_t)err_max);
        return 0;
    }
    if (k_strlen(pass) < 4) {
        k_strcpy(err_out, "Password must be at least 4 characters.", (size_t)err_max);
        return 0;
    }
    if (k_strcmp(pass, confirm) != 0) {
        k_strcpy(err_out, "Passwords do not match.", (size_t)err_max);
        return 0;
    }
    err_out[0] = 0;
    return 1;
}

int auth_create_account(const char* name, const char* email, const char* device,
                        const char* pass, int avatar_idx) {
    g_active_user.valid = 1;
    k_strcpy(g_active_user.full_name, name, sizeof(g_active_user.full_name));
    k_strcpy(g_active_user.email, email, sizeof(g_active_user.email));
    k_strcpy(g_active_user.device_name, device, sizeof(g_active_user.device_name));
    g_active_user.avatar_hue_idx = avatar_idx;
    zeno_sha256_salted(device, pass, g_active_user.password_hash_hex);
    return 1;
}

const UserAccount* auth_get_active_user(void) {
    return &g_active_user;
}
