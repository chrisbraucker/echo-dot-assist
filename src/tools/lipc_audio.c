#include <dlfcn.h>
#include <errno.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static const struct { const char *service, *name; int min, max, writable, string; } properties[] = {
    { "com.doppler.audiod", "MainVolume", 0, 100, 1, 0 },
    { "com.doppler.audiod", "TTSVolume", 0, 100, 1, 0 },
    { "com.doppler.audiod", "Mute", 0, 1, 1, 0 },
    { "com.doppler.audiod", "AllowMic", 0, 1, 0, 0 },
    { "com.doppler.audiod", "SilenceMic", 0, 1, 0, 0 },
    { "com.doppler.audiod", "OutputDevice", 0, 0, 0, 1 },
    { "com.doppler.lasp", "LASP_CMD_GET_ASP_DEBUG_INFO", 0, 0, 0, 1 },
    { "com.doppler.lasp", "LASP_CMD_GET_USER_EQ_INFO", 0, 0, 0, 1 },
    { "com.doppler.lasp", "LASP_CMD_SET_LISTENING_MODE", 0, 1, 1, 0 },
    { "com.doppler.lasp", "LASP_CMD_NOTIFY_ASR_STREAM_STOPPED", 1, 1, 1, 0 },
};

static int property_index(const char *name)
{
    for (size_t i = 0; i < sizeof properties / sizeof *properties; i++)
        if (!strcmp(name, properties[i].name)) return (int)i;
    return -1;
}

static int listening_state(void *client, int (*get_string)(void *, const char *, const char *, char **),
                           void (*free_string)(char *), int *state)
{
    char *json = NULL, *field, *colon;
    int rc = get_string(client, "com.doppler.lasp", "LASP_CMD_GET_ASP_DEBUG_INFO", &json);
    if (rc || !json) { if (json) free_string(json); return rc ? rc : -1; }
    field = strstr(json, "\"InListeningMode\"");
    colon = field ? strchr(field, ':') : NULL;
    if (colon) {
        colon++;
        while (isspace((unsigned char)*colon)) colon++;
        if (!strncmp(colon, "true", 4)) *state = 1;
        else if (!strncmp(colon, "false", 5)) *state = 0;
        else rc = -1;
    } else rc = -1;
    free_string(json);
    return rc;
}

static int wait_listening_state(void *client, int (*get_string)(void *, const char *, const char *, char **),
                                void (*free_string)(char *), int expected)
{
    for (int i = 0; i < 20; i++) {
        int state;
        if (!listening_state(client, get_string, free_string, &state) && state == expected) return 1;
        usleep(50000);
    }
    return 0;
}

static int test_lasp_listening_mode(void *client, int (*get_string)(void *, const char *, const char *, char **),
                                   void (*free_string)(char *), int (*set_int)(void *, const char *, const char *, int))
{
    int baseline = -1, set_on = 0, set_off = 0, restored = 0;
    int rc = listening_state(client, get_string, free_string, &baseline);
    if (rc) return 1;
    if (baseline) {
        fprintf(stderr, "lipc-audio: refusing listening-state test while AFE is already listening\n");
        return 2;
    }
    if (!set_int(client, "com.doppler.lasp", "LASP_CMD_SET_LISTENING_MODE", 1))
        set_on = wait_listening_state(client, get_string, free_string, 1);
    if (set_on && !set_int(client, "com.doppler.lasp", "LASP_CMD_SET_LISTENING_MODE", 0))
        set_off = wait_listening_state(client, get_string, free_string, 0);
    if (listening_state(client, get_string, free_string, &rc) || rc != baseline) {
        set_int(client, "com.doppler.lasp", "LASP_CMD_SET_LISTENING_MODE", baseline);
        restored = wait_listening_state(client, get_string, free_string, baseline);
    } else restored = 1;
    printf("{\"baseline_in_listening_mode\":%s,\"set_listening_on_seen\":%s,\"set_listening_off_seen\":%s,\"restored_to_baseline\":%s}\n",
           baseline ? "true" : "false", set_on ? "true" : "false", set_off ? "true" : "false",
           restored ? "true" : "false");
    return set_on && set_off && restored ? 0 : 1;
}

static int parse_value(const char *text, int max, int *value)
{
    char *end;
    long n;
    errno = 0;
    n = strtol(text, &end, 10);
    if (errno || end == text || *end || n < 0 || n > max) return -1;
    *value = (int)n;
    return 0;
}

int main(int argc, char **argv)
{
    void *lib, *client;
    void *(*open_client)(void);
    void (*close_client)(void *);
    int (*get_int)(void *, const char *, const char *, int *);
    int (*set_int)(void *, const char *, const char *, int);
    int (*get_string)(void *, const char *, const char *, char **);
    void (*free_string)(char *);
    char *string_value = NULL;
    int test_listening, property_string;
    int index, rc, value;

    test_listening = argc == 2 && !strcmp(argv[1], "test-lasp-listening-mode");
    if (!test_listening && !((argc == 3 && !strcmp(argv[1], "get")) ||
                             (argc == 4 && !strcmp(argv[1], "set")))) {
        fprintf(stderr, "usage: lipc-audio get PROPERTY | set PROPERTY VALUE | test-lasp-listening-mode\n");
        return 2;
    }
    index = test_listening ? -1 : property_index(argv[2]);
    if (!test_listening && index < 0) {
        fprintf(stderr, "lipc-audio: unsupported property %s\n", argv[2]);
        return 2;
    }
    property_string = !test_listening && properties[index].string;
    if (!test_listening && !strcmp(argv[1], "set") && !properties[index].writable) {
        fprintf(stderr, "lipc-audio: %s is read-only in this diagnostic\n", argv[2]);
        return 2;
    }
    if (!test_listening && !strcmp(argv[1], "set") &&
        (property_string || parse_value(argv[3], properties[index].max, &value) || value < properties[index].min)) {
        fprintf(stderr, "lipc-audio: %s accepts integer values from %d to %d\n",
                argv[2], properties[index].min, properties[index].max);
        return 2;
    }

    lib = dlopen("liblipc.so", RTLD_NOW);
    if (!lib) {
        fprintf(stderr, "lipc-audio: cannot load liblipc.so: %s\n", dlerror());
        return 1;
    }
    *(void **)&open_client = dlsym(lib, "LipcOpenNoName");
    *(void **)&close_client = dlsym(lib, "LipcClose");
    *(void **)&get_int = dlsym(lib, "LipcGetIntProperty");
    *(void **)&set_int = dlsym(lib, "LipcSetIntProperty");
    *(void **)&get_string = dlsym(lib, "LipcGetStringProperty");
    *(void **)&free_string = dlsym(lib, "LipcFreeString");
    if (!open_client || !get_int || !set_int) {
        fprintf(stderr, "lipc-audio: liblipc.so is missing a required property symbol\n");
        dlclose(lib);
        return 1;
    }
    if ((property_string || test_listening) && (!get_string || !free_string)) {
        fprintf(stderr, "lipc-audio: liblipc.so is missing a required string-property symbol\n");
        dlclose(lib);
        return 1;
    }
    client = open_client();
    if (!client) {
        fprintf(stderr, "lipc-audio: LipcOpenNoName failed\n");
        dlclose(lib);
        return 1;
    }

    if (test_listening) {
        rc = test_lasp_listening_mode(client, get_string, free_string, set_int);
    } else if (property_string) {
        rc = get_string(client, properties[index].service, properties[index].name, &string_value);
        if (!rc && string_value) printf("%s=%s rc=0\n", argv[2], string_value);
        else {
            if (!rc) rc = -1;
            fprintf(stderr, "lipc-audio: get %s failed (%d)\n", argv[2], rc);
        }
        if (string_value) free_string(string_value);
    } else if (!strcmp(argv[1], "get")) {
        rc = get_int(client, properties[index].service, properties[index].name, &value);
        if (!rc) printf("%s=%d rc=0\n", properties[index].name, value);
        else fprintf(stderr, "lipc-audio: get %s failed (%d)\n", properties[index].name, rc);
    } else {
        rc = set_int(client, properties[index].service, properties[index].name, value);
        if (!rc) printf("set %s=%d rc=0\n", properties[index].name, value);
        else fprintf(stderr, "lipc-audio: set %s=%d failed (%d)\n", properties[index].name, value, rc);
    }

    if (close_client) close_client(client);
    dlclose(lib);
    return rc ? 1 : 0;
}
