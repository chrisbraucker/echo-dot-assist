# Cheesecake Fire OS 6.5.7.5 / 8349: the pinned firmware reports Android 7.1.2, SDK 25 and ARM32.
# API 24 is the existing NDK target used by the other Android 7.1.2 Echo profiles.
TARGET := armv7a-linux-androideabi24
AUDIO  := src/hassmic/audio_mixer.c
WAKE   := src/hassmic/wake_pryon.c
LIBS   := libmixerAPI.so libpryon.so libopus.so libz.so
