#include <stdio.h>
#include <stdlib.h>

#include <inttypes.h>

#include <FLAC/stream_decoder.h>
//#include <opus/opus.h>
//#include <opusfile.h>

#ifdef __linux__
#   include <pthread.h>
#   include <pipewire/pipewire.h>
#   include <spa/param/audio/raw.h>
#   include <spa/param/audio/raw-utils.h>
#   include <spa/pod/builder.h>
#endif

#ifdef __win32
#   define WIN32_LEAN_AND_MEAN
#   include <windows.h>
#   include <audioclient.h>
#   include <audiopolicy.h>
#   include <audiosessiontypes.h>
#   include <mmdeviceapi.h>
#   include <combaseapi.h>
#endif


/* FLAC loader adapted from the official libFLAC example at: https://github.com/xiph/flac/blob/master/examples/c/decode/file/main.c
 * LibFLAC uses a callback system to store decoded PCM data
 */

/* Pipewire audio player functions are adapted from here: https://docs.pipewire.org/page_tutorial4.html
 * TODO: add OPUS loader
 * TODO: add WASAPI system (for windows)
 */

typedef struct AudioData {
    struct pw_main_loop* loop;
    struct pw_stream* stream;
    void* pcmBuf;
    size_t bufSize;
    size_t playbackPos;
    unsigned channels;
    unsigned rate;
    unsigned bps;
} AudioData;




/* --- OPUS DECODER --- */









/* --- FLAC DECODER --- */



static FLAC__StreamDecoderWriteStatus write_callback(const FLAC__StreamDecoder* decoder, const FLAC__Frame* frame, const FLAC__int32* const buffer[], void* clientData);
static void metadata_callback(const FLAC__StreamDecoder* decoder, const FLAC__StreamMetadata* metadata, void* clientData);
static void error_callback(const FLAC__StreamDecoder* decoder, FLAC__StreamDecoderErrorStatus status, void* clientData);

AudioData* getBufFromFlac(const char* file) {

    AudioData* data = (AudioData*)calloc(1, sizeof(AudioData));

    FLAC__bool ok = true;
    FLAC__StreamDecoder* decoder = 0;
    FLAC__StreamDecoderInitStatus initStatus;

    if ((decoder = FLAC__stream_decoder_new()) == NULL) {
        fprintf(stderr, "ERROR: allocating decoder\n");
        return NULL;
    }

    /* MD5 is a checksum algorithm. libFLAC can check all decompressed audio against the original MD5 checksum to detect any corruption */
    (void)FLAC__stream_decoder_set_md5_checking(decoder, true);

    initStatus = FLAC__stream_decoder_init_file(decoder, file, write_callback, metadata_callback, error_callback, /*client_data=*/data);
    if (initStatus != FLAC__STREAM_DECODER_INIT_STATUS_OK) ok = false;


    if (ok) ok = FLAC__stream_decoder_process_until_end_of_stream(decoder);

    FLAC__stream_decoder_delete(decoder);

    if (!ok) {
        free(data->pcmBuf);
        free(data);
        return NULL;
    }

    return data;
}

FLAC__StreamDecoderWriteStatus write_callback(const FLAC__StreamDecoder* decoder, const FLAC__Frame* frame,
                                              const FLAC__int32* const buffer[], void* clientData) {

    AudioData* data = (AudioData*)clientData;

    int samplesInFrame = frame->header.blocksize;
    int frameBytes = samplesInFrame * data->channels * (data->bps / 8);

    /* Guard against any buffer overflow */
    if (data->playbackPos + frameBytes > data->bufSize) {
        return FLAC__STREAM_DECODER_WRITE_STATUS_ABORT;
    }

    for (int sample = 0; sample < samplesInFrame; ++sample) {
        for (int channel = 0; channel < data->channels; ++channel) {

            /* the buffer is a 2d array holding samples for every channel */
            FLAC__int32 raw_sample = buffer[channel][sample];

            /* FLAC will store all audio in a buffer as 32-bit, convert to a buffer matching actual bit depth */
            if (data->bps == 16) {
                /* 16-bit data need no changes, just cast to uint16_t (top 2 bytes are blank) */
                int16_t converted = (int16_t)raw_sample;

                /* Store in buffer */
                int16_t* dst = (int16_t*)((char*)data->pcmBuf + data->playbackPos);
                *dst = converted;
                data->playbackPos += 2;  /* 16-bit = 2 bytes */
            }
            else if (data->bps == 24) {
                /* uint24_t is unfortunately not a thing, so now life is difficult.
                 * Pipewire handles this by wrapping it in a uint32_t & just having one padding byte at the end,
                 * which is technically wasting 8 bits of memory every time, but I have no choice really...
                 */
                int32_t* dst = (int32_t*)((char*)data->pcmBuf + data->playbackPos);
                *dst = raw_sample << 8;  /* Shift data to the top 3 bytes */
                data->playbackPos += 4;  /* 32-bit (but one of the bytes is always blank) = 4 bytes */
            }
            else if (data->bps == 32) {
                /* 32-bit data needs no changes */
                int32_t* dst = (int32_t*)((char*)data->pcmBuf + data->playbackPos);
                *dst = raw_sample;
                data->playbackPos += 4;  /* 32-bit = 4 bytes */
            }
        }
    }

    /* signal that we are done with the current frame, move to the next */
    return FLAC__STREAM_DECODER_WRITE_STATUS_CONTINUE;

}

void metadata_callback(const FLAC__StreamDecoder* decoder, const FLAC__StreamMetadata* metadata, void* clientData) {

    AudioData* data = (AudioData*)clientData;

    if (metadata->type == FLAC__METADATA_TYPE_STREAMINFO) {

        data->rate = metadata->data.stream_info.sample_rate;
        data->channels = metadata->data.stream_info.channels;
        data->bps = metadata->data.stream_info.bits_per_sample;

        FLAC__uint64 total_samples = metadata->data.stream_info.total_samples;

        data->bufSize = total_samples * data->channels * (data->bps / 8);
        data->pcmBuf = malloc(data->bufSize);
        data->playbackPos = 0;
    }
}

void error_callback(const FLAC__StreamDecoder* decoder, FLAC__StreamDecoderErrorStatus status, void* clientData) {
    (void)decoder, (void)clientData;

    fprintf(stderr, "Got error callback: %s\n", FLAC__StreamDecoderErrorStatusString[status]);

}


/* --- PIPEWIRE PLAYBACK SYSTEM --- */


/* callback, runs every time needed */
static void on_process(void* userdata) {

    AudioData* data = (AudioData*)userdata;

    struct pw_buffer* container; /* container holding audio data */

    /* Get an empty buffer from PipeWire to fill with audio */
    if ((container = pw_stream_dequeue_buffer(data->stream)) == NULL) {
        pw_log_warn("out of buffers: %m");
        return;
    }

    /* mem region with samples */
    struct spa_buffer* buf = container->buffer;

    /* NOTE:
     * FLAC can be either 16, 24 or 32 bit
     * OPUS is always 16-bit
     * The dst buffer should be able to handle the audio no matter its bit depth,
     * so it is typed as void
     */
    void* dst;
    if ((dst = buf->datas[0].data) == NULL) return;

    int stride = data->channels * (data->bps / 8);

    /* Calculate frames */
    int maxFrames = buf->datas[0].maxsize / stride;
    /* If PipeWire suggests a smaller amount, use that */
    if (container->requested) maxFrames = SPA_MIN(container->requested, maxFrames);

    size_t bytesRemaining = data->bufSize - data->playbackPos;
    int framesToWrite = SPA_MIN(maxFrames, (int)(bytesRemaining / stride));
    int bytesToWrite = framesToWrite * stride;

    /* Copy bytes directly */
    memcpy(dst, (char*)data->pcmBuf + data->playbackPos, bytesToWrite);
    data->playbackPos += bytesToWrite;

    /* Set chunk metadata */
    buf->datas[0].chunk->offset = 0;
    buf->datas[0].chunk->stride = stride;
    buf->datas[0].chunk->size = bytesToWrite;

    /* queue this buffer for playback */
    pw_stream_queue_buffer(data->stream, container);

    if (data->playbackPos >= data->bufSize) {
        /* End of track, stop playback */
        pw_main_loop_quit(data->loop);
        return;
    }
}

static const struct pw_stream_events stream_events = {
    .version = PW_VERSION_STREAM_EVENTS,
    .process = on_process,
};

/* run main loop in dedicated audio thread */
void* audio_thread_func(void* arg) {
    printf("Audio thread started\n");
    struct pw_main_loop* loop = (struct pw_main_loop*)arg;
    pw_main_loop_run(loop);
    return NULL;
}

void passBufToPw(AudioData* data) {

    data->playbackPos = 0; /* reset playback pos */

    const struct spa_pod* params[1];
    uint8_t buf[1024]; /* 1 KB */
    struct spa_pod_builder builder = SPA_POD_BUILDER_INIT(buf, sizeof(buf));

    /* Create loop for this playback session */
    data->loop = pw_main_loop_new(NULL);

    enum spa_audio_format pw_format;
    /* Determine PipeWire format */
    if (data->bps == 16) pw_format = SPA_AUDIO_FORMAT_S16;
    else if (data->bps == 24) pw_format = SPA_AUDIO_FORMAT_S24_32;
    else pw_format = SPA_AUDIO_FORMAT_S32;

    /* Create stream */
    data->stream = pw_stream_new_simple(
        pw_main_loop_get_loop(data->loop),
        "audio-src",
        pw_properties_new(
            PW_KEY_MEDIA_TYPE, "Audio",
            PW_KEY_MEDIA_CATEGORY, "Playback",
            PW_KEY_MEDIA_ROLE, "Music",
            NULL),
        &stream_events,
        data  /* Pass AudioData as userdata */
    );

    /* Build format */
    struct spa_audio_info_raw audio_info;
    audio_info.format = pw_format;
    audio_info.channels = data->channels;
    audio_info.rate = data->rate;
    params[0] = spa_format_audio_raw_build(&builder, SPA_PARAM_EnumFormat, &audio_info);

    /* Connect */
    pw_stream_connect(data->stream, PW_DIRECTION_OUTPUT, PW_ID_ANY,
                      (enum pw_stream_flags)(PW_STREAM_FLAG_AUTOCONNECT |
                      PW_STREAM_FLAG_MAP_BUFFERS |
                      PW_STREAM_FLAG_RT_PROCESS),
                      params, 1);

    pw_stream_set_active(data->stream, true);

    /* Start main loop in audio thread */
    pthread_t thread;
    pthread_create(&thread, NULL, audio_thread_func, data->loop);
    pthread_detach(thread);
}



/* --- COMMON FUNC DEFINITIONS --- */


void initAudio() {

    #ifdef __linux__
    pw_init(NULL, NULL);
    #endif
    #ifdef __win32
    /* does WASAPI need init? */
    #endif

}

/* accepted values: FLAC, OPUS */
const char* ASSET_TYPE = "FLAC"; /* TODO: make this user-customisable (probably through some JSON config) */

void playTrack(const char* file) {

    fprintf(stderr, "playTrack called with file: %s\n", file);

    AudioData* data = NULL;

    if (ASSET_TYPE == "FLAC") {
        data = getBufFromFlac(file);
    }
    else if (ASSET_TYPE == "OPUS") {
        //data = getBufFromOpus(file);
    }
    else printf("ERROR: unrecognised audio format specified, must be either FLAC or OPUS");

    #ifdef __linux__
    /* GNU/Linux uses libpipewire for audio playback
     * Main site: https://www.pipewire.org/
     * Docs: https://docs.pipewire.org/index.html
     * Source code: https://gitlab.freedesktop.org/pipewire/pipewire
     */
    passBufToPw(data);
    #endif
    #ifdef __win32

    passBufToWasapi(data); /* TODO: implement! */
    #endif

}


