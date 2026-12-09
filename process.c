#include "process.h"
#include <stdatomic.h>
#include <stdio.h>
#include <complex.h>
#include <math.h>
#include <ncurses.h>
#include "window.h"

#define PI 3.1415926535897932384626

ringbuffer rb;
snd_pcm_t *capture_handle;
snd_pcm_hw_params_t *hw_params;
snd_pcm_format_t format;
atomic_bool keep_recording;
sem_t semi;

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

void *listen(void *arg) {
    int buffer_frames = 8192;
    size_t size = buffer_frames * (snd_pcm_format_width(format) / 8) * 2;
    char *buffer = (char*)malloc(size);

    bool k = atomic_load_explicit(&keep_recording, memory_order_acquire);

    while (k) {
        snd_pcm_sframes_t frames_read = snd_pcm_readi(capture_handle, buffer, buffer_frames);
        
        if (frames_read < 0) {
            if (frames_read == -EPIPE) {
                fprintf(stderr, "Overrun occurred! Preparing interface again...\n");
                snd_pcm_prepare(capture_handle);
            } else {
                fprintf(stderr, "Error from read: %s\n", snd_strerror(frames_read));
                sem_post(&semi);
                atomic_store_explicit(&keep_recording, 0, memory_order_release);
                break;
            }
        } else if (frames_read != buffer_frames) {
            fprintf(stderr, "Short read, read %ld frames\n", frames_read);
            write_to(&rb, buffer, frames_read * (snd_pcm_format_width(format) / 8) * 2);
        } else {
            write_to(&rb, buffer, frames_read * (snd_pcm_format_width(format) / 8) * 2);
        }
        k = atomic_load_explicit(&keep_recording, memory_order_acquire);
    }
    free(buffer);
    return NULL;
}

void *to_disk(void *arg) {
    int buffer_frames = 8192;
    float rate = 44100;
    size_t size = buffer_frames * (snd_pcm_format_width(format) / 8) * 2;

    unsigned char *d = (unsigned char*)malloc(size);
    float *lc = (float*)malloc(buffer_frames * sizeof(float));
    float *rc = (float*)malloc(buffer_frames * sizeof(float));

    if (!d || !lc || !rc)
        return NULL;

    bool k = atomic_load_explicit(&keep_recording, memory_order_acquire);

    // Array of note frequencies in Hz (octaves 2 through 6)
    const float note_frequencies[] = {
        // Octave 2
        65.41f, 69.30f, 73.42f, 77.78f, 82.41f, 87.31f, 92.50f, 98.00f, 103.83f, 110.00f, 116.54f, 123.47f,
        // Octave 3
        130.81f, 138.59f, 146.83f, 155.56f, 164.81f, 174.61f, 185.00f, 196.00f, 207.65f, 220.00f, 233.08f, 246.94f,
        // Octave 4
        261.63f, 277.18f, 293.66f, 311.13f, 329.63f, 349.23f, 369.99f, 392.00f, 415.30f, 440.00f, 466.16f, 493.88f,
        // Octave 5
        523.25f, 554.37f, 587.33f, 622.25f, 659.26f, 698.46f, 739.99f, 783.99f, 830.61f, 880.00f, 932.33f, 987.77f,
        // Octave 6
        1046.50f, 1108.73f, 1174.66f, 1244.51f, 1318.51f, 1396.91f, 1479.98f, 1567.98f, 1661.22f, 1760.00f, 1864.66f, 1975.53f
    };

// Array of corresponding note names
    const char *note_names[] = {
        // Octave 2
        "C2", "C#2", "D2", "D#2", "E2", "F2", "F#2", "G2", "G#2", "A2", "A#2", "B2",
        // Octave 3
        "C3", "C#3", "D3", "D#3", "E3", "F3", "F#3", "G3", "G#3", "A3", "A#3", "B3",
        // Octave 4
        "C4", "C#4", "D4", "D#4", "E4", "F4", "F#4", "G4", "G#4", "A4", "A#4", "B4",
        // Octave 5
        "C5", "C#5", "D5", "D#5", "E5", "F5", "F#5", "G5", "G#5", "A5", "A#5", "B5",
        // Octave 6
        "C6", "C#6", "D6", "D#6", "E6", "F6", "F#6", "G6", "G#6", "A6", "A#6", "B6"
    };

    while (k) {
        sem_wait(&semi);
        uint read_bytes = read_from(&rb, d, size);

        k = atomic_load_explicit(&keep_recording, memory_order_acquire);

        if (read_bytes != size)
            continue;

        //32768
        for (size_t i = 0; i < read_bytes; i += 4) {
            lc[i / 4] = (*(short*)(d + i)) / 32768.0f;
            rc[i / 4] = (*(short*)(d + i + 2)) / 32768.0f;
        } // test for D5
        
        float meanl = 0, meanr = 0;

        for (int i = 0; i < buffer_frames; ++i) {
            meanl += lc[i];
            meanr += rc[i];
        }

        meanl /= buffer_frames;
        meanr /= buffer_frames;

        for (int i = 0; i < buffer_frames; ++i) {
            lc[i] -= meanl;
            lc[i] = (0.5 - 0.5 * cosf(2 * PI * i / (buffer_frames - 1))) * lc[i];

            rc[i] -= meanr;
            rc[i] = (0.5 - 0.5 * cosf(2 * PI * i / (buffer_frames - 1))) * rc[i];
        }

        float *mlc = magnitude(fft(lc, buffer_frames), buffer_frames / 2);
        float *mrc = magnitude(fft(rc, buffer_frames), buffer_frames / 2);

        memcpy(lc, mlc, sizeof(float) * buffer_frames / 2); // lc, rc - originals
        memcpy(rc, mrc, sizeof(float) * buffer_frames / 2);

        hps(mlc, buffer_frames / 2, 5);
        hps(mrc, buffer_frames / 2, 5);

        float frql = base_freq(mlc, lc, buffer_frames / 2, rate, buffer_frames), 
        frqr = base_freq(mrc, rc, buffer_frames / 2, rate, buffer_frames);

        float frq = (frql + frqr) / 2.0f;

        draw_note_menu(win, frq, note_frequencies, note_names);

        free(mlc);
        free(mrc);
    }
    
    free(d);
    free(lc);
    free(rc);
    return NULL;
}