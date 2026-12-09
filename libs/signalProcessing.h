#ifndef signal
#define signal

#include <complex.h>

#define PI 3.1415926535897932384626

float complex* fft(float *vec, int n);
float base_freq(float* hps, float* fft, int n, float sample_rate, int buffer_frames);
void hps(float* mag, int n, int nr_harm);
float* magnitude(float complex* v, int n);

#endif