#ifndef TEST_FAKE_LIPC_H
#define TEST_FAKE_LIPC_H

void FakeLipcReset(void);
void FakeLipcSetValue(const char *property, int value);
void FakeLipcFailGet(int fail);
void FakeLipcFailSet(int fail);
void FakeLipcSetDelayMs(unsigned delay_ms);
int FakeLipcGetValue(const char *property);
int FakeLipcSetStarted(void);

#endif
