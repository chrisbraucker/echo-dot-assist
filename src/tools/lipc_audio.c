#include <dlfcn.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *const service = "com.doppler.audiod";
static const struct { const char *name; int max; int writable; } properties[] = {
    { "MainVolume", 100, 1 }, { "TTSVolume", 100, 1 }, { "Mute", 1, 1 },
    { "AllowMic", 1, 0 }, { "SilenceMic", 1, 0 },
};

static int property_index(const char *name)
{
    for (size_t i = 0; i < sizeof properties / sizeof *properties; i++)
        if (!strcmp(name, properties[i].name)) return (int)i;
    return -1;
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
    int route_get;
    int index, rc, value;

    if ((argc != 3 || strcmp(argv[1], "get")) &&
        (argc != 4 || strcmp(argv[1], "set"))) {
        fprintf(stderr, "usage: lipc-audio get {MainVolume|TTSVolume|Mute|AllowMic|SilenceMic|OutputDevice} | set {MainVolume|TTSVolume|Mute} VALUE\n");
        return 2;
    }
    route_get = !strcmp(argv[1], "get") && !strcmp(argv[2], "OutputDevice");
    index = route_get ? -1 : property_index(argv[2]);
    if (!route_get && index < 0) {
        fprintf(stderr, "lipc-audio: unsupported property %s\n", argv[2]);
        return 2;
    }
    if (!route_get && !strcmp(argv[1], "set") && !properties[index].writable) {
        fprintf(stderr, "lipc-audio: %s is read-only in this diagnostic\n", argv[2]);
        return 2;
    }
    if (!route_get && !strcmp(argv[1], "set") && parse_value(argv[3], properties[index].max, &value)) {
        fprintf(stderr, "lipc-audio: %s must be an integer from 0 to %d\n", argv[2], properties[index].max);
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
    if (route_get && (!get_string || !free_string)) {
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

    if (route_get) {
        rc = get_string(client, service, argv[2], &string_value);
        if (!rc && string_value) printf("%s=%s rc=0\n", argv[2], string_value);
        else {
            if (!rc) rc = -1;
            fprintf(stderr, "lipc-audio: get %s failed (%d)\n", argv[2], rc);
        }
        if (string_value) free_string(string_value);
    } else if (!strcmp(argv[1], "get")) {
        rc = get_int(client, service, properties[index].name, &value);
        if (!rc) printf("%s=%d rc=0\n", properties[index].name, value);
        else fprintf(stderr, "lipc-audio: get %s failed (%d)\n", properties[index].name, rc);
    } else {
        rc = set_int(client, service, properties[index].name, value);
        if (!rc) printf("set %s=%d rc=0\n", properties[index].name, value);
        else fprintf(stderr, "lipc-audio: set %s=%d failed (%d)\n", properties[index].name, value, rc);
    }

    if (close_client) close_client(client);
    dlclose(lib);
    return rc ? 1 : 0;
}
