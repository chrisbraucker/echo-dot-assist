#include "fake_lipc.h"
#include <pthread.h>
#include <string.h>
#include <time.h>

static const char *const names[] = { "MainVolume", "TTSVolume", "Mute" };
static int values[] = { 20, 19, 0 };
static int fail_get, fail_set, delay_ms, set_started;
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
    fail_get = fail_set = delay_ms = set_started = 0;
    pthread_mutex_unlock(&lock);
}

void FakeLipcSetValue(const char *name, int value)
{
    int i = index_of(name);
    if (i < 0) return;
    pthread_mutex_lock(&lock); values[i] = value; pthread_mutex_unlock(&lock);
}

void FakeLipcFailGet(int fail) { pthread_mutex_lock(&lock); fail_get = fail; pthread_mutex_unlock(&lock); }
void FakeLipcFailSet(int fail) { pthread_mutex_lock(&lock); fail_set = fail; pthread_mutex_unlock(&lock); }
void FakeLipcSetDelayMs(unsigned ms) { pthread_mutex_lock(&lock); delay_ms = (int)ms; pthread_mutex_unlock(&lock); }
int FakeLipcGetValue(const char *name) { int i = index_of(name), v = -1; if (i < 0) return -1; pthread_mutex_lock(&lock); v = values[i]; pthread_mutex_unlock(&lock); return v; }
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
    (void)client; (void)service;
    pthread_mutex_lock(&lock); set_started++; failed = fail_set > 0; if (failed) fail_set--; wait_ms = delay_ms; pthread_mutex_unlock(&lock);
    wait.tv_sec = wait_ms / 1000; wait.tv_nsec = (long)(wait_ms % 1000) * 1000000L;
    if (wait_ms) nanosleep(&wait, NULL);
    if (failed || i < 0) return -1;
    pthread_mutex_lock(&lock); values[i] = value; pthread_mutex_unlock(&lock);
    return 0;
}
