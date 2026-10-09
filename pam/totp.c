#define _GNU_SOURCE

#include <errno.h>
#include <fcntl.h>
#include <grp.h>
#include <pwd.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <syslog.h>
#include <time.h>
#include <stddef.h>
#include <unistd.h>

#include <json-c/json.h>
#include <cotp.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/un.h>

#define CONFIG_FILE "/etc/otp-secrets.json"

#ifndef COTP_SHA1
#define COTP_SHA1 SHA1
#endif

static bool verify_totp(const char *secret, const char *token) {
    cotp_error_t err;
    char *generated = get_totp(secret, 6, 30, COTP_SHA1, &err);
    if (!generated) {
        return false;
    }
    return strncmp(token, generated, 6) == 0;
}

static struct json_object *load_config(void) {
    struct stat stat_buffer;

    if (stat(CONFIG_FILE, &stat_buffer) != 0) {
        syslog(LOG_ERR, "cannot stat %s: %s", CONFIG_FILE, strerror(errno));
        return NULL;
    }

    if (stat_buffer.st_uid != 0) {
        syslog(LOG_ERR, "%s is not owned by root", CONFIG_FILE);
        return NULL;
    }

    if ((stat_buffer.st_mode & 077) != 0) {
        syslog(LOG_ERR, "%s has unsafe permissions: %o", CONFIG_FILE,
               stat_buffer.st_mode & 0777);
        return NULL;
    }

    struct json_object *config = json_object_from_file(CONFIG_FILE);

    if (config == NULL) {
        syslog(LOG_ERR, "failed to parse %s", CONFIG_FILE);
        return NULL;
    }

    if (!json_object_is_type(config, json_type_object)) {
        syslog(LOG_ERR, "%s must contain a JSON object", CONFIG_FILE);

        json_object_put(config);
        return NULL;
    }

    return config;
}

static bool user_in_group(const char *user, const char *group_name) {
    struct group *group = getgrnam(group_name);

    if (group == NULL)
        return false;

    for (char **member = group->gr_mem; member != NULL && *member != NULL;
         member++) {
        if (strcmp(*member, user) == 0)
            return true;
    }

    return false;
}

static const char *find_secret(struct json_object *config, const char *user) {
    struct json_object *secret = NULL;

    if (json_object_object_get_ex(config, user, &secret)) {
        if (json_object_is_type(secret, json_type_string)) {
            return json_object_get_string(secret);
        }

        return NULL;
    }

    struct json_object_iter iterator;

    json_object_object_foreachC(config, iterator) {
        const char *key = iterator.key;

        if (key[0] != '@')
            continue;

        if (key[1] == '\0')
            continue;

        if (!json_object_is_type(iterator.val, json_type_string)) {
            continue;
        }

        if (user_in_group(user, key + 1)) {
            return json_object_get_string(iterator.val);
        }
    }

    return NULL;
}

static int verify_request(const char *user, const char *token) {

    struct json_object *config = load_config();

    if (config == NULL) {
        syslog(LOG_ERR, "invalid config %s", CONFIG_FILE);
        return 1;
    }

    const char *secret = find_secret(config, user);

    if (secret == NULL) {
        syslog(LOG_ERR, "secret not found for user: %s", user);
        json_object_put(config);
        return 1;
    }

    bool valid = verify_totp(secret, token);

    json_object_put(config);

    if (valid) {
        syslog(LOG_ERR, "totp verification success: %s", user);
        return 0;
    }

    syslog(LOG_ERR, "totp verification failed: %s", user);
    return 1;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        syslog(LOG_ERR, "wrong arguments: %d",argc);
        return 1;
    }
    uid_t uid = seteuid(0);
    if (uid != 0){
        syslog(LOG_ERR, "setuid failed: suid missing or permission denied. %d", uid);
        return 1;
    }
    char pass[6];
    read(STDIN_FILENO, pass, 6);
    return verify_request(argv[1], pass);
}
