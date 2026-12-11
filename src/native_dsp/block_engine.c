#include "ventu_block_engine.h"
#include <float.h>
#include <math.h>
#include <string.h>
#define PI 3.14159265358979323846
static int valid(const float *x,size_t n){size_t i;if(!x||!n)return 0;for(i=0;i<n;i++)if(!isfinite((double)x[i]))return 0;return 1;}
int ventu_dsp_engine_init(ventu_dsp_engine *e,unsigned rate,unsigned block){if(!e||rate<8000u||rate>384000u||!block||block>65536u)return -1;e->backend=VENTU_DSP_BACKEND_SCALAR;e->sample_rate=rate;e->max_block_frames=block;return 0;}
const char *ventu_dsp_backend_name(ventu_dsp_backend b){return b==VENTU_DSP_BACKEND_SCALAR?"portable-c11-scalar":"unknown";}
static int engine_accepts_block(const ventu_dsp_engine *e,size_t n){
    return e && e->backend==VENTU_DSP_BACKEND_SCALAR &&
           e->sample_rate>=8000u && e->sample_rate<=384000u &&
           e->max_block_frames>0u && n>0u &&
           n<=(size_t)e->max_block_frames;
}
int ventu_dsp_engine_biquad_process(const ventu_dsp_engine *e,ventu_dsp_biquad *f,const float *in,float *out,size_t n){
    if(!engine_accepts_block(e,n))return -1;
    return ventu_dsp_biquad_process(f,in,out,n);
}
int ventu_dsp_engine_fir_process(const ventu_dsp_engine *e,ventu_dsp_fir *f,const float *in,float *out,size_t n){
    if(!engine_accepts_block(e,n))return -1;
    return ventu_dsp_fir_process(f,in,out,n);
}
int ventu_dsp_engine_limiter_process(const ventu_dsp_engine *e,ventu_dsp_limiter *l,const float *in,float *out,size_t n){
    if(!engine_accepts_block(e,n))return -1;
    return ventu_dsp_limiter_process(l,in,out,n);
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
