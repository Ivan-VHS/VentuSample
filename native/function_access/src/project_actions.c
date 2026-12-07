#include "ivh/function_access.h"
#include "ventu_audio.h"

#include <stdio.h>
#include <string.h>

int fa_project_action_available(const char *id)
{
    return id != NULL && strcmp(id, "wav-inspect") == 0;
}

fa_action_result fa_project_action(const char *id, const char *request,
                                   char *output, size_t output_capacity)
{
    ventu_audio_buffer audio = {NULL, 0u, 0u, 0u};
    ventu_audio_stats stats;

    if (id == NULL || request == NULL || output == NULL || output_capacity == 0u) {
        return FA_ACTION_INVALID_ARGUMENT;
    }
    if (strcmp(id, "wav-inspect") != 0) {
        return FA_ACTION_NOT_AVAILABLE;
    }
    if (request[0] == '\0') {
        (void)snprintf(output, output_capacity, "Usage: run wav-inspect <path-to-pcm16-wav>");
        return FA_ACTION_INVALID_ARGUMENT;
    }
    if (ventu_audio_load_wav(request, &audio) != 0) {
        (void)snprintf(output, output_capacity,
            "WAV import failed. The C reader accepts bounded RIFF/WAVE PCM16 mono/stereo files.");
        return FA_ACTION_FAILED;
    }
    if (ventu_audio_measure(&audio, &stats) != 0) {
        ventu_audio_free(&audio);
        (void)snprintf(output, output_capacity, "Audio measurement rejected the loaded buffer.");
        return FA_ACTION_FAILED;
    }
    (void)snprintf(output, output_capacity,
        "WAV inspection completed (read-only).\n"
        "Frames: %zu\nSample rate: %u Hz\nChannels: %u\n"
        "Peak: %.6f\nRMS: %.6f\nDC: %.6f\nCrest: %.2f dB\n"
        "Clipped samples: %zu\nThe source file was not modified.",
        audio.frames, audio.sample_rate, audio.channels, stats.peak,
        stats.rms, stats.dc, stats.crest_db, stats.clipped_samples);
    ventu_audio_free(&audio);
    return FA_ACTION_OK;
}
