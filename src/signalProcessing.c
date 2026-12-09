#include "../libs/signalProcessing.h"
#include <stdlib.h>
#include <math.h>

float complex* fft(float *vec, int n) {
    if (n == 1) {
        float complex *p = (float complex*)malloc(sizeof(float complex));
        if (!p)
            return NULL;
        *p = vec[0];
        return p;
    }
    
    float *e = (float*)malloc((n >> 1) * sizeof(float));
    float *o = (float*)malloc((n >> 1) * sizeof(float));

    if (!e || !o)
        return NULL;

    for (int i = 0; 2 * i < n; ++i) {
        e[i] = vec[2 * i];
        o[i] = vec[2 * i + 1];
    }

    float complex *ze = fft(e, n >> 1);
    float complex *zo = fft(o, n >> 1);

    free(e);
    free(o);

    float complex omega = cexp(-2.0f * PI*I/n);
    float complex *c = (float complex*)malloc(n * sizeof(float complex));

    if (!c)
        return NULL;

    for (int k = 0; 2 * k < n; ++k) {
        c[k] = ze[k] + cpowf(omega, k) * zo[k];
        c[k + (n >> 1)] = ze[k] - cpowf(omega, k) * zo[k];
    }

    free(ze);
    free(zo);

    return c;
}

float* magnitude(float complex* v, int n) {
    float* rez = (float*)malloc(n * sizeof(float));

    if (!rez)
        return NULL;
    
    for (int i = 0; i < n; ++i)
        rez[i] = cabsf(v[i]);
    free(v);
    return rez;
}

void hps(float* mag, int n, int nr_harm) {
    int u = n / nr_harm;
    for (int i = 0; i < u; ++i)
        for (int k = 2; k <= nr_harm; ++k) {
            float mx = mag[i * k];

            if (k * i - 1 >= 0 && mag[i * k - 1] > mx)
                mx = mag[i * k - 1];
            
            if (k * i + 1 < n && mag[i * k + 1] > mx)
                mx = mag[i * k + 1];
            
            mag[i] *= mx;
        }
    
    for (int i = u; i < n; ++i)
        mag[i] = 0.0f;
}

float base_freq(float* hps, float* fft, int n, float sample_rate, int buffer_frames) {
    float mx = -1.0f;
    int peaki = -1;

    for (int i = 1; i < n - 1; ++i) {
        if (hps[i] > mx) {
            mx = hps[i];
            peaki = i;
        }
    }

    if (mx < 1e-4) {
        return 0.0f;
    }

    float d = fft[peaki + 1] - fft[peaki - 1], 
        denom = 2.0f * (2.0f * fft[peaki] - fft[peaki - 1] - fft[peaki + 1]);
    
    if (fabsf(denom) < 1e-3)
        return (float)peaki * (sample_rate / buffer_frames);
    
    float t = d / denom;

    t = t < -0.5? -0.5 : t;
    t = t > 0.5? 0.5 : t;

    return (peaki + t) * (sample_rate / (float)buffer_frames);
}