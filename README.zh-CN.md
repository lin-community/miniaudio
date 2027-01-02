# miniaudio

[English](README.md) | 简体中文

[miniaudio](https://miniaud.io/)（`v0.11.26`）C API 动态 FFI 绑定与惯用 Lin 封装库，覆盖高阶音频引擎/声音播放、3D 空间化与低阶音频设备 I/O。要求 Lin `>=0.22.0`（已在 `Lin 0.22.0` 验证），依赖 `lin-community/dynload`（`>=0.1.7`）。

底层绑定（`src/raw_types.lin`、`src/raw.lin`、`src/raw_api.lin`、`src/raw_engine_api.lin`、`src/raw_sound_api.lin`、`src/raw_device_api.lin`）源自 `bindgen --mode dynamic` 对 `headers/miniaudio_api.h`（整理自官方归档 `headers/miniaudio.h` v0.11.26）的生成结果，基于 `core.ffi` C ABI 类型、`core.alloc`、`dynload` 与 `LoadLibraryA`/`dlopen` 运行时加载，无编译期 C 工具链依赖。

## 安装

```toml
[dependencies]
"lin-community/miniaudio" = "0.1.6"
```

## 特性

- **动态加载（`dynload`）**：运行时通过 `lin-community/dynload` 跨平台探测并加载 `miniaudio`（`miniaudio.dll` / `libminiaudio.so` / `libminiaudio.dylib`），支持 `LIN_MINIAUDIO_LIB` 环境变量覆盖。
- **高阶 `Engine` 与 `Sound` API**：
  - `Engine.InitDefault()` / `Engine.Init(config)` / `EngineConfig.Headless(channels, sampleRate)`（无需音频硬件即可离线混音）。
  - 即发即弃 `engine.PlaySound(path)`，以及通过 `engine.LoadSound(path, flags)` 与 `sound.Clone(flags)` 创建可控 `Sound`。
  - 播放控制（`Start`、`Stop`、`StopWithFadeMs`、`SeekToPcmFrame`、`SeekToSecond`）、音量/声像/音高/循环、游标/长度查询与淡入淡出。
  - `Engine` 听者与 `Sound` 声源完整 3D 空间化参数（`Vec3`、`Cone`、位置/朝向/速度/上方向、衰减模型、定位模式、滚降系数、最小/最大增益与距离、多普勒因子）。
- **低阶 `Device` API**：
  - `DeviceConfig.Playback` / `Capture` / `Duplex`，支持采样格式、声道数、采样率、周期大小、性能配置、共享模式与实时数据回调。
  - `Device.Init`、`Start`、`Stop`、`IsStarted`、`State`、`SetMasterVolume`/`MasterVolume`、`SetMasterVolumeDb`/`MasterVolumeDb`、`Name`。
- **惯用 `defer` 资源管理**：`Engine`、`Sound` 与 `Device` 均提供适合 `defer` 的幂等 `Close()` 方法。

## 构建 `miniaudio` 动态库

上游 `miniaudio` 以单头文件 C 库（`headers/miniaudio.h`）分发，需在定义 `MINIAUDIO_IMPLEMENTATION` 与 `MA_DLL` 后编译为动态库（`miniaudio.dll` / `libminiaudio.so` / `libminiaudio.dylib`）。

### 使用内置脚本

**Windows（PowerShell，支持 `gcc` / `clang` / `cl`）：**

```powershell
.\scripts\build_shared.ps1 -OutDir .
$env:LIN_MINIAUDIO_LIB = (Resolve-Path .\miniaudio.dll).Path
```

**Linux / macOS（Bash）：**

```bash
./scripts/build_shared.sh .
export LIN_MINIAUDIO_LIB="$(pwd)/libminiaudio.so"     # Linux
# export LIN_MINIAUDIO_LIB="$(pwd)/libminiaudio.dylib" # macOS
```

### 单行手动编译

创建 3 行文件 `miniaudio_impl.c`：

```c
#define MINIAUDIO_IMPLEMENTATION
#define MA_DLL
#include "miniaudio.h"
```

然后按平台编译：

- **Linux**：`cc -O2 -fPIC -shared -I headers miniaudio_impl.c -o libminiaudio.so -lpthread -lm -ldl`
- **macOS**：`cc -O2 -fPIC -dynamiclib -I headers miniaudio_impl.c -o libminiaudio.dylib -framework CoreFoundation -framework CoreAudio -framework AudioToolbox -lpthread -lm`
- **Windows（MinGW/GCC）**：`gcc -O2 -shared -I headers miniaudio_impl.c -o miniaudio.dll -lole32 -luser32`
- **Windows（MSVC）**：`cl /O2 /LD /I headers miniaudio_impl.c /Fe:miniaudio.dll /link ole32.lib user32.lib`

## 实时音频回调 `@NoGC` 约束

> **重要**：miniaudio 会从操作系统实时音频线程直接调用 `AudioDataCallback`（`ma_device_data_proc`）、`EngineProcessCallback`（`ma_engine_process_proc`）与 `SoundEndCallback`（`ma_sound_end_proc`）。

传入回调的 Lin 函数**必须**遵守以下规则：

1. **标注 `@NoGC`**：由 Lin 编译器静态保证零 GC 分配与无 GC 安全点停顿。
2. **禁止堆分配与阻塞调用**：不得构造 `String`、`List`、`Map`、`box`，也不得加阻塞互斥锁或执行磁盘/网络 I/O。
3. **使用 `core.atomic` 或预分配原始缓冲**：通过 `userData` 传递的原子变量或无锁环形缓冲区与主线程通信。
4. **切勿在 `SoundEndCallback` 内销毁或重启声音**：设置原子标志并在主线程处理清理。
5. **使用 `ffi.CFunc.Of(...)` 转换为 C 函数指针**：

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
	unsafe {
		_ = gFramesProcessed.FetchAdd(frameCount as I64)
	}
}
```

## 快速示例

### 高阶 Engine、Sound 与 3D 空间化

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

### 低阶音频设备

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

## 不透明结构体存储边界

`ma_engine`、`ma_sound` 与 `ma_device` 为不透明 C 结构体，封装层将其放入原始堆缓冲中。对照上游 miniaudio **0.11.26**：

| C 类型 | `sizeof`（0.11.26） | Lin 存储缓冲 |
| :--- | ---: | ---: |
| `ma_engine` | 1360 bytes | `ENGINE_STORAGE_BYTES = 4096` |
| `ma_sound` | 1024 bytes | `SOUND_STORAGE_BYTES = 4096` |
| `ma_device` | 3944 bytes | `DEVICE_STORAGE_BYTES = 8192` |

`Engine.InitWithLib` / `Device.InitWithLib` 在使用缓冲前校验运行时报告的 **0.11.x** ABI 系列。`AllocZeroed` 基于 `core.alloc` 零初始化并在 OOM 时返回 `ERR_ALLOCATION_FAILED`。C ABI 标量与函数指针类型来自 `core.ffi`，`std.ffi` 仅用于 C 字符串转换辅助函数。

## 重新生成原始绑定

使用 [`bindgen`](https://github.com/lin-community/bindgen) 从整理后的 ABI 头文件 `headers/miniaudio_api.h`（对应 `headers/miniaudio.h` v0.11.26）生成 `src/raw.lin`：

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

若本机安装了 `clang`，也可传入 `--clang` 使用 Clang AST JSON 前端。

## 环境变量

- `LIN_MINIAUDIO_LIB`：可选，显式指定 `miniaudio` 动态库路径（优先于平台默认探测路径）。

## 基准测试（`0.1.6`，Lin 0.22.0）

通过 `lin bench --opt speed --time 100ms --samples 3 .`（`aarch64-macos`）实测：

| 基准项 | 中位数 | B/op | allocs/op |
| :--- | ---: | ---: | ---: |
| `BenchBytesPerFrameF32Stereo` | 5.3 ns | 0 B | 0 |
| `BenchEngineConfigValidateHeadless` | 11.3 ns | 0 B | 0 |
| `BenchResolveLibraryCandidatesMacOS` | 303.9 ns | 113 B | 2 |
| `BenchResultNameLookup` | 5.2 ns | 0 B | 0 |

## 开发与测试

无需原生动态库或音频硬件即可运行全部离线单元测试；当 `LIN_MINIAUDIO_LIB` 指向已编译的 `miniaudio` 动态库时，端到端无头音频引擎、WAV 播放/空间化与 `@NoGC` 回调测试会自动运行：

```bash
lin fmt --check .
lin check --deny-warnings --include-tests .
lin test --no-cache -v .
lin test --no-cache --opt speed -v .
lin test --no-cache --race .
lin test --no-cache --ubsan .
```

## 许可证

Apache-2.0（上游 `headers/miniaudio.h` 采用 MIT-0 / Public Domain 双许可）。
