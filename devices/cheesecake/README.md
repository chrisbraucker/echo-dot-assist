# Cheesecake (Echo Dot 5 with clock)

Cheesecake is the `C4E8S3` Echo Dot 5 with clock, product `cheesecake`, model `AEOCZ`, and MediaTek `mt8519` platform.
The current profile is pinned to Fire OS 6.5.7.5 / build 8349, package `update-kindle-cheesecake-NS6575_user_8349_0013323246980.bin`, SHA-256 `5d500609b358f49cdaac6b8331a453f80922b398371d7fef86f61189258c5d5f`.
The rooted 8349 system image supplies the ARM32 libraries, mixer/Pryon assets, service configuration, and kernel metadata used by this port.

## Build and installation

`device.conf` selects `INSTALL=cheesecake-ubi` because the system image is immutable SquashFS.
The generic ext4 installer refuses this mode; build the image with `cheesecake-os-builder` and install the system image through Firebreak.
The image candidate contains `system_a` only and expects an already rooted compatible boot chain and a working B-slot recovery path.
Keep the firmware pin until the port is explicitly checked against a different build.

## Runtime status

A rooted 8349 diagnostic image and Hassmic runtime have booted on the test device.
Device trials have exercised Hassmic in ESPHome and Wyoming modes, including audio capture/playback, Wi-Fi, buttons, Bluetooth, timers, volume and mute controls.
Those results establish a useful bring-up baseline, not complete Cannoli parity or release acceptance.

The current feature work is to close the Cannoli parity checklist before integrating Cheesecake-specific APIs.
The display and temperature services have proven useful native interfaces, while ring animation installation, stable service ownership, exact SELinux permissions, and several Bluetooth/audio routes still need product-image acceptance.
Presence, tap gestures, and additional display content remain follow-on Cheesecake features.

## Image update and ring resources

The candidate runtime keeps the immutable `/hassmic` image as a fallback and stores signed updates and promotion pointers under `/data/local/hassmic/ota`.
A self-tested update can become the data-backed factory version, and boot/network checks can roll back to the prior reached version or the image copy.
Generated ring animations use a persistent `/data` store mounted over `/system/etc/led-resources`.
Neither the update/rollback lifecycle nor the ring-resource mount has been accepted on the product image, so treat them as candidate behavior.

The product image does not replace `boot_a` or `uboot_a`.
The install and restore path must retain its per-device backup and verified recovery preconditions.

## Build profile

`board.c`, `device.mk`, `kconfig`, `Module.symvers`, and `probe.md5` record the 8349 audio, Pryon, LED-shim, Wi-Fi motion, and kernel ABI inputs.
The module and animation generator results are build/static checks until exercised in the accepted boot image.

Detailed runtime captures and service interface contracts are maintained in the Cheesecake workspace research archive and [`docs/re-displayd-cheesecake.md`](../../docs/re-displayd-cheesecake.md).
