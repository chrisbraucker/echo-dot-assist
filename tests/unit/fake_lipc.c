#include "fake_lipc.h"
#include <pthread.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static const char *const names[] = { "MainVolume", "TTSVolume", "Mute" };
static int values[] = { 20, 19, 0 };
static char output_device[64] = "SPEAKER##";
static int listening_mode;
static int lasp_set_calls, lasp_set_history[16];
static int fail_get, fail_string_get, fail_set, delay_ms, set_started, string_get_calls;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

static int index_of(const char *name)
{
    for (int i = 0; i < 3; i++) if (!strcmp(name, names[i])) return i;
    return -1;
}

void FakeLipcReset(void)
{
    pthread_mutex_lock(&lock);
    values[0] = 20; values[1] = 19; values[2] = 0;
    strcpy(output_device, "SPEAKER##");
    listening_mode = 0;
    lasp_set_calls = 0;
    memset(lasp_set_history, 0, sizeof lasp_set_history);
    fail_get = fail_string_get = fail_set = delay_ms = set_started = string_get_calls = 0;
    pthread_mutex_unlock(&lock);
}

void FakeLipcSetValue(const char *name, int value)
{
    int i = index_of(name);
    if (i < 0) return;
    pthread_mutex_lock(&lock); values[i] = value; pthread_mutex_unlock(&lock);
}

void FakeLipcSetOutputDevice(const char *value)
{
    pthread_mutex_lock(&lock); snprintf(output_device, sizeof output_device, "%s", value); pthread_mutex_unlock(&lock);
}

void FakeLipcFailGet(int fail) { pthread_mutex_lock(&lock); fail_get = fail; pthread_mutex_unlock(&lock); }
void FakeLipcFailStringGet(int fail) { pthread_mutex_lock(&lock); fail_string_get = fail; pthread_mutex_unlock(&lock); }
void FakeLipcFailSet(int fail) { pthread_mutex_lock(&lock); fail_set = fail; pthread_mutex_unlock(&lock); }
void FakeLipcSetDelayMs(unsigned ms) { pthread_mutex_lock(&lock); delay_ms = (int)ms; pthread_mutex_unlock(&lock); }
int FakeLipcGetValue(const char *name) { int i = index_of(name), v = -1; if (i < 0) return -1; pthread_mutex_lock(&lock); v = values[i]; pthread_mutex_unlock(&lock); return v; }
int FakeLipcGetListeningMode(void) { int v; pthread_mutex_lock(&lock); v = listening_mode; pthread_mutex_unlock(&lock); return v; }
int FakeLipcLaspSetCalls(void) { int n; pthread_mutex_lock(&lock); n = lasp_set_calls; pthread_mutex_unlock(&lock); return n; }
int FakeLipcLaspSetValueAt(int index) { int v = -1; pthread_mutex_lock(&lock); if (index >= 0 && index < lasp_set_calls && index < 16) v = lasp_set_history[index]; pthread_mutex_unlock(&lock); return v; }
void FakeLipcSetListeningMode(int value) { pthread_mutex_lock(&lock); listening_mode = value; pthread_mutex_unlock(&lock); }
int FakeLipcStringGetCalls(void) { int n; pthread_mutex_lock(&lock); n = string_get_calls; pthread_mutex_unlock(&lock); return n; }
const char *FakeLipcGetOutputDevice(void) { return output_device; }
int FakeLipcSetStarted(void) { int n; pthread_mutex_lock(&lock); n = set_started; pthread_mutex_unlock(&lock); return n; }

void *LipcOpenNoName(void) { return values; }
void LipcClose(void *client) { (void)client; }

int LipcGetIntProperty(void *client, const char *service, const char *property, int *value)
{
    int i = index_of(property), failed;
    (void)client; (void)service;
    pthread_mutex_lock(&lock); failed = fail_get; if (!failed && i >= 0) *value = values[i]; pthread_mutex_unlock(&lock);
    return failed || i < 0 ? -1 : 0;
}

int LipcSetIntProperty(void *client, const char *service, const char *property, int value)
{
    int i = index_of(property), failed, wait_ms;
    struct timespec wait;
    (void)client;
    pthread_mutex_lock(&lock); set_started++; failed = fail_set > 0; if (failed) fail_set--; wait_ms = delay_ms; pthread_mutex_unlock(&lock);
    wait.tv_sec = wait_ms / 1000; wait.tv_nsec = (long)(wait_ms % 1000) * 1000000L;
    if (wait_ms) nanosleep(&wait, NULL);
    if (failed) {
        if (!strcmp(service, "com.doppler.lasp")) {
            pthread_mutex_lock(&lock); lasp_set_calls++; if (lasp_set_calls <= 16) lasp_set_history[lasp_set_calls - 1] = value; pthread_mutex_unlock(&lock);
        }
        return -1;
    }
    pthread_mutex_lock(&lock);
    if (!strcmp(service, "com.doppler.audiod") && i >= 0) values[i] = value;
    else if (!strcmp(service, "com.doppler.lasp") && !strcmp(property, "LASP_CMD_SET_LISTENING_MODE") && (value == 0 || value == 1)) {
        listening_mode = value;
        lasp_set_calls++; if (lasp_set_calls <= 16) lasp_set_history[lasp_set_calls - 1] = value;
    } else if (!strcmp(service, "com.doppler.lasp") && !strcmp(property, "LASP_CMD_NOTIFY_ASR_STREAM_STOPPED") && value == 1) {
        listening_mode = 0;
        lasp_set_calls++; if (lasp_set_calls <= 16) lasp_set_history[lasp_set_calls - 1] = value;
    }
    else { pthread_mutex_unlock(&lock); return -1; }
    pthread_mutex_unlock(&lock);
    return 0;
}

int LipcGetStringProperty(void *client, const char *service, const char *property, char **value)
{
    int failed;
    (void)client;
    if (!value) return -1;
    *value = NULL;
    pthread_mutex_lock(&lock);
    failed = fail_string_get;
    string_get_calls++;
    if (!failed) {
        if (!strcmp(service, "com.doppler.audiod") && !strcmp(property, "OutputDevice")) {
            size_t n = strlen(output_device) + 1;
            *value = malloc(n);
            if (*value) memcpy(*value, output_device, n);
        } else if (!strcmp(service, "com.doppler.lasp") && !strcmp(property, "LASP_CMD_GET_ASP_DEBUG_INFO")) {
            char debug[64];
            int n = snprintf(debug, sizeof debug, "{\"InListeningMode\":%s}", listening_mode ? "true" : "false") + 1;
            *value = malloc((size_t)n);
            if (*value) memcpy(*value, debug, (size_t)n);
        } else if (!strcmp(service, "com.doppler.lasp") && !strcmp(property, "LASP_CMD_GET_USER_EQ_INFO")) {
            static const char eq[] = "{\"bands\":[{\"name\":\"BASS\",\"level\":0},{\"name\":\"MIDRANGE\",\"level\":0},{\"name\":\"TREBLE\",\"level\":0}]}";
            *value = malloc(sizeof eq);
            if (*value) memcpy(*value, eq, sizeof eq);
        }
        else failed = 1;
        if (!*value) failed = 1;
    }
    pthread_mutex_unlock(&lock);
    return failed ? -1 : 0;
}

void LipcFreeString(char *value) { free(value); }
