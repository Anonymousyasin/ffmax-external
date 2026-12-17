# ffmax-external

Free Fire MAX external (arm32 / arm64), built with the Android NDK.

## Build

CI builds both ABIs on every push and publishes them to the `latest` release.

On device (Termux, rooted):

```bash
./ffmax.sh          # build, deploy, run
./ffmax.sh run      # just run the deployed binary
```

With no NDK installed, `./ffmax.sh download` fetches the matching binary from
the `latest` release, then `./ffmax.sh run`.

Env: `ABI=armeabi-v7a|arm64-v8a`, `NDK=/path/to/ndk`, `PKG=com.dts.freefiremax`.
