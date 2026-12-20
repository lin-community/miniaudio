/*
 * Curated self-contained miniaudio 0.11.26 C API declaration header for bindgen.
 * Derived from headers/miniaudio.h (v0.11.26) with exact C ABI struct layouts.
 *
 * Covers:
 * - Version, result codes, format/volume utilities
 * - High-level Engine API (init, read PCM frames, master volume/gain, listeners, fire-and-forget play)
 * - High-level Sound API (load, playback, volume/pan/pitch, looping, seeking, fading, 3D spatialization)
 * - Low-level Device API (device config, init/uninit, start/stop, state, master volume, real-time callback)
 */
#ifndef MINIAUDIO_API_H_
#define MINIAUDIO_API_H_

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* --- Basic integer & boolean typedefs --- */

typedef int8_t   ma_int8;
typedef uint8_t  ma_uint8;
typedef int16_t  ma_int16;
typedef uint16_t ma_uint16;
typedef int32_t  ma_int32;
typedef uint32_t ma_uint32;
typedef int64_t  ma_int64;
typedef uint64_t ma_uint64;
typedef ma_uint8 ma_bool8;
typedef ma_uint32 ma_bool32;
typedef ma_uint8 ma_channel;

/* --- Version & common constants --- */

#define MA_VERSION_MAJOR         0
#define MA_VERSION_MINOR         11
#define MA_VERSION_REVISION      26

#define MA_TRUE                  1
#define MA_FALSE                 0

#define MA_MIN_CHANNELS          1
#define MA_MAX_CHANNELS          254
#define MA_DEFAULT_CHANNELS      2
#define MA_DEFAULT_SAMPLE_RATE   48000
#define MA_ENGINE_MAX_LISTENERS  4
#define MA_LISTENER_INDEX_CLOSEST 0xFFFFFFFFu

/* --- Result codes --- */

typedef enum ma_result {
    MA_SUCCESS                        = 0,
    MA_ERROR                          = -1,
    MA_INVALID_ARGS                   = -2,
    MA_INVALID_OPERATION              = -3,
    MA_OUT_OF_MEMORY                  = -4,
    MA_OUT_OF_RANGE                   = -5,
    MA_ACCESS_DENIED                  = -6,
    MA_DOES_NOT_EXIST                 = -7,
    MA_ALREADY_EXISTS                 = -8,
    MA_TOO_MANY_OPEN_FILES            = -9,
    MA_INVALID_FILE                   = -10,
    MA_TOO_BIG                        = -11,
    MA_PATH_TOO_LONG                  = -12,
    MA_NAME_TOO_LONG                  = -13,
    MA_NOT_DIRECTORY                  = -14,
    MA_IS_DIRECTORY                   = -15,
    MA_DIRECTORY_NOT_EMPTY            = -16,
    MA_AT_END                         = -17,
    MA_NO_SPACE                       = -18,
    MA_BUSY                           = -19,
    MA_IO_ERROR                       = -20,
    MA_INTERRUPT                      = -21,
    MA_UNAVAILABLE                    = -22,
    MA_ALREADY_IN_USE                 = -23,
    MA_BAD_ADDRESS                    = -24,
    MA_BAD_SEEK                       = -25,
    MA_BAD_PIPE                       = -26,
    MA_DEADLOCK                       = -27,
    MA_TOO_MANY_LINKS                 = -28,
    MA_NOT_IMPLEMENTED                = -29,
    MA_NO_MESSAGE                     = -30,
    MA_BAD_MESSAGE                    = -31,
    MA_NO_DATA_AVAILABLE              = -32,
    MA_INVALID_DATA                   = -33,
    MA_TIMEOUT                        = -34,
    MA_NO_NETWORK                     = -35,
    MA_NOT_UNIQUE                     = -36,
    MA_NOT_SOCKET                     = -37,
    MA_NO_ADDRESS                     = -38,
    MA_BAD_PROTOCOL                   = -39,
    MA_PROTOCOL_UNAVAILABLE           = -40,
    MA_PROTOCOL_NOT_SUPPORTED         = -41,
    MA_PROTOCOL_FAMILY_NOT_SUPPORTED  = -42,
    MA_ADDRESS_FAMILY_NOT_SUPPORTED   = -43,
    MA_SOCKET_NOT_SUPPORTED           = -44,
    MA_CONNECTION_RESET               = -45,
    MA_ALREADY_CONNECTED              = -46,
    MA_NOT_CONNECTED                  = -47,
    MA_CONNECTION_REFUSED             = -48,
    MA_NO_HOST                        = -49,
    MA_IN_PROGRESS                    = -50,
    MA_CANCELLED                      = -51,
    MA_MEMORY_ALREADY_MAPPED          = -52,
    MA_CRC_MISMATCH                   = -100,
    MA_FORMAT_NOT_SUPPORTED           = -200,
    MA_DEVICE_TYPE_NOT_SUPPORTED      = -201,
    MA_SHARE_MODE_NOT_SUPPORTED       = -202,
    MA_NO_BACKEND                     = -203,
    MA_NO_DEVICE                      = -204,
    MA_API_NOT_FOUND                  = -205,
    MA_INVALID_DEVICE_CONFIG          = -206,
    MA_LOOP                           = -207,
    MA_BACKEND_NOT_ENABLED            = -208,
    MA_DEVICE_NOT_INITIALIZED         = -300,
    MA_DEVICE_ALREADY_INITIALIZED     = -301,
    MA_DEVICE_NOT_STARTED             = -302,
    MA_DEVICE_NOT_STOPPED             = -303,
    MA_FAILED_TO_INIT_BACKEND         = -400,
    MA_FAILED_TO_OPEN_BACKEND_DEVICE  = -401,
    MA_FAILED_TO_START_BACKEND_DEVICE = -402,
    MA_FAILED_TO_STOP_BACKEND_DEVICE  = -403
} ma_result;

/* --- Formats, modes & flags --- */

typedef enum ma_format {
    ma_format_unknown = 0,
    ma_format_u8      = 1,
    ma_format_s16     = 2,
    ma_format_s24     = 3,
    ma_format_s32     = 4,
    ma_format_f32     = 5,
    ma_format_count   = 6
} ma_format;

typedef enum ma_channel_mix_mode {
    ma_channel_mix_mode_rectangular    = 0,
    ma_channel_mix_mode_simple         = 1,
    ma_channel_mix_mode_custom_weights = 2,
    ma_channel_mix_mode_default        = 0
} ma_channel_mix_mode;

typedef enum ma_performance_profile {
    ma_performance_profile_low_latency  = 0,
    ma_performance_profile_conservative = 1
} ma_performance_profile;

typedef enum ma_resample_algorithm {
    ma_resample_algorithm_linear = 0,
    ma_resample_algorithm_custom = 1
} ma_resample_algorithm;

typedef enum ma_pan_mode {
    ma_pan_mode_balance = 0,
    ma_pan_mode_pan     = 1
} ma_pan_mode;

typedef enum ma_mono_expansion_mode {
    ma_mono_expansion_mode_duplicate = 0,
    ma_mono_expansion_mode_average   = 1,
    ma_mono_expansion_mode_stereo_only = 2,
    ma_mono_expansion_mode_default   = 0
} ma_mono_expansion_mode;

typedef enum ma_attenuation_model {
    ma_attenuation_model_none        = 0,
    ma_attenuation_model_inverse     = 1,
    ma_attenuation_model_linear      = 2,
    ma_attenuation_model_exponential = 3
} ma_attenuation_model;

typedef enum ma_positioning {
    ma_positioning_absolute = 0,
    ma_positioning_relative = 1
} ma_positioning;

typedef enum ma_device_type {
    ma_device_type_playback = 1,
    ma_device_type_capture  = 2,
    ma_device_type_duplex   = 3,
    ma_device_type_loopback = 4
} ma_device_type;

typedef enum ma_device_state {
    ma_device_state_uninitialized = 0,
    ma_device_state_stopped       = 1,
    ma_device_state_started       = 2,
    ma_device_state_starting      = 3,
    ma_device_state_stopping      = 4
} ma_device_state;

typedef enum ma_share_mode {
    ma_share_mode_shared    = 0,
    ma_share_mode_exclusive = 1
} ma_share_mode;

typedef enum ma_sound_flags {
    MA_SOUND_FLAG_STREAM                = 0x00000001,
    MA_SOUND_FLAG_DECODE                = 0x00000002,
    MA_SOUND_FLAG_ASYNC                 = 0x00000004,
    MA_SOUND_FLAG_WAIT_INIT             = 0x00000008,
    MA_SOUND_FLAG_UNKNOWN_LENGTH        = 0x00000010,
    MA_SOUND_FLAG_LOOPING               = 0x00000020,
    MA_SOUND_FLAG_NO_DEFAULT_ATTACHMENT = 0x00001000,
    MA_SOUND_FLAG_NO_PITCH              = 0x00002000,
    MA_SOUND_FLAG_NO_SPATIALIZATION     = 0x00004000
} ma_sound_flags;

/* --- Opaque handles --- */

typedef struct ma_engine ma_engine;
typedef struct ma_sound ma_sound;
typedef struct ma_sound ma_sound_group;
typedef struct ma_device ma_device;
typedef struct ma_context ma_context;
typedef struct ma_log ma_log;
typedef struct ma_node ma_node;
typedef struct ma_node_graph ma_node_graph;
typedef struct ma_resource_manager ma_resource_manager;
typedef struct ma_data_source ma_data_source;
typedef struct ma_fence ma_fence;
typedef struct ma_vfs ma_vfs;
typedef struct ma_device_id ma_device_id;
typedef struct ma_device_info ma_device_info;
typedef struct ma_device_descriptor ma_device_descriptor;
typedef struct ma_context_config ma_context_config;
typedef struct ma_sound_config ma_sound_config;
typedef struct ma_resampling_backend_vtable ma_resampling_backend_vtable;
typedef struct ma_device_notification ma_device_notification;

/* --- Callback types (MUST be @NoGC in real-time audio threads) --- */

typedef void (*ma_device_data_proc)(ma_device* pDevice, void* pOutput, const void* pInput, ma_uint32 frameCount);
typedef void (*ma_device_notification_proc)(const ma_device_notification* pNotification);
typedef void (*ma_stop_proc)(ma_device* pDevice);
typedef void (*ma_engine_process_proc)(void* pUserData, float* pFramesOut, ma_uint64 frameCount);
typedef void (*ma_sound_end_proc)(void* pUserData, ma_sound* pSound);

/* --- Value structs (exact ABI match with miniaudio.h 0.11.26) --- */

typedef struct ma_vec3f {
    float x;
    float y;
    float z;
} ma_vec3f;

typedef struct ma_allocation_callbacks {
    void* pUserData;
    void* onMalloc;
    void* onRealloc;
    void* onFree;
} ma_allocation_callbacks;

typedef struct ma_resampler_linear_config {
    ma_uint32 lpfOrder;
} ma_resampler_linear_config;

typedef struct ma_resampler_config {
    ma_format format;
    ma_uint32 channels;
    ma_uint32 sampleRateIn;
    ma_uint32 sampleRateOut;
    ma_resample_algorithm algorithm;
    ma_resampling_backend_vtable* pBackendVTable;
    void* pBackendUserData;
    ma_resampler_linear_config linear;
} ma_resampler_config;

typedef struct ma_device_config_playback {
    const ma_device_id* pDeviceID;
    ma_format format;
    ma_uint32 channels;
    ma_channel* pChannelMap;
    ma_channel_mix_mode channelMixMode;
    ma_bool32 calculateLFEFromSpatialChannels;
    ma_share_mode shareMode;
} ma_device_config_playback;

typedef struct ma_device_config_capture {
    const ma_device_id* pDeviceID;
    ma_format format;
    ma_uint32 channels;
    ma_channel* pChannelMap;
    ma_channel_mix_mode channelMixMode;
    ma_bool32 calculateLFEFromSpatialChannels;
    ma_share_mode shareMode;
} ma_device_config_capture;

typedef struct ma_device_config_wasapi {
    ma_int32 usage;
    ma_bool8 noAutoConvertSRC;
    ma_bool8 noDefaultQualitySRC;
    ma_bool8 noAutoStreamRouting;
    ma_bool8 noHardwareOffloading;
    ma_uint32 loopbackProcessID;
    ma_bool8 loopbackProcessExclude;
} ma_device_config_wasapi;

typedef struct ma_device_config_alsa {
    ma_bool32 noMMap;
    ma_bool32 noAutoFormat;
    ma_bool32 noAutoChannels;
    ma_bool32 noAutoResample;
} ma_device_config_alsa;

typedef struct ma_device_config_pulse {
    const char* pStreamNamePlayback;
    const char* pStreamNameCapture;
    int channelMap;
} ma_device_config_pulse;

typedef struct ma_device_config_coreaudio {
    ma_bool32 allowNominalSampleRateChange;
} ma_device_config_coreaudio;

typedef struct ma_device_config_opensl {
    ma_int32 streamType;
    ma_int32 recordingPreset;
    ma_bool32 enableCompatibilityWorkarounds;
} ma_device_config_opensl;

typedef struct ma_device_config_aaudio {
    ma_int32 usage;
    ma_int32 contentType;
    ma_int32 inputPreset;
    ma_int32 allowedCapturePolicy;
    ma_bool32 noAutoStartAfterReroute;
    ma_bool32 enableCompatibilityWorkarounds;
    ma_bool32 allowSetBufferCapacity;
} ma_device_config_aaudio;

typedef struct ma_device_config {
    ma_device_type deviceType;
    ma_uint32 sampleRate;
    ma_uint32 periodSizeInFrames;
    ma_uint32 periodSizeInMilliseconds;
    ma_uint32 periods;
    ma_performance_profile performanceProfile;
    ma_bool8 noPreSilencedOutputBuffer;
    ma_bool8 noClip;
    ma_bool8 noDisableDenormals;
    ma_bool8 noFixedSizedCallback;
    ma_device_data_proc dataCallback;
    ma_device_notification_proc notificationCallback;
    ma_stop_proc stopCallback;
    void* pUserData;
    ma_resampler_config resampling;
    ma_device_config_playback playback;
    ma_device_config_capture capture;
    ma_device_config_wasapi wasapi;
    ma_device_config_alsa alsa;
    ma_device_config_pulse pulse;
    ma_device_config_coreaudio coreaudio;
    ma_device_config_opensl opensl;
    ma_device_config_aaudio aaudio;
} ma_device_config;

typedef struct ma_engine_config {
    ma_resource_manager* pResourceManager;
    ma_context* pContext;
    ma_device* pDevice;
    ma_device_id* pPlaybackDeviceID;
    ma_device_data_proc dataCallback;
    ma_device_notification_proc notificationCallback;
    ma_log* pLog;
    ma_uint32 listenerCount;
    ma_uint32 channels;
    ma_uint32 sampleRate;
    ma_uint32 periodSizeInFrames;
    ma_uint32 periodSizeInMilliseconds;
    ma_uint32 gainSmoothTimeInFrames;
    ma_uint32 gainSmoothTimeInMilliseconds;
    ma_uint32 defaultVolumeSmoothTimeInPCMFrames;
    ma_uint32 preMixStackSizeInBytes;
    ma_allocation_callbacks allocationCallbacks;
    ma_bool32 noAutoStart;
    ma_bool32 noDevice;
    ma_mono_expansion_mode monoExpansionMode;
    ma_vfs* pResourceManagerVFS;
    ma_engine_process_proc onProcess;
    void* pProcessUserData;
    ma_resampler_config resourceManagerResampling;
    ma_resampler_config pitchResampling;
} ma_engine_config;

/* --- Version, result & utility functions --- */

extern void ma_version(ma_uint32* pMajor, ma_uint32* pMinor, ma_uint32* pRevision);
extern const char* ma_version_string(void);
extern const char* ma_result_description(ma_result result);
extern ma_uint32 ma_get_bytes_per_sample(ma_format format);
extern float ma_volume_linear_to_db(float factor);
extern float ma_volume_db_to_linear(float gain);

/* --- High-level Engine API --- */

extern ma_engine_config ma_engine_config_init(void);
extern ma_result ma_engine_init(const ma_engine_config* pConfig, ma_engine* pEngine);
extern void ma_engine_uninit(ma_engine* pEngine);
extern ma_result ma_engine_read_pcm_frames(ma_engine* pEngine, void* pFramesOut, ma_uint64 frameCount, ma_uint64* pFramesRead);
extern ma_result ma_engine_start(ma_engine* pEngine);
extern ma_result ma_engine_stop(ma_engine* pEngine);
extern ma_uint32 ma_engine_get_channels(const ma_engine* pEngine);
extern ma_uint32 ma_engine_get_sample_rate(const ma_engine* pEngine);
extern ma_uint64 ma_engine_get_time_in_pcm_frames(const ma_engine* pEngine);
extern ma_uint64 ma_engine_get_time_in_milliseconds(const ma_engine* pEngine);
extern ma_result ma_engine_set_time_in_pcm_frames(ma_engine* pEngine, ma_uint64 globalTime);
extern ma_result ma_engine_set_time_in_milliseconds(ma_engine* pEngine, ma_uint64 globalTime);
extern ma_result ma_engine_set_volume(ma_engine* pEngine, float volume);
extern float ma_engine_get_volume(ma_engine* pEngine);
extern ma_result ma_engine_set_gain_db(ma_engine* pEngine, float gainDB);
extern float ma_engine_get_gain_db(ma_engine* pEngine);
extern ma_uint32 ma_engine_get_listener_count(const ma_engine* pEngine);
extern ma_uint32 ma_engine_find_closest_listener(const ma_engine* pEngine, float absolutePosX, float absolutePosY, float absolutePosZ);
extern void ma_engine_listener_set_position(ma_engine* pEngine, ma_uint32 listenerIndex, float x, float y, float z);
extern ma_vec3f ma_engine_listener_get_position(const ma_engine* pEngine, ma_uint32 listenerIndex);
extern void ma_engine_listener_set_direction(ma_engine* pEngine, ma_uint32 listenerIndex, float x, float y, float z);
extern ma_vec3f ma_engine_listener_get_direction(const ma_engine* pEngine, ma_uint32 listenerIndex);
extern void ma_engine_listener_set_velocity(ma_engine* pEngine, ma_uint32 listenerIndex, float x, float y, float z);
extern ma_vec3f ma_engine_listener_get_velocity(const ma_engine* pEngine, ma_uint32 listenerIndex);
extern void ma_engine_listener_set_cone(ma_engine* pEngine, ma_uint32 listenerIndex, float innerAngleInRadians, float outerAngleInRadians, float outerGain);
extern void ma_engine_listener_get_cone(const ma_engine* pEngine, ma_uint32 listenerIndex, float* pInnerAngleInRadians, float* pOuterAngleInRadians, float* pOuterGain);
extern void ma_engine_listener_set_world_up(ma_engine* pEngine, ma_uint32 listenerIndex, float x, float y, float z);
extern ma_vec3f ma_engine_listener_get_world_up(const ma_engine* pEngine, ma_uint32 listenerIndex);
extern void ma_engine_listener_set_enabled(ma_engine* pEngine, ma_uint32 listenerIndex, ma_bool32 isEnabled);
extern ma_bool32 ma_engine_listener_is_enabled(const ma_engine* pEngine, ma_uint32 listenerIndex);
extern ma_result ma_engine_play_sound(ma_engine* pEngine, const char* pFilePath, ma_sound_group* pGroup);

/* --- High-level Sound API --- */

extern ma_result ma_sound_init_from_file(ma_engine* pEngine, const char* pFilePath, ma_uint32 flags, ma_sound_group* pGroup, ma_fence* pDoneFence, ma_sound* pSound);
extern ma_result ma_sound_init_copy(ma_engine* pEngine, const ma_sound* pExistingSound, ma_uint32 flags, ma_sound_group* pGroup, ma_sound* pSound);
extern void ma_sound_uninit(ma_sound* pSound);
extern ma_result ma_sound_start(ma_sound* pSound);
extern ma_result ma_sound_stop(ma_sound* pSound);
extern ma_result ma_sound_stop_with_fade_in_pcm_frames(ma_sound* pSound, ma_uint64 fadeLengthInFrames);
extern ma_result ma_sound_stop_with_fade_in_milliseconds(ma_sound* pSound, ma_uint64 fadeLengthInMilliseconds);
extern void ma_sound_reset_stop_time_and_fade(ma_sound* pSound);
extern void ma_sound_set_volume(ma_sound* pSound, float volume);
extern float ma_sound_get_volume(const ma_sound* pSound);
extern void ma_sound_set_pan(ma_sound* pSound, float pan);
extern float ma_sound_get_pan(const ma_sound* pSound);
extern void ma_sound_set_pan_mode(ma_sound* pSound, ma_pan_mode panMode);
extern ma_pan_mode ma_sound_get_pan_mode(const ma_sound* pSound);
extern void ma_sound_set_pitch(ma_sound* pSound, float pitch);
extern float ma_sound_get_pitch(const ma_sound* pSound);
extern void ma_sound_set_looping(ma_sound* pSound, ma_bool32 isLooping);
extern ma_bool32 ma_sound_is_looping(const ma_sound* pSound);
extern ma_bool32 ma_sound_is_playing(const ma_sound* pSound);
extern ma_bool32 ma_sound_at_end(const ma_sound* pSound);
extern ma_result ma_sound_seek_to_pcm_frame(ma_sound* pSound, ma_uint64 frameIndex);
extern ma_result ma_sound_seek_to_second(ma_sound* pSound, float seekPointInSeconds);
extern ma_result ma_sound_get_cursor_in_pcm_frames(const ma_sound* pSound, ma_uint64* pCursor);
extern ma_result ma_sound_get_length_in_pcm_frames(const ma_sound* pSound, ma_uint64* pLength);
extern ma_result ma_sound_get_cursor_in_seconds(const ma_sound* pSound, float* pCursor);
extern ma_result ma_sound_get_length_in_seconds(const ma_sound* pSound, float* pLength);
extern void ma_sound_set_fade_in_pcm_frames(ma_sound* pSound, float volumeBeg, float volumeEnd, ma_uint64 fadeLengthInFrames);
extern void ma_sound_set_fade_in_milliseconds(ma_sound* pSound, float volumeBeg, float volumeEnd, ma_uint64 fadeLengthInMilliseconds);
extern void ma_sound_set_spatialization_enabled(ma_sound* pSound, ma_bool32 enabled);
extern ma_bool32 ma_sound_is_spatialization_enabled(const ma_sound* pSound);
extern void ma_sound_set_pinned_listener_index(ma_sound* pSound, ma_uint32 listenerIndex);
extern ma_uint32 ma_sound_get_pinned_listener_index(const ma_sound* pSound);
extern ma_uint32 ma_sound_get_listener_index(const ma_sound* pSound);
extern void ma_sound_set_position(ma_sound* pSound, float x, float y, float z);
extern ma_vec3f ma_sound_get_position(const ma_sound* pSound);
extern void ma_sound_set_direction(ma_sound* pSound, float x, float y, float z);
extern ma_vec3f ma_sound_get_direction(const ma_sound* pSound);
extern void ma_sound_set_velocity(ma_sound* pSound, float x, float y, float z);
extern ma_vec3f ma_sound_get_velocity(const ma_sound* pSound);
extern void ma_sound_set_attenuation_model(ma_sound* pSound, ma_attenuation_model attenuationModel);
extern ma_attenuation_model ma_sound_get_attenuation_model(const ma_sound* pSound);
extern void ma_sound_set_positioning(ma_sound* pSound, ma_positioning positioning);
extern ma_positioning ma_sound_get_positioning(const ma_sound* pSound);
extern void ma_sound_set_rolloff(ma_sound* pSound, float rolloff);
extern float ma_sound_get_rolloff(const ma_sound* pSound);
extern void ma_sound_set_min_gain(ma_sound* pSound, float minGain);
extern float ma_sound_get_min_gain(const ma_sound* pSound);
extern void ma_sound_set_max_gain(ma_sound* pSound, float maxGain);
extern float ma_sound_get_max_gain(const ma_sound* pSound);
extern void ma_sound_set_min_distance(ma_sound* pSound, float minDistance);
extern float ma_sound_get_min_distance(const ma_sound* pSound);
extern void ma_sound_set_max_distance(ma_sound* pSound, float maxDistance);
extern float ma_sound_get_max_distance(const ma_sound* pSound);
extern void ma_sound_set_cone(ma_sound* pSound, float innerAngleInRadians, float outerAngleInRadians, float outerGain);
extern void ma_sound_get_cone(const ma_sound* pSound, float* pInnerAngleInRadians, float* pOuterAngleInRadians, float* pOuterGain);
extern void ma_sound_set_doppler_factor(ma_sound* pSound, float dopplerFactor);
extern float ma_sound_get_doppler_factor(const ma_sound* pSound);
extern void ma_sound_set_directional_attenuation_factor(ma_sound* pSound, float directionalAttenuationFactor);
extern float ma_sound_get_directional_attenuation_factor(const ma_sound* pSound);
extern ma_result ma_sound_set_end_callback(ma_sound* pSound, ma_sound_end_proc callback, void* pUserData);

/* --- Low-level Device API --- */

extern ma_device_config ma_device_config_init(ma_device_type deviceType);
extern ma_result ma_device_init(ma_context* pContext, const ma_device_config* pConfig, ma_device* pDevice);
extern void ma_device_uninit(ma_device* pDevice);
extern ma_result ma_device_start(ma_device* pDevice);
extern ma_result ma_device_stop(ma_device* pDevice);
extern ma_bool32 ma_device_is_started(const ma_device* pDevice);
extern ma_device_state ma_device_get_state(const ma_device* pDevice);
extern ma_result ma_device_set_master_volume(ma_device* pDevice, float volume);
extern ma_result ma_device_get_master_volume(ma_device* pDevice, float* pVolume);
extern ma_result ma_device_set_master_volume_db(ma_device* pDevice, float gainDB);
extern ma_result ma_device_get_master_volume_db(ma_device* pDevice, float* pGainDB);
extern ma_result ma_device_get_name(ma_device* pDevice, ma_device_type type, char* pName, size_t nameCap, size_t* pLengthNotIncludingNullTerminator);

#ifdef __cplusplus
}
#endif

#endif /* MINIAUDIO_API_H_ */
