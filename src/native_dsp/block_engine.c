#include "ventu_block_engine.h"

#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define PI 3.14159265358979323846
#define VENTU_DSP_MAX_FIR_TAPS 4096u

static int valid_samples(const float *samples, size_t count)
{
    if (samples == NULL || count == 0u) return 0;

    for (size_t index = 0u; index < count; ++index) {
        if (!isfinite((double)samples[index])) return 0;
    }
    return 1;
}

int ventu_dsp_engine_init(ventu_dsp_engine *engine,
                          unsigned sample_rate,
                          unsigned max_block_frames)
{
    if (engine == NULL || sample_rate < 8000u || sample_rate > 384000u ||
        max_block_frames == 0u || max_block_frames > 65536u) {
        return -1;
    }

    engine->backend = VENTU_DSP_BACKEND_SCALAR;
    engine->sample_rate = sample_rate;
    engine->max_block_frames = max_block_frames;
    return 0;
}

const char *ventu_dsp_backend_name(ventu_dsp_backend backend)
{
    return backend == VENTU_DSP_BACKEND_SCALAR
        ? "portable-c11-scalar"
        : "unknown";
}

static int engine_accepts_block(const ventu_dsp_engine *engine, size_t count)
{
    return engine != NULL &&
        engine->backend == VENTU_DSP_BACKEND_SCALAR &&
        engine->sample_rate >= 8000u && engine->sample_rate <= 384000u &&
        engine->max_block_frames > 0u &&
        count > 0u && count <= (size_t)engine->max_block_frames;
}

int ventu_dsp_engine_biquad_process(const ventu_dsp_engine *engine,
                                    ventu_dsp_biquad *filter,
                                    const float *input,
                                    float *output,
                                    size_t count)
{
    if (!engine_accepts_block(engine, count)) return -1;
    return ventu_dsp_biquad_process(filter, input, output, count);
}

int ventu_dsp_engine_fir_process(const ventu_dsp_engine *engine,
                                 ventu_dsp_fir *filter,
                                 const float *input,
                                 float *output,
                                 size_t count)
{
    if (!engine_accepts_block(engine, count)) return -1;
    return ventu_dsp_fir_process(filter, input, output, count);
}

int ventu_dsp_engine_limiter_process(const ventu_dsp_engine *engine,
                                     ventu_dsp_limiter *limiter,
                                     const float *input,
                                     float *output,
                                     size_t count)
{
    if (!engine_accepts_block(engine, count)) return -1;
    return ventu_dsp_limiter_process(limiter, input, output, count);
}

int ventu_dsp_biquad_lowpass_init(ventu_dsp_biquad *filter,
                                  unsigned sample_rate,
                                  double frequency_hz,
                                  double q)
{
    double omega;
    double cosine;
    double sine;
    double alpha;
    double a0;

    if (filter == NULL || sample_rate < 8000u || sample_rate > 384000u ||
        !isfinite(frequency_hz) || !isfinite(q) ||
        frequency_hz <= 0.0 || frequency_hz >= (double)sample_rate * 0.49 ||
        q < 0.1 || q > 20.0) {
        return -1;
    }

    omega = 2.0 * PI * frequency_hz / (double)sample_rate;
    cosine = cos(omega);
    sine = sin(omega);
    alpha = sine / (2.0 * q);
    a0 = 1.0 + alpha;

    filter->b0 = ((1.0 - cosine) * 0.5) / a0;
    filter->b1 = (1.0 - cosine) / a0;
    filter->b2 = filter->b0;
    filter->a1 = (-2.0 * cosine) / a0;
    filter->a2 = (1.0 - alpha) / a0;
    filter->z1 = 0.0;
    filter->z2 = 0.0;
    return 0;
}

void ventu_dsp_biquad_reset(ventu_dsp_biquad *filter)
{
    if (filter != NULL) {
        filter->z1 = 0.0;
        filter->z2 = 0.0;
    }
}

int ventu_dsp_biquad_process(ventu_dsp_biquad *filter,
                             const float *input,
                             float *output,
                             size_t count)
{
    double z1;
    double z2;

    if (filter == NULL || !valid_samples(input, count) || output == NULL ||
        !isfinite(filter->b0) || !isfinite(filter->b1) ||
        !isfinite(filter->b2) || !isfinite(filter->a1) ||
        !isfinite(filter->a2) || !isfinite(filter->z1) ||
        !isfinite(filter->z2)) {
        return -1;
    }

    z1 = filter->z1;
    z2 = filter->z2;
    for (size_t index = 0u; index < count; ++index) {
        const double sample = (double)input[index];
        const double result = filter->b0 * sample + z1;
        const double next_z1 = filter->b1 * sample - filter->a1 * result + z2;
        const double next_z2 = filter->b2 * sample - filter->a2 * result;

        if (!isfinite(result) || !isfinite(next_z1) || !isfinite(next_z2) ||
            fabs(result) > (double)FLT_MAX) {
            return -2;
        }

        output[index] = (float)result;
        z1 = next_z1;
        z2 = next_z2;
    }

    filter->z1 = z1;
    filter->z2 = z2;
    return 0;
}

int ventu_dsp_fir_init(ventu_dsp_fir *filter,
                       const float *coefficients,
                       size_t taps,
                       float *state,
                       size_t state_capacity)
{
    if (filter == NULL || coefficients == NULL || state == NULL ||
        taps == 0u || taps > VENTU_DSP_MAX_FIR_TAPS ||
        state_capacity < taps) {
        return -1;
    }

    for (size_t index = 0u; index < taps; ++index) {
        if (!isfinite((double)coefficients[index])) return -1;
    }

    filter->coefficients = coefficients;
    filter->state = state;
    filter->taps = taps;
    filter->cursor = 0u;
    memset(state, 0, taps * sizeof(*state));
    return 0;
}

void ventu_dsp_fir_reset(ventu_dsp_fir *filter)
{
    if (filter != NULL && filter->state != NULL &&
        filter->taps > 0u && filter->taps <= VENTU_DSP_MAX_FIR_TAPS) {
        memset(filter->state, 0, filter->taps * sizeof(*filter->state));
        filter->cursor = 0u;
    }
}

int ventu_dsp_fir_process(ventu_dsp_fir *filter,
                          const float *input,
                          float *output,
                          size_t count)
{
    float next_state[VENTU_DSP_MAX_FIR_TAPS];
    size_t cursor;

    if (filter == NULL || filter->coefficients == NULL || filter->state == NULL ||
        filter->taps == 0u || filter->taps > VENTU_DSP_MAX_FIR_TAPS ||
        filter->cursor >= filter->taps ||
        !valid_samples(input, count) || output == NULL) {
        return -1;
    }

    /* Coefficients and history are caller-owned; validate them on every call. */
    for (size_t index = 0u; index < filter->taps; ++index) {
        if (!isfinite((double)filter->coefficients[index]) ||
            !isfinite((double)filter->state[index])) {
            return -1;
        }
    }

    memcpy(next_state, filter->state, filter->taps * sizeof(*next_state));
    cursor = filter->cursor;

    for (size_t index = 0u; index < count; ++index) {
        double accumulator = 0.0;

        next_state[cursor] = input[index];
        for (size_t tap = 0u; tap < filter->taps; ++tap) {
            const size_t position = (cursor + filter->taps - tap) % filter->taps;
            accumulator += (double)filter->coefficients[tap] *
                (double)next_state[position];
        }

        if (!isfinite(accumulator) || fabs(accumulator) > (double)FLT_MAX) {
            return -2;
        }

        output[index] = (float)accumulator;
        cursor = (cursor + 1u) % filter->taps;
    }

    /* Commit history only after every sample in the block has succeeded. */
    memcpy(filter->state, next_state, filter->taps * sizeof(*filter->state));
    filter->cursor = cursor;
    return 0;
}

int ventu_dsp_limiter_init(ventu_dsp_limiter *limiter,
                           unsigned sample_rate,
                           double threshold_db,
                           double attack_ms,
                           double release_ms)
{
    if (limiter == NULL || sample_rate < 8000u || sample_rate > 384000u ||
        !isfinite(threshold_db) || !isfinite(attack_ms) ||
        !isfinite(release_ms) || threshold_db < -60.0 || threshold_db > 0.0 ||
        attack_ms < 0.1 || attack_ms > 100.0 ||
        release_ms < 1.0 || release_ms > 2000.0) {
        return -1;
    }

    limiter->threshold = pow(10.0, threshold_db / 20.0);
    limiter->attack_coeff = exp(-1.0 / (0.001 * attack_ms * sample_rate));
    limiter->release_coeff = exp(-1.0 / (0.001 * release_ms * sample_rate));
    limiter->envelope = 0.0;
    return 0;
}

void ventu_dsp_limiter_reset(ventu_dsp_limiter *limiter)
{
    if (limiter != NULL) limiter->envelope = 0.0;
}

int ventu_dsp_limiter_process(ventu_dsp_limiter *limiter,
                              const float *input,
                              float *output,
                              size_t count)
{
    double envelope;

    if (limiter == NULL || !valid_samples(input, count) || output == NULL ||
        !isfinite(limiter->threshold) || !isfinite(limiter->attack_coeff) ||
        !isfinite(limiter->release_coeff) || !isfinite(limiter->envelope) ||
        limiter->threshold <= 0.0 ||
        limiter->attack_coeff < 0.0 || limiter->attack_coeff >= 1.0 ||
        limiter->release_coeff < 0.0 || limiter->release_coeff >= 1.0) {
        return -1;
    }

    envelope = limiter->envelope;
    for (size_t index = 0u; index < count; ++index) {
        const double level = fabs((double)input[index]);
        const double coefficient = level > envelope
            ? limiter->attack_coeff
            : limiter->release_coeff;
        double gain;

        envelope = coefficient * envelope + (1.0 - coefficient) * level;
        gain = envelope > limiter->threshold
            ? limiter->threshold / envelope
            : 1.0;
        if (level > limiter->threshold &&
            gain > limiter->threshold / level) {
            gain = limiter->threshold / level;
        }
        output[index] = (float)((double)input[index] * gain);
    }

    limiter->envelope = envelope;
    return 0;
}

int ventu_dsp_measure_block(const float *samples,
                            size_t count,
                            ventu_dsp_block_stats *stats)
{
    size_t valid_count = 0u;
    double sum = 0.0;
    double squared_sum = 0.0;
    ventu_dsp_block_stats result = {0.0, 0.0, 0.0, 0u};

    if (samples == NULL || count == 0u || stats == NULL) return -1;

    for (size_t index = 0u; index < count; ++index) {
        const double sample = (double)samples[index];
        double magnitude;

        if (!isfinite(sample)) {
            ++result.non_finite_samples;
            continue;
        }

        ++valid_count;
        magnitude = fabs(sample);
        if (magnitude > result.peak) result.peak = magnitude;
        sum += sample;
        squared_sum += sample * sample;
    }

    if (valid_count == 0u) {
        *stats = result;
        return -2;
    }

    result.dc = sum / (double)valid_count;
    result.rms = sqrt(squared_sum / (double)valid_count);
    *stats = result;
    return 0;
}
int ventu_dsp_biquad_lowpass_init(ventu_dsp_biquad*f,unsigned rate,double hz,double q){double w,c,s,a,a0;if(!f||rate<8000u||rate>384000u||!isfinite(hz)||!isfinite(q)||hz<=0.0||hz>=rate*0.49||q<0.1||q>20.0)return -1;w=2.0*PI*hz/rate;c=cos(w);s=sin(w);a=s/(2.0*q);a0=1.0+a;f->b0=((1.0-c)*0.5)/a0;f->b1=(1.0-c)/a0;f->b2=f->b0;f->a1=(-2.0*c)/a0;f->a2=(1.0-a)/a0;f->z1=f->z2=0.0;return 0;}
void ventu_dsp_biquad_reset(ventu_dsp_biquad*f){if(f)f->z1=f->z2=0.0;}
int ventu_dsp_biquad_process(ventu_dsp_biquad *filter,
                                const float *input, float *output,
                                size_t count)
{
    size_t index;
    double z1;
    double z2;

    if (filter == NULL || !valid(input, count) || output == NULL ||
        !isfinite(filter->b0) || !isfinite(filter->b1) ||
        !isfinite(filter->b2) || !isfinite(filter->a1) ||
        !isfinite(filter->a2) || !isfinite(filter->z1) ||
        !isfinite(filter->z2)) {
        return -1;
    }

    /* Preflight the entire block before touching output or filter history. */
    z1 = filter->z1;
    z2 = filter->z2;
    for (index = 0u; index < count; ++index) {
        const double sample = (double)input[index];
        const double value = filter->b0 * sample + z1;
        const double next_z1 = filter->b1 * sample - filter->a1 * value + z2;
        const double next_z2 = filter->b2 * sample - filter->a2 * value;
        if (!isfinite(value) || !isfinite(next_z1) || !isfinite(next_z2) ||
            fabs(value) > FLT_MAX) return -2;
        z1 = next_z1;
        z2 = next_z2;
    }

    /* The same finite sequence is now safe to publish. Exact in-place
     * input/output processing is supported. */
    z1 = filter->z1;
    z2 = filter->z2;
    for (index = 0u; index < count; ++index) {
        const double sample = (double)input[index];
        const double value = filter->b0 * sample + z1;
        const double next_z1 = filter->b1 * sample - filter->a1 * value + z2;
        const double next_z2 = filter->b2 * sample - filter->a2 * value;
        output[index] = (float)value;
        z1 = next_z1;
        z2 = next_z2;
    }
    filter->z1 = z1;
    filter->z2 = z2;
    return 0;
}
int ventu_dsp_fir_init(ventu_dsp_fir*f,const float*c,size_t taps,float*state,size_t cap){size_t i;if(!f||!c||!state||!taps||taps>4096u||cap<taps)return -1;for(i=0;i<taps;i++)if(!isfinite((double)c[i]))return -1;f->coefficients=c;f->state=state;f->taps=taps;f->cursor=0;memset(state,0,taps*sizeof(*state));return 0;}
void ventu_dsp_fir_reset(ventu_dsp_fir*f){if(f&&f->state&&f->taps&&f->taps<=4096u){memset(f->state,0,f->taps*sizeof(*f->state));f->cursor=0;}}
int ventu_dsp_fir_process(ventu_dsp_fir *filter,
                            const float *input, float *output, size_t count)
{
    float staged_state[4096];
    size_t index;
    size_t tap;
    size_t cursor;

    if (filter == NULL || filter->coefficients == NULL || filter->state == NULL ||
        filter->taps == 0u || filter->taps > 4096u ||
        filter->cursor >= filter->taps || !valid(input, count) || output == NULL) {
        return -1;
    }

    memcpy(staged_state, filter->state, filter->taps * sizeof(staged_state[0]));
    cursor = filter->cursor;

    /* First pass uses private history and validates every result. */
    for (index = 0u; index < count; ++index) {
        double accumulator = 0.0;
        staged_state[cursor] = input[index];
        for (tap = 0u; tap < filter->taps; ++tap) {
            const size_t position = (cursor + filter->taps - tap) % filter->taps;
            accumulator += (double)filter->coefficients[tap] *
                (double)staged_state[position];
        }
        if (!isfinite(accumulator) || fabs(accumulator) > FLT_MAX) return -2;
        cursor = (cursor + 1u) % filter->taps;
    }

    /* Re-run into bounded scratch history, publishing only after preflight. */
    memcpy(staged_state, filter->state, filter->taps * sizeof(staged_state[0]));
    cursor = filter->cursor;
    for (index = 0u; index < count; ++index) {
        double accumulator = 0.0;
        staged_state[cursor] = input[index];
        for (tap = 0u; tap < filter->taps; ++tap) {
            const size_t position = (cursor + filter->taps - tap) % filter->taps;
            accumulator += (double)filter->coefficients[tap] *
                (double)staged_state[position];
        }
        output[index] = (float)accumulator;
        cursor = (cursor + 1u) % filter->taps;
    }

    memcpy(filter->state, staged_state, filter->taps * sizeof(staged_state[0]));
    filter->cursor = cursor;
    return 0;
}
int ventu_dsp_limiter_init(ventu_dsp_limiter*l,unsigned rate,double db,double attack,double release){if(!l||rate<8000u||rate>384000u||!isfinite(db)||!isfinite(attack)||!isfinite(release)||db< -60.0||db>0.0||attack<0.1||attack>100.0||release<1.0||release>2000.0)return -1;l->threshold=pow(10.0,db/20.0);l->attack_coeff=exp(-1.0/(0.001*attack*rate));l->release_coeff=exp(-1.0/(0.001*release*rate));l->envelope=0.0;return 0;}
void ventu_dsp_limiter_reset(ventu_dsp_limiter*l){if(l)l->envelope=0.0;}
int ventu_dsp_limiter_process(ventu_dsp_limiter*l,const float*in,float*out,size_t n){size_t i;double env;if(!l||!valid(in,n)||!out||!isfinite(l->threshold)||!isfinite(l->attack_coeff)||!isfinite(l->release_coeff)||!isfinite(l->envelope)||l->threshold<=0.0||l->attack_coeff<0.0||l->attack_coeff>=1.0||l->release_coeff<0.0||l->release_coeff>=1.0)return -1;env=l->envelope;for(i=0;i<n;i++){double level=fabs((double)in[i]),coef=level>env?l->attack_coeff:l->release_coeff;double gain;env=coef*env+(1.0-coef)*level;gain=env>l->threshold?l->threshold/env:1.0;if(level>l->threshold&&gain>l->threshold/level)gain=l->threshold/level;out[i]=(float)((double)in[i]*gain);}l->envelope=env;return 0;}
int ventu_dsp_measure_block(const float*x,size_t n,ventu_dsp_block_stats*s){size_t i,valid_n=0;double sum=0.0,sq=0.0;if(!x||!n||!s)return -1;memset(s,0,sizeof(*s));for(i=0;i<n;i++){double v=x[i],a;if(!isfinite(v)){s->non_finite_samples++;continue;}valid_n++;a=fabs(v);if(a>s->peak)s->peak=a;sum+=v;sq+=v*v;}if(!valid_n)return -2;s->dc=sum/valid_n;s->rms=sqrt(sq/valid_n);return 0;}
