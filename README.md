# miniaudio

English | [简体中文](README.zh-CN.md)

[miniaudio](https://miniaud.io/) (`v0.11.26`) C API dynamic FFI bindings and idiomatic Lin wrappers for high-level audio engine/sound playback, 3D spatialization, and low-level audio device I/O. Requires Lin `>=0.22.0` (verified on `Lin 0.22.0`) and `lin-community/dynload` (`>=0.1.7`).

Raw bindings (`src/raw_types.lin`, `src/raw.lin`, `src/raw_api.lin`, `src/raw_engine_api.lin`, `src/raw_sound_api.lin`, `src/raw_device_api.lin`) are derived from `headers/miniaudio_api.h` (curated from the archived official `headers/miniaudio.h` v0.11.26) using `bindgen --mode dynamic` (`core.ffi` C ABI types, `core.alloc`, `dynload`, and `LoadLibraryA`/`dlopen` dynamic loading, zero link-time C toolchain dependency).

## Installation

```toml
[dependencies]
"lin-community/miniaudio" = "0.1.6"
```

## Features

- **Dynamic Loading (`dynload`)**: Loads `miniaudio` at runtime via `lin-community/dynload` with cross-platform candidate resolution (`miniaudio.dll` / `libminiaudio.so` / `libminiaudio.dylib`) and `LIN_MINIAUDIO_LIB` environment variable override.
- **High-Level `Engine` & `Sound` APIs**:
  - `Engine.InitDefault()` / `Engine.Init(config)` / `EngineConfig.Headless(channels, sampleRate)` (offline mixing without audio hardware).
  - Fire-and-forget `engine.PlaySound(path)` and controllable `Sound` via `engine.LoadSound(path, flags)` and `sound.Clone(flags)`.
  - Playback (`Start`, `Stop`, `StopWithFadeMs`, `SeekToPcmFrame`, `SeekToSecond`), volume/pan/pitch/looping, cursor/length queries, and fade controls.
  - Full 3D spatialization for both `Engine` listeners and `Sound` sources (`Vec3`, `Cone`, position/direction/velocity/world up, attenuation model, positioning mode, rolloff, min/max gain & distance, Doppler factor).
- **Low-Level `Device` API**:
  - `DeviceConfig.Playback` / `Capture` / `Duplex` with sample format, channels, sample rate, period size, performance profile, share mode, and real-time data callback.
  - `Device.Init`, `Start`, `Stop`, `IsStarted`, `State`, `SetMasterVolume`/`MasterVolume`, `SetMasterVolumeDb`/`MasterVolumeDb`, `Name`.
- **Idiomatic `defer` Resource Management**: `Engine`, `Sound`, and `Device` all provide idempotent `Close()` methods designed for Lin's `defer`.

## Building the `miniaudio` Shared Library

Because upstream `miniaudio` is distributed as a single-header C library (`headers/miniaudio.h`), you need to compile it once into a shared library (`miniaudio.dll` / `libminiaudio.so` / `libminiaudio.dylib`) with `MINIAUDIO_IMPLEMENTATION` and `MA_DLL` defined.

### Using the Provided Scripts

**Windows (PowerShell, supports `gcc` / `clang` / `cl`):**

```powershell
.\scripts\build_shared.ps1 -OutDir .
$env:LIN_MINIAUDIO_LIB = (Resolve-Path .\miniaudio.dll).Path
```

**Linux / macOS (Bash):**

```bash
./scripts/build_shared.sh .
export LIN_MINIAUDIO_LIB="$(pwd)/libminiaudio.so"     # Linux
# export LIN_MINIAUDIO_LIB="$(pwd)/libminiaudio.dylib" # macOS
```

### Manual One-Line Compilation

Create a 3-line `miniaudio_impl.c`:

```c
#define MINIAUDIO_IMPLEMENTATION
#define MA_DLL
#include "miniaudio.h"
```

Then compile:

- **Linux**: `cc -O2 -fPIC -shared -I headers miniaudio_impl.c -o libminiaudio.so -lpthread -lm -ldl`
- **macOS**: `cc -O2 -fPIC -dynamiclib -I headers miniaudio_impl.c -o libminiaudio.dylib -framework CoreFoundation -framework CoreAudio -framework AudioToolbox -lpthread -lm`
- **Windows (MinGW/GCC)**: `gcc -O2 -shared -I headers miniaudio_impl.c -o miniaudio.dll -lole32 -luser32`
- **Windows (MSVC)**: `cl /O2 /LD /I headers miniaudio_impl.c /Fe:miniaudio.dll /link ole32.lib user32.lib`

## Real-Time Audio Callback `@NoGC` Constraint

> **IMPORTANT**: miniaudio invokes `AudioDataCallback` (`ma_device_data_proc`), `EngineProcessCallback` (`ma_engine_process_proc`), and `SoundEndCallback` (`ma_sound_end_proc`) directly from the OS real-time audio thread.

Every Lin function passed to these callbacks **MUST** obey the following rules:

1. **Annotate with `@NoGC`**: Mark the callback function with `@NoGC` so the Lin compiler statically guarantees zero GC allocations and no GC safepoint pauses inside the audio thread.
2. **No heap-allocating types or blocking calls**: Do not construct `String`, `List`, `Map`, or `box` values, and do not acquire blocking mutexes or perform disk/network I/O inside the callback.
3. **Use `core.atomic` or pre-allocated raw buffers**: Communicate state between the audio thread and the main thread via `core.atomic` variables or lock-free ring buffers passed through `userData`.
4. **Never uninit/restart a sound inside `SoundEndCallback`**: Set an atomic flag and handle cleanup on the main thread.
5. **Convert to C function pointer with `ffi.CFunc.Of(...)`**:

```lin
import core.atomic
import core.ffi
import miniaudio

unsafe var gFramesProcessed: atomic.I64 = atomic.I64.New(0)

@NoGC
fun MyAudioCallback(
	pDevice: ?*miniaudio.ma_device,
	pOutput: ?*ffi.CVoid,
	pInput: ?*ffi.CVoid,
	frameCount: miniaudio.ma_uint32,
) {
	_ = pDevice
	_ = pOutput
	_ = pInput
	// Only real-time safe raw buffer writes or atomic operations here.
	unsafe {
		_ = gFramesProcessed.FetchAdd(frameCount as I64)
	}
}
```

## Quick Examples

### High-Level Engine, Sound & 3D Spatialization

```lin
import miniaudio

fun main() -> Unit ! miniaudio.MiniaudioError {
	if !miniaudio.IsAvailable() {
		return .Ok(.())
	}

	let engine = try miniaudio.Engine.InitDefault()
	defer engine.Close()

	try engine.SetVolume(0.8)
	try engine.SetListenerPosition(0, miniaudio.Vec3.New(0.0, 0.0, 0.0))
	try engine.SetListenerDirection(0, miniaudio.Vec3.New(0.0, 0.0, -1.0))

	let sound = try engine.LoadSound("music.wav", miniaudio.MA_SOUND_FLAG_DECODE as U32)
	defer sound.Close()

	try sound.SetLooping(true)
	try sound.SetVolume(0.75)
	try sound.SetSpatializationEnabled(true)
	try sound.SetPosition(miniaudio.Vec3.New(3.0, 0.0, -2.0))
	try sound.SetAttenuationModel(miniaudio.ma_attenuation_model_inverse)
	try sound.Start()

	.Ok(.())
}
```

### Low-Level Audio Device

```lin
import core.ffi
import miniaudio

@NoGC
fun SilenceCallback(
	pDevice: ?*miniaudio.ma_device,
	pOutput: ?*ffi.CVoid,
	pInput: ?*ffi.CVoid,
	frameCount: miniaudio.ma_uint32,
) {
	_ = pDevice
	_ = pOutput
	_ = pInput
	_ = frameCount
}

fun OpenPlaybackDevice() -> Unit ! miniaudio.MiniaudioError {
	var cfg = miniaudio.DeviceConfig.Playback(miniaudio.ma_format_f32, 2, 48000)
	cfg.dataCallback = .Some(ffi.CFunc.Of(SilenceCallback))

	let dev = try miniaudio.Device.Init(cfg)
	defer dev.Close()

	try dev.SetMasterVolume(0.5)
	try dev.Start()
	try dev.Stop()
	.Ok(.())
}
```

## Opaque Struct Storage Bounds

`ma_engine`, `ma_sound`, and `ma_device` are opaque C structs placed into raw heap buffers by the wrapper. Against upstream miniaudio **0.11.26** their C sizes are:

| C type | `sizeof` (0.11.26) | Lin storage buffer |
| :--- | ---: | ---: |
| `ma_engine` | 1360 bytes | `ENGINE_STORAGE_BYTES = 4096` |
| `ma_sound` | 1024 bytes | `SOUND_STORAGE_BYTES = 4096` |
| `ma_device` | 3944 bytes | `DEVICE_STORAGE_BYTES = 8192` |

`Engine.InitWithLib` / `Device.InitWithLib` verify the loaded runtime reports the supported **0.11.x** ABI family before using these buffers. `AllocZeroed` uses `core.alloc` zero-initialization and returns `ERR_ALLOCATION_FAILED` on OOM. C ABI scalar/function-pointer types come from `core.ffi`; `std.ffi` is used only for C-string conversion helpers.

## Regenerating Raw Bindings

`src/raw.lin` is generated with [`bindgen`](https://github.com/lin-community/bindgen) from the curated ABI header `headers/miniaudio_api.h` (which mirrors `headers/miniaudio.h` v0.11.26):

```bash
bindgen --mode dynamic \
  --input headers/miniaudio_api.h \
  --output src/raw.lin \
  --lib miniaudio \
  --libs "libminiaudio.so,libminiaudio.dylib" \
  --env LIN_MINIAUDIO_LIB \
  --allow-prefix ma_ \
  --allow-prefix MA_ \
  --rename keep
```

When `clang` is installed, you can also pass `--clang` to use the Clang AST JSON frontend.

## Environment Variables

- `LIN_MINIAUDIO_LIB`: Optional explicit path to the `miniaudio` shared library (takes precedence over platform defaults).

## Benchmarks (`0.1.6`, Lin 0.22.0)

Measured via `lin bench --opt speed --time 100ms --samples 3 .` (`aarch64-macos`):

| Benchmark | Median | B/op | allocs/op |
| :--- | ---: | ---: | ---: |
| `BenchBytesPerFrameF32Stereo` | 5.3 ns | 0 B | 0 |
| `BenchEngineConfigValidateHeadless` | 11.3 ns | 0 B | 0 |
| `BenchResolveLibraryCandidatesMacOS` | 303.9 ns | 113 B | 2 |
| `BenchResultNameLookup` | 5.2 ns | 0 B | 0 |

## Development & Testing

All offline unit tests pass without any native library or audio hardware. When `LIN_MINIAUDIO_LIB` points to a built `miniaudio` shared library, end-to-end headless engine, WAV sound playback/spatialization, and `@NoGC` callback tests run automatically:

```bash
lin fmt --check .
lin check --deny-warnings --include-tests .
lin test --no-cache -v .
lin test --no-cache --opt speed -v .
lin test --no-cache --race .
lin test --no-cache --ubsan .
```

## License

Apache-2.0 (upstream `headers/miniaudio.h` is dual-licensed under MIT-0 / Public Domain).
