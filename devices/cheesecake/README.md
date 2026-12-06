# Cheesecake baseline (NS6575 / 8349)

This build-only profile identifies product `cheesecake` from the pinned Fire OS 6.5.7.5 / 8349 firmware package.
The package reports model `AEOCZ`, platform `mt8519`, Android 7.1.2 / SDK 25, and the `armeabi-v7a` ABI.
The local package is `firmwares/update-kindle-cheesecake-NS6575_user_8349_0013323246980.bin` with SHA-256 `5d500609b358f49cdaac6b8331a453f80922b398371d7fef86f61189258c5d5f`.
The local `firmware/cheesecake/rootfs` was unpacked from that package's `system.img` for native library linking and qemu runs.

The pinned system image contains `libmixerAPI.so`, `libpryon.so`, `libopus.so`, `libz.so`, `libasp.so`, `bin/mixer`, `bin/PuffinApp`, the ALEXA Pryon manifest, and the stock earcon directory.
The existing mixer and Pryon backends are build candidates because the required mixer/Pryon symbol names are present in the pinned ARM32 libraries.
The mixer, Pryon, Opus, zlib, ASP, `bin/mixer`, `libmixerAPI.so`, mixer paths, audio policy XML, `audio.primary.alexa.so`, and `audio.primary.default.so` match Cannoli's pinned 8349 files; `PuffinApp` and `audio.primary.mt8519.so` differ.
`probe.md5` pins the audio and wake-related files against this exact package.

## Established profile metadata

`device.conf` records the image's `AEOCZ` model, Puffin daemon identity and groups, init property names, declared Alexa and OTA services, and Wi-Fi service/socket/interface names.
The daemon groups copy `init.project.rc` and add the `input` and `net_bt_stack` capabilities Hassmic requires.
The six `ALEXA_SERVICES` entries are started by the compound `PUFFIN_START=1` and `audio_mixer.init=true` trigger, with independent property starts for `cmbd` and `assetmgrd`.
`ahe` is a separate `class main` service, and `ahe_noart.rc` starts DACD from the Puffin trigger instead of starting AHE there.
Image strings and policy identify DACD as Device Activity Coordinator.
The declared `cmbd` service points at `/system/bin/cmbd`, but that executable is absent from both pinned Cheesecake and Cannoli 8349 system images.
Device-local pairing and messaging strings suggest CMB has a local role, but its runtime behavior and dependencies remain unknown.
On 2026-11-29, setting `PUFFIN_START=0` and stopping all six configured services left the group stopped while a fresh 10-second Hassmic `micAsr` capture returned 320,000 bytes (160,000 samples), RMS 1086.8, and peak 7620.
The user asked to leave that six-service group stopped.
The test left OTA services, Bluetooth, Wi-Fi, Mixer, SHM, `perfmonitord`, and AHE running.
This establishes the group-down capture path with v7 manual Hassmic; v9 was later installed and booted, with the latest runtime findings in the [blocker ledger](../../../../research/cheesecake-hassmic-blockers-2026-11-29.md).
`UPDATE_SERVICES`, `UPDATE_UID`, and `UPDATE_ONDEMAND` match the image declarations and the direct-root 8349 runtime inventory.
`board.c` records image-backed Bluetooth node/MAC/service values, the `soc_max` zone named by the image's ATSD config, the image's 30 volume-step animations, and the TSL2540 device detected at I2C address `4-0039` during the captured recovery boot.
These values identify firmware/runtime metadata and do not verify that Hassmic can use those interfaces.

## Runtime work still required

`INSTALL=not-ready` remains in effect for the production device profile; the broader v10 diagnostic image now boots from slot A and starts Hassmic automatically, but does not make the production profile ready.
Offline stage-one candidate v2 packages the normal `boot.sh`/`main.sh` lifecycle under `/hassmic`, gates the reviewed stock triggers, prepares `/data` state, and uses the Cannoli-guided Enforcing compatibility policy.
Both init services pass `HASSMIC_SYS=/hassmic`, so the firewall and satellite resolve the runtime from the same directory.
The candidate was built from rooted-stock v5 and pinned in Firebreak, but it has not been written or booted; the profile still lacks a signed push key and a supported install/promotion/rollback contract.
Its generated Hassmic animation set still cannot be installed into Cheesecake's read-only SquashFS, and the complete feature matrix and runtime permissions remain unaccepted.
The [2026-11-30 live evaluation](../../../../research/cheesecake-hassmic-v10-live-2026-11-30.md) records its service, Wi-Fi, thermal, web, DisplayD, policy-helper, and OverlayFS results, including successful read-only settings-page requests over USB and local Wi-Fi and a TCP-only Wyoming connection from the LAN.
The original v10, v10.1, and v10.2 images were readback-verified on `system_a`; v10.2 boots normal slot A with root ADB and global SELinux Enforcing.
The v10.1 `prepare enforce-hassmic-v101-20261130` run compiled and printed a candidate, then failed because Toybox lacks `sha256sum`; no live policy operation occurred, and the saved post-failure policy and rules match the pre-prepare snapshots.
Toybox also lacks `diff`, so v10.2 replaces both dependencies with a checked root-owned mode-0600 policy reference compared by `cmp` and a sorted `+`/`-` multiset `delta.diff` generated with `awk` and `sort`.
The v10.2 live policy helper applied and restored the candidate, but reported a false failure because MagiskPolicy printed equivalent rules in a different order; multiset comparison and device-state snapshots confirm the baseline was restored.
The v10.3 helper sorts printed rules with `LC_ALL=C sort` while preserving duplicates; its image was written only to `system_a`, full-readback verified, and booted on normal slot A.
Its temporary `prepare`/`load`/`restore` policy round trip passed, and the saved baseline rules and device state match after restoration.
While `hassmic` was temporarily enforced, `/api/hello` returned HTTP 200, but DisplayD's read-only AIPC probe crashed with permission AVCs and the mute-latch sysfs read was denied.
The v10.1 failed-prepare and v10.2 false-failure directories are retained; use a fresh policy experiment name for each subsequent trial.
Temporary OverlayFS mounts failed during SELinux xattr initialization, so runtime file overlays and persistent-overlay boot have not been validated.
The live stock OOBE baseline is [saved here](../../../../research/cheesecake-device-baseline-2026-11-29.txt).
The v7 and v9 manual debug runs provide short microphone capture and user-confirmed speaker output through Hassmic TTS; v10 also passed a raw-HCI reset/read/passive-scan smoke test under permissive Hassmic, while enforcing Bluetooth access, BLE proxy/GATT, pairing, A2DP, sustained audio, wake-word behavior, calibrated gain, WAN/Home Assistant access, and a validated display-control contract remain open.
The audio property getter worked before and after the user's Volume Up check.
The initial OOBE values were `MainVolume=0`, `TTSVolume=0`, `Mute=1`, `AllowMic=1`, and `SilenceMic=0`.
After roughly 7 to 10 Volume Up presses, the user heard sound on some presses, and the properties read `MainVolume=17`, `TTSVolume=17`, `Mute=0`, `AllowMic=1`, and `SilenceMic=0`.
This partially verifies the stock volume-key path and audible feedback.
The 350 ms TTS tone at -22.4 dBFS peak and 500 ms TTS tone at -12.04 dBFS were both accepted by the Mixer, but the user heard neither.
A five-second pulsed -12.04 dBFS TTS stream at `MainVolume=30` and `TTSVolume=30` stalled after 35328 bytes with `MixerGetBufPlay` status 110, and the user heard nothing.
The helper and Hassmic TTS use the same `libmixerAPI` `TTS` stream; the short helper closes immediately after `MixerDrain`, and the longer stream was not fully consumed.
Mixer logs discovered the longer helper stream and briefly raised playback resource state before returning to standby, so those helper probes alone did not verify speaker output.
The separate v7 manual Hassmic daemon later replayed a captured voice sample through the Wyoming TTS Mixer path, and the user confirmed it was audible.
The source capture peak was 5,346 counts (about -15.7 dBFS), and the playback copy was scaled to approximately -12 dBFS with temporary MainVolume/TTSVolume 30 before both values were restored to 5.
The test client did not receive Wyoming's `played` acknowledgement within 12 seconds, so completion reporting remains unresolved despite audible output.
At the post-capture read, properties were `MainVolume=20`, `TTSVolume=20`, `Mute=0`, `AllowMic=1`, and `SilenceMic=0`, with the physical privacy-state file at `0`.
The user later enabled the physical mute latch; its sysfs file then read `1`, while `audio_manager_get_prop Mute` remained `0`.
`board.c` maps the observed `gpio-keys`, `gpio-privacy-state`, and `/sys/devices/platform/gpio-privacy/state`; kernel key and latch event timing is now captured, while userspace consumption and debounce behavior remain unverified.
`micRaw` with Puffin running and `micAsr` with Puffin stopped each opened a Mixer stream but returned zero PCM bytes within an 8-second observation window after repeated `status=110` waits.
This does not prove the capture path is absent; the same project documents a longer first-read delay when `perfmonitord` is missing, and that service was running in Cheesecake's inventory.
An earlier 310-byte result is inconclusive because remote stderr was not separated from `adb exec-out`; no audio was retained.
Those short probes showed no mixer-related SELinux denial, but a 20-second `micAsr` follow-up returned zero bytes across 26 `status=110` waits and exposed an AVC: `mixer` was denied `{ read }` on the client's deleted ashmem object labelled `su_tmpfs`, followed by Mixer `invalidMemoryRead`.
This identifies a shared-memory permission failure in the test client path, not whether the physical microphone and DSP route can deliver audio.
`runas -Z u:r:PuffinApp:s0` successfully ran `/system/bin/toybox`, but SELinux denied both `/system/bin/sh` and the staged native probe in that domain, so PuffinApp is not a viable context for this test binary.
Cannoli's target policy gives Hassmic-created tmpfs objects a dedicated `hassmic_audio_tmpfs` label and grants `{ mixer shmd }` read, write, map, getattr, open, and ioctl access to that type; only `mixer` read access is confirmed as denied on Cheesecake, so the other grants are inherited port rules rather than measured requirements.
The common Hassmic domain is enforcing but broad: it starts with `allow hassmic * * *` and then denies property writes, domain escape, relabeling, service registration, and SELinux administration.
Evidence points to root-level `/sepolicy` in the active SquashFS system image as the normal-boot source; no `/data/security/current` override is present, but the loaded-policy readback hash differs, so the exact live source is not byte-for-byte verified.
The production echo-dot-assist profile still has no `sepolicy.rules` and remains `INSTALL=not-ready`; the separate diagnostic image builder applies the reviewed Cheesecake policy, including v7's ServiceManager proc-inspection rules.
Those v7 rules let ServiceManager inspect Hassmic's process context and allowed the full daemon to reach Mixer capture without adding an audio permission.
Production service ownership and installer wiring remain unbuilt.
The existing `install-system.sh` validator checks the Hassmic domain and selected deny rules, but does not assert the dedicated audio tmpfs type, its transition, or the final Mixer access rule.
The Cheesecake candidate validator must inspect those exact rules in the final printed policy, while the rooted-stock builder continues to reject any change from the pinned stock policy.
The observed denial came from a stream object labeled `su_tmpfs`, so repeating the capture from `su` would not exercise a Hassmic-domain tmpfs transition; the candidate must run the probe under the intended Hassmic domain.
The v7 diagnostic image adds three ServiceManager proc-inspection rules matching the existing `shmd` precedent, which removed the null SHM Binder interface crash under the enforcing Hassmic domain.
With stock Puffin running, the full Hassmic start reached Mixer and Wyoming but a five-second capture yielded only 512 bytes; Mixer logged `previous ASR instance exists:force clean up` and status 112 (`EmptyQueueHungUp`).
After stopping only the `puffin` init service and starting a fresh Hassmic process, a five-second `micAsr` capture yielded 482,816 bytes with RMS 300.8 and peak 5,346.
The physical privacy latch and `Mute` property were both 0, `AllowMic=1`, and `SilenceMic=0` during the successful capture.
The user confirmed that the captured speech was audible when replayed through the Hassmic Wyoming TTS path at temporary 30% MainVolume/TTSVolume and -12 dBFS peak, and both volume properties were restored to 5.
The Wyoming client timed out waiting for its `played` acknowledgement even though the user heard the recording, and fresh `audio_manager_g` socket `getattr` AVCs appear separate from the mic-ring failure.
That earlier single-service experiment ended by stopping Hassmic and restarting Puffin; the later six-service test above supersedes the current Puffin-group state.
The earlier TTS helper probes may have hit the same shared-memory boundary, but no playback AVC was correlated; v7's audible TTS replay is the first direct speaker confirmation through the Hassmic path.
The audio cards, PCM endpoints, Mixer daemon, and DSP services are present, and short manual capture/playback now work after the v9 service shutdown; sustained operation, stable completion reporting, wake-word behavior, and calibrated loudness remain unverified.
Android Binder checks find no `audio`, `media.audio_flinger`, `wifi`, `bluetooth_manager`, or `displayd` services in OOBE.
Wi-Fi credentials are now retained and the live supplicant reports `wpa_state=COMPLETED`; the user reports that router filtering currently leaves the device without internet.
An update-in-progress notice appeared during the earlier network attempt despite blocking the known domains; power was cut, and the returned root shell was still on slot A at the pinned 8349 build.
At that read, `otad` and `ace_otad` were running, `update_engine` was inactive, `/data/ota_package` was empty, and no target version was recorded; later A/B boot, system, and U-Boot hashes matched their expected candidate or recovery-era backup, but the banner's cause remains unknown.
The user reported that OOBE saved Wi-Fi credentials and showed an error because the network had no internet access.
Two read-only checks still found `wpa_state=INACTIVE`, `wlan0` down, no address or default route, and no saved `wpa_cli` network entry; the test runner did not scan or associate.
This confirms no association at those checks, but not that Fire OS intentionally rejects networks without internet.
The earlier stock OOBE read-only check found `btmanagerd=running`, empty `init.svc.bluetooth` and `sys.bluetooth.state` properties, no `/sys/class/bluetooth` adapter entries, and `/dev/stpbt` with `bluetooth:net_bt_stack` ownership, mode `0660`, and SELinux type `stpbt_device`.
Cheesecake init defines `btmanagerd` as a disabled `class main` service running as root with `aipc`, `bluetooth`, `net_bt_admin`, `dbus`, `ace_kvstore`, `net_bt_stack`, and `ace_group`; `init.mt851x_amazon.rc` starts it when `audio_mixer.init=true`.
That earlier OOBE snapshot did not stop `btmanagerd` or open raw HCI.
Selected Cheesecake and Cannoli 8349 Bluetooth transport files match byte-for-byte, while `btmanagerd` and its ACE manager libraries differ.
In v10, `btmanagerd` was stopped and `hciscan 5` ran as Puffin in `u:r:hassmic:s0`, returning successful reset/address/version/scan-setup statuses and 162 advertisement reports.
The global policy remained Enforcing with Hassmic permissive, and the AVCs for `{ open read write }` on `/dev/stpbt` had `permissive=1`, so enforcing access still needs a targeted policy test.
The probe helper also produced `shell_data_file` execution AVCs because it was staged under `/data/local/tmp`; that test-tool placement is not the production Hassmic executable path.
`ace_blemesh_service` and `ace_coex_metric` remained running without sampled `/dev/stpbt` descriptors, and their broader interaction remains unknown.
Android reports `gpio-keys` with `KEY_HELP`, `gpio-privacy-button` with `KEY_MUTE`, `gpio-privacy-state` with `SW_MUTE_DEVICE`, and the readable hardware latch at `/sys/devices/platform/gpio-privacy/state`.
All packaged Cheesecake 8349 HVT/EVT/DVT trees set `enable-gpio-toggle-duration=50 ms`, matching Cannoli's variants, so `board.c` relies on the latch event and does not configure an early button hint.
The user-reported released/enabled states corresponded to latch values `0`/`1`, which supports `privacy_latch=1`; an earlier check read latch `1` while `audio_manager_get_prop Mute` returned `0`, and Hassmic follows the hardware latch rather than that stock property.
The user reports that Hassmic in ESPHome mode responds to button presses, configures timers, interacts with Bluetooth devices, and plays live music.
The exact button event mapping and debounce, Bluetooth profiles, timer completion behavior, and music source/transport have not been captured.
Root can read thermal zone `soc_max` and the TSL2540 raw IIO attributes in Android OOBE.
The earlier enforcing Hassmic policy was denied `search` on `sysfs_thermal`, while the permissive v10 Hassmic domain read a thermal value successfully.
That temperature helper feeds settings-page diagnostics rather than a Home Assistant entity, and Hassmic's browser page is now enabled on port 28931 in v10.
The [DisplayD investigation](../../docs/re-displayd-cheesecake.md) confirms read-only probes and the native clock, screen-state, and volume-overlay events on v10.
DisplayD owns the AW21036 matrix while `ledcontroller` owns the separate LP5036 ring.
With 24-hour format selected, the user confirmed that `displayStateChanged=1` shows the clock, `SpeakerVolumeSet` briefly overlays the current level, and `displayStateChanged=0` fades the panel out.
Static analysis found a separate internal `displayTime(bool)` start/stop method but no clock-only IPC event or externally reachable caller; Puffin's Alexa `DisplayPower` observer maps its state to `displayState` and emits the global screen-gate event without stopping the clock.
Screen wake replays the last successful HAL frame rather than the active volume session frame, so the prior test does not explain the stock-reported volume-only behavior.
Hassmic's current volume-button path updates the mixer and ring but does not publish `SpeakerVolumeSet` to DisplayD.
The live comparison confirmed Volume Up changed `MainVolume` from 20 to 30 without changing the visible clock; an explicit Puffin-identity `SpeakerVolumeSet(30, LOCAL_API)` then displayed `3` and returned to the clock while Puffin was stopped.
The Cheesecake build still uses `screen_none.c`, and its one-off launch lacks a root clock worker that applies Home Assistant time and timezone.
Temporary tests used a Puffin-identity AIPC sender while Puffin was stopped; persistent DisplayD property restoration, full Home Assistant clock startup, the stock `DisplayPower`/volume-only behavior, and behavior after a DisplayD restart remain unverified.
A bounded read-only `ledctrl -g` query returns the stock `anim_start_phase2` pattern.
The user reports that adaptive ring brightness works, but Hassmic's custom light-ring designs are unavailable because the matching animation set is not installed.
The current system has stock `.animation_bin` resources and stock layer configuration but no `/system/etc/hassmic-leds.digest` or Hassmic-named animation files; Hassmic's design API refuses to apply designs until the installed digest matches its generated assets.
The existing `scripts/system/main.sh` installer generates and installs the set, then restarts `ledcontroller`; that path has not been run on this image.

### Stage-one ring and Wi-Fi motion build

The Cheesecake profile now enables Cannoli's `LEDSHIM` build path.
The pinned 8349 root filesystem has 115 indexed stock animations, and the Cheesecake host generator produces 70 Hassmic animations using 22 kB of files and about 43 kB on the SCP, for 185 total entries under the documented 400-animation limit.
The Cheesecake and Cannoli `ledcontroller` executables are byte-identical, and five shim-critical dynamic exports in their LED-manager libraries have matching addresses and sizes.
The active test device supplied its 5.4.86 kernel configuration through `/proc/config.gz`, and the adjusted module-build config is recorded in `kconfig`.
The active slot-A boot volume, SHA-256 `1f59589f87da96c4406fb60144597359f9621db3d3516071c6e198569c2e086a`, supplied the 33 module-import CRCs recorded in `Module.symvers`.
The `hassmic_rcpi4m` module builds with Cheesecake's exact import CRCs and the expected `5.4.86-ab0013323246848` vermagic, while the Cheesecake and Cannoli Wi-Fi driver's `.text` sections match byte for byte.
These are build and static ABI results only; the ring has not been exercised through Hassmic on Cheesecake, and the motion module has not been loaded or runtime-tested.
Both features remain behind the `INSTALL=not-ready` product gate until the supported install path and normal-boot acceptance checks are complete.

Armed captures correlate one kernel Mute key press/release with one privacy switch event in each direction, while earlier repeated switch reports remain unexplained; amplifier controls and the volume curve remain unset or unverified.
On 2026-11-30, Hassmic's software mute set through the encrypted ESPHome API lit the ring but not the mute-button LED; the setting was restored to off.
A root ADB write of `1` to `/sys/bus/platform/drivers/gpio-privacy/gpio-privacy/enable` changed the physical latch from `0` to `1`, changed `com.doppler.buttond`'s `muteState` from `8` to `9`, and the user confirmed that the button LED lit.
The sampled PWM2 values remained period `640000`, duty `3000`, enabled `1`; setting the advertised `muteState` property alone had left the physical latch at `0` and was restored to `8`.
The native hardware latch still requires a physical Mute press to release after a software `enable` write.
The Echo Dot 2 curve remains only a build placeholder until Cheesecake is measured.
There is no production `setup.sh`, installer wiring, or profile policy acceptance path.
The v9 manual test used an explicit Hassmic launch, while the v10 debug init service starts Hassmic automatically on the verified slot-A boot.
The OTA discovery path hard-codes `https://softwareupdates.amazon.com/software/inventory/companionBatch` in `libnative_dev_ota.so`.
`ota_initialize()` loads that URL at `0x3f44`, and `kota_check_for_ota()` builds an authenticated `application/json` POST at `0x6bfa`/`0x6cf2`.
The selected `ota_sync` policy in `libace_connectivity_manager.so` sends `authorization: Bearer <token>` over TLS and uses the `api_amazon_com` server trust store; it has no client-certificate field.
The token callback reads ACE key-value entry `map.access_token` and supplies it to the secure stream; a separate `adp_ota_sync` profile has ADP signature headers, but the traced OTA request selects `ota_sync`.
The daemon log reported only `access token updated`; the later host helper loaded the value from `map.db` only for an HTTPS Bearer request and never logged or emitted it.
The response parser handles `updateResponses`, `availableUpdates`, and `manifests`, extracting `url`, `binaryMetadata`, `remoteFileSize`, hashes, target versions, and component metadata.
This endpoint therefore returns update-manifest data with URL fields, although the exact mapping from its component types to the main OS image remains unproven.
The host can be blocked with ordinary DNS or firewall rules, but filtering only the URL path requires HTTPS inspection; returned manifest URLs could add observed payload hosts to a blocklist.
`ace_otad` links `libace_ota_dsts.so`, whose Arcus Remote Config client fetches the app config ARN `arn:aws:remote-config:us-west-2:121284094662:appConfig:a6s4xcsq` and parses the JSON boolean `use_new_schema`.
That config selects between embedded schema IDs `477v/2/02330411` and `u186/2/03330471`; current static evidence points to schema selection, not selection of the OTA server host.
`otad` also references `getClientConfig`, `com.amazon.softwareupdate.service`, and AIPC status events, but the direct source and request path for that separate client configuration remain unproven.
`system/etc/ota-update.conf` contains timing and retry settings, not an update server URL.
`updates.amazon.com` was not found as a separate literal host, and neither `amzdigital-a.akamaihd.net` nor the listed Minerva host was found as an exact literal in the pinned rootfs.
The connectivity library uses `d3p8zr0ffa9t17.cloudfront.net/HTTPConnTest.txt`; the listed exact `cloudfront.web...diagnostic...` host was not found, though the `web.diagnostic.networking.aws.dev` family appears in connectivity checks.
Do not block the connectivity-check hosts during OOBE internet testing, and do not treat the static findings as a complete OTA blocklist.
On 2026-12-01, the live root check found `otad`, `ace_otad`, and `update_engine` stopped, `/data/ota_package` empty, and Wi-Fi associated with a default route.
With the user's DNS blocker and all-egress firewall active, `ace_otad` and then `otad` were started for a bounded trace.
`ace_otad` determined a check was due, built the request, loaded the bearer token, resolved the endpoint, and attempted the POST; TCP connect was refused before TLS or HTTP, while `otad` subscribed to OTA events and waited.
`update_engine` remained stopped, the OTA package directory stayed empty, and the update counter stayed `0`; both services were stopped afterward to restore the previous service state.
The device OUTPUT policy itself allowed traffic on `wlan0` and IPv6 interfaces, and no OTA UID drop was installed; upstream egress filtering prevented the connection, and no firewall rules were changed.
The profile records `UPDATE_SERVICES="otad ace_otad"` and `UPDATE_ONDEMAND=update_engine`.
Static HAL analysis maps the single OTA software component to `ro.product.package_name` and decimal `ro.build.version.number`; the live values are `com.amazon.cheesecake.android.os` and `0013323246980` (numeric version code `13323246980`), matching `sw_cmpnt_count=1`.
The reusable host helper [ota-companion-fetch.py](../../tools/ota-companion-fetch.py) reads those properties, pulls `map.db` into a mode-0700 temporary directory, reads the token only in memory, refuses redirects, and prints sanitized response metadata without raw URLs or response bodies.
Rerun it from the `echo-dot-assist` root with `python3 tools/ota-companion-fetch.py --adb-serial <ADB_SERIAL>` after the device token is refreshed.
On 2026-12-01, the host POST attempt used an explicitly empty inventory; DNS resolved, but TCP connection to the endpoint was refused with `errno 111` before TLS or HTTP, so no response or manifest was retrieved and the Bearer token was not transmitted.
The attempt did not change device firewall rules or OTA service state.
On 2026-12-04, after the user unblocked `softwareupdates.amazon.com` in DNS, a host-side unauthenticated empty POST reached the endpoint and returned HTTP 403, confirming the host's DNS/TCP/TLS/HTTP path without using the cached token or changing the device firewall.

The 2026-11-29 live follow-up captured `KEY_VOLUMEDOWN`, `KEY_VOLUMEUP`, and a `KEY_MUTE` down/up pair from the kernel input devices.
An earlier untimed capture recorded one `KEY_MUTE` down/up pair and three `SW_MUTE_DEVICE` reports with value `0`, while the final latch read was `0`; the repeated switch reports remain unexplained.
One subsequent 10-second capture produced no event output because the press began as the command started, but pre- and post-capture latch reads changed from `0` to `1`, so it did not correlate the key and switch timestamps.
During the first armed 12-second capture, the user pressed Mute to restore the latch; event2 `KEY_MUTE` code `0071` value `1` arrived at monotonic `5410.576982`, event1 `SW_MUTE_DEVICE` code `000e` value `0` at `5410.588178`, and event2 `KEY_MUTE` value `0` at `5410.773202`.
After that capture, the latch and `Mute` property both read `0`, slot `_a` was boot-complete, and `puffin` and `mixer` were running.
During a second armed 12-second capture, the user pressed Mute to engage the latch; event2 `KEY_MUTE` code `0071` value `1` arrived at monotonic `5807.405121`, event1 `SW_MUTE_DEVICE` code `000e` value `1` at `5807.473309`, and event2 `KEY_MUTE` value `0` at `5807.657082`.
After the second capture, the latch read `1` while `audio_manager_get_prop Mute` remained `0`; slot `_a` was boot-complete and `puffin`, `mixer`, `btmanagerd`, `ledcontroller`, and `displayd` were running.
The armed captures correlate a single Mute press/release with one switch transition in either direction, while the stock `Mute` property remains distinct from the physical privacy latch; the earlier three switch reports remain unexplained.
After these Mute transitions were documented, an armed 12-second capture recorded three Action-button presses on event3 `gpio-keys` as `KEY_HELP` code `008a`, each with a press/release pair.
The post-read remained latch `1`, `Mute=0`, `MainVolume=3`, and `TTSVolume=3`, with slot `_a` boot-complete and `puffin`, `mixer`, `btmanagerd`, `ledcontroller`, and `displayd` running.
Hassmic's `buttons.c` maps short `KEY_HELP` presses to its Action handler, but Cheesecake remains `INSTALL=not-ready`, so this capture confirms the kernel input mapping only and does not establish OOBE or Hassmic application behavior.
The user's volume-button exercise left `MainVolume=3` and `TTSVolume=3`; no volume or mute settings were changed by the probe runner.
On 2026-11-30, a fresh root `getevent -lt` capture began with latch `0`, `Mute=0`, and `MainVolume=5`; the running Hassmic process had `/dev/input/event3` and `/dev/input/event1` open, but not `/dev/input/event2`.
Action emitted event3 `KEY_HELP` down, repeats, and up over about 556 ms; this is below the source's one-second short-press threshold, but no Home Assistant or application-level action callback was observed.
Volume Up emitted `KEY_VOLUMEUP` down/repeats/up over about 704 ms, and the reported `MainVolume` and `TTSVolume` were both `20` afterward.
Volume Down emitted a repeat during a roughly 295 ms press and moved both reported volumes to `10`; a later 64 ms tap moved both to `0`.
These volume steps match Hassmic's one-step-on-release handling, while the long holds also generated kernel repeat events; the repeated events did not generate additional Hassmic steps.
Mute press/release on event2 `KEY_MUTE` was followed by event1 `SW_MUTE_DEVICE` value `1`, and the latch read `1` while the separate audio-manager `Mute` property stayed `0`.
A second Mute press/release produced `SW_MUTE_DEVICE=0`; the latch and `Mute` property both returned to `0`.
The saved Hassmic volume target was restored to `5`, `hassmic_debug` was restarted, and `MainVolume`/`TTSVolume` remained `5` after settling; no system image or policy was changed.
Wi-Fi is associated at `2437 MHz` and has a DHCP address, DNS configuration, and default route, while the user reports no internet through the filtered router.
`ace_sensorsd` runs without an Android `sensorservice` Binder service and policy gives it `sysfs_als` access; the user reports that the Hassmic management page displays a 36°C chip temperature and configures adaptive ring brightness from the light sensor.
This confirms the page-level path in the current image, while direct thermal access under enforcing Hassmic policy, calibrated lux, and repeatable sensor response remain unverified.
The pinned image also contains `motionSensor.json`, a USPD/Wi-Fi-CSI presence-fusion config, `libacsdkTapGestures.so`, `temperatureSensor.json`, and `/system/vendor/bin/msensord`.
`ace_sensorsd` is active, but `init.mt8519.rc` only references `start msensord` while its service declaration is commented; no `msensord` process or init state was observed, so motion and tap data paths remain unverified.
The AW21036 matrix and LP5036 ring sysfs brightness nodes are present and `ledcontroller` runs; a stock pattern query returned `anim_start_phase2`, but visible LED output has not been confirmed.
Read-only full-volume hashes show active A `boot_a`, `uboot_a`, and `system_a` match the pinned v5 candidate, while B `boot_b`, `uboot_b`, and `system_b` match the retained recovery-era backup; all six update markers were `0` before and after hashing.
The backup already contains the installed B recovery, so this verifies the current B recovery volumes rather than stock B contents; `uboot_a` matches the candidate's pinned loader output and not its separate VUP-only source image.
The earlier update banner's cause remains unknown, and TEE, SCP, MCUPM, other MTD areas, and userdata were not rehashed during this check.

## Runtime service boundaries

The full OOBE service inventory is retained in the parent repository's local research archive and is paired with a read-only review of the pinned init files and Echo Dot Assist startup scripts.
`INSTALL=not-ready`, so no production Hassmic startup or OTA guard is installed; v10 invokes the reviewed shutdown helper during diagnostic boot and leaves the configured OTA services stopped, but protection over an internet-connected boot remains unverified.
The current [Cheesecake profile](device.conf) lacks Cannoli's `FW_KEEP` DHCP exception, while [lockdown.sh](../../scripts/device/lockdown.sh) only preserves that rule when the field is configured; validate DHCP under the actual lock before enabling it.
The profile still lacks Cannoli's `CLOUD_SERVICES` field.
Its `ALEXA_SERVICES` list remains the six-service Puffin group; `ahe`, OOBE's `oobed_on_boot`, `oobed_on_press`, and `oobed_on_no_nw`, and UX's `uxeventd` are configured separately and are stopped by the v10 diagnostic boot path.
The image declares AHE as `class main` without `disabled`, so it starts independently of the Puffin property and remains on in the boot candidate's AHE-on baseline.
Do not copy Cannoli's cloud shutdown list without checking Cheesecake dependencies; the Cannoli profile documents a `PowerDaemon` dependency on Puffin's AIPC time client, which has not been checked on Cheesecake.
`puffin` is the intended Hassmic UID and `aipc` is first in the configured group list for Mixer access, with `input` and `net_bt_stack` added; this does not verify the future Hassmic SELinux domain.
Keep `mixer` and `shmd` active during audio diagnosis; v9 stopped `btmanagerd` and removed `/dev/aipc/0`, but Hassmic's raw HCI open was denied on `stpbt_device` before any takeover test could run.
Keep `displayd`, `ledcontroller`, `ace_sensorsd`, and `wifisvc` in the stock baseline; their hardware interfaces are separate, and runtime shutdown effects remain untested.
The [alexa-off.sh](../../scripts/device/alexa-off.sh) helper is staged at `/hassmic/alexa-off.sh` beside the Cheesecake `device.conf` and was run manually on v9 before v10 invoked it during boot.
It clears the Puffin, CMB, and asset-manager start properties, and stops the configured Alexa, AHE, OTA, Bluetooth, OOBE, and UX services while leaving Mixer, SHM, Wi-Fi, `ledcontroller`, and `displayd` running.
The v9 image did not call it from init, and `alexa-on.sh` was not used; services stopped by the helper remain down until reboot.
The active SquashFS mounts at `/` read-only, and a direct `/system` remount failed; temporary staging under writable `/data` worked.
The v9 image was installed to slot A and booted successfully, followed by the v10 system-only image and direct normal reboot to slot A.
The detailed confirmed AVCs, unknown-impact denials, and non-policy blockers are tracked in the [runtime blocker ledger](../../../../research/cheesecake-hassmic-blockers-2026-11-29.md).
