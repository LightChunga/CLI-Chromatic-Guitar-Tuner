/*
  A Minimal Capture Program
  This program opens an audio interface for capture, configures it for
  stereo, 16 bit, 44.1kHz, interleaved conventional read/write
  access. Then its reads a chunk of random data from it, and exits. It
  isn't meant to be a real program.
  From on Paul David's tutorial : http://equalarea.com/paul/alsa-audio.html
  Fixes rate and buffer problems
  sudo apt-get install libasound2-dev
  gcc -o alsa-record-example -lasound alsa-record-example.c && ./alsa-record-example hw:0
*/

#include <stdio.h>
#include <stdlib.h>
#include <alsa/asoundlib.h>
#include <pthread.h>
#include <stdbool.h>
#include "process.h"
#include "ringbuffer.h"
#include "window.h"

int main(int argc, char *argv[])
{
  int i;
  int err;
  uint rate = 44100;
  format = SND_PCM_FORMAT_S16_LE;

  void **hints = NULL;
  err = snd_device_name_hint(-1, "pcm", &hints);
  if (err < 0)
  {
    fprintf(stderr, "snd_device_name_hint failed: %s\n", snd_strerror(err));
    return EXIT_FAILURE;
  }

  int count;

  for (count = 0; hints[count]; ++count);
  char **names = (char **)malloc(count * sizeof(char *));

  for (int i = 0; i < count; ++i)
  {
    names[i] = snd_device_name_get_hint(hints[i], "NAME");
  }

  snd_device_name_free_hint(hints);

  initscr();
  cbreak();
  noecho();
  curs_set(0);

  int menu_h = 10;
  int menu_w = 80;
  int start_y = (LINES > menu_h) ? (LINES - menu_h) / 2 : 0;
  int start_x = (COLS > menu_w) ? (COLS - menu_w) / 2 : 0;

  win = newwin(menu_h, menu_w, start_y, start_x);
  keypad(win, TRUE);

  int top = 0;
  int highlight = 0;
  int choice = -1;
  int view_h = menu_h - 2;

  while (1)
  {
    draw_menu(win, (const char* const*)names, count, top, highlight);
    int ch = wgetch(win);

    switch (ch)
    {
    case KEY_UP:
      if (highlight > 0)
      {
        highlight--;
        if (highlight < top)
        {
          top = highlight;
        }
      }
      break;

    case KEY_DOWN:
      if (highlight < count - 1)
      {
        highlight++;
        if (highlight >= top + view_h)
        {
          top = highlight - view_h + 1;
        }
      }
      break;

    case '\n':
    case KEY_ENTER:
      choice = highlight;
      goto done;

    case 'q':
    case 'Q':
      goto done;

    default:
      break;
    }
  }

done:
  werase(win);
  endwin();
  char* device = (char*)malloc(strlen(names[choice]));
  strcpy(device, names[choice]);

  for (int i = 0; i < count; ++i) {
    free(names[i]);
  }
  free(names);

  if ((err = snd_pcm_open(&capture_handle, device, SND_PCM_STREAM_CAPTURE, 0)) < 0)
  {
    fprintf(stderr, "cannot open audio device %s (%s)\n",
            argv[1],
            snd_strerror(err));
    exit(1);
  }

  fprintf(stdout, "audio interface opened\n");

  if ((err = snd_pcm_hw_params_malloc(&hw_params)) < 0)
  {
    fprintf(stderr, "cannot allocate hardware parameter structure (%s)\n",
            snd_strerror(err));
    exit(1);
  }

  fprintf(stdout, "hw_params allocated\n");

  if ((err = snd_pcm_hw_params_any(capture_handle, hw_params)) < 0)
  {
    fprintf(stderr, "cannot initialize hardware parameter structure (%s)\n",
            snd_strerror(err));
    exit(1);
  }

  fprintf(stdout, "hw_params initialized\n");

  if ((err = snd_pcm_hw_params_set_access(capture_handle, hw_params, SND_PCM_ACCESS_RW_INTERLEAVED)) < 0)
  {
    fprintf(stderr, "cannot set access type (%s)\n",
            snd_strerror(err));
    exit(1);
  }

  fprintf(stdout, "hw_params access setted\n");

  if ((err = snd_pcm_hw_params_set_format(capture_handle, hw_params, format)) < 0)
  {
    fprintf(stderr, "cannot set sample format (%s)\n",
            snd_strerror(err));
    exit(1);
  }

  fprintf(stdout, "hw_params format setted\n");

  if ((err = snd_pcm_hw_params_set_rate_near(capture_handle, hw_params, &rate, 0)) < 0)
  {
    fprintf(stderr, "cannot set sample rate (%s)\n",
            snd_strerror(err));
    exit(1);
  }

  fprintf(stdout, "hw_params rate setted\n");

  if ((err = snd_pcm_hw_params_set_channels(capture_handle, hw_params, 2)) < 0)
  {
    fprintf(stderr, "cannot set channel count (%s)\n",
            snd_strerror(err));
    exit(1);
  }

  fprintf(stdout, "hw_params channels setted\n");

  if ((err = snd_pcm_hw_params(capture_handle, hw_params)) < 0)
  {
    fprintf(stderr, "cannot set parameters (%s)\n",
            snd_strerror(err));
    exit(1);
  }

  fprintf(stdout, "hw_params set\n");

  snd_pcm_hw_params_free(hw_params);

  fprintf(stdout, "hw_params freed\n");

  if ((err = snd_pcm_prepare(capture_handle)) < 0)
  {
    fprintf(stderr, "cannot prepare audio interface for use (%s)\n",
            snd_strerror(err));
    exit(1);
  }

  fprintf(stdout, "audio interface prepared\n");

  reset_prog_mode();
  refresh();
  
  init(&rb);
  sem_init(&semi, 0, 0);
  atomic_init(&keep_recording, 1);
  pthread_t t1, t2;

  pthread_create(&t1, NULL, listen, NULL);
  pthread_create(&t2, NULL, to_disk, NULL);

  getchar();

  atomic_store_explicit(&keep_recording, 0, memory_order_release);
  sem_post(&semi);

  pthread_join(t1, NULL);
  pthread_join(t2, NULL);

  sem_destroy(&semi);
  destroy_rb(&rb);
  endwin();
  snd_pcm_close(capture_handle);
  return 0;
}