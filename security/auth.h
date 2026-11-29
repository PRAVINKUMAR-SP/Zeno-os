#ifndef ZENO_AUTH_H
#define ZENO_AUTH_H

#include <stdint.h>

typedef struct {
    int  valid;
    char full_name[48];
    char email[64];
    char device_name[40];
    char password_hash_hex[65]; /* Salted SHA-256 hex */
    int  avatar_hue_idx;        /* 0=Cyan, 1=Purple, 2=Dual */
} UserAccount;

void zeno_sha256_salted(const char* salt, const char* password, char out_hex[65]);
int  auth_validate_email(const char* email);
int  auth_validate_account(const char* name, const char* email, const char* device,
                           const char* pass, const char* confirm, char* err_out, int err_max);
int  auth_create_account(const char* name, const char* email, const char* device,
                         const char* pass, int avatar_idx);
const UserAccount* auth_get_active_user(void);

#endif
