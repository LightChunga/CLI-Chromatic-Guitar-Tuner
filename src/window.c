#include "../libs/window.h"
#include <math.h>

WINDOW *win;

void draw_menu(WINDOW *win, const char *const *items, int count, int top, int highlight)
{
  int rows, cols;
  getmaxyx(win, rows, cols);
  int inner_h = rows - 2;
  int inner_w = cols - 4;

  werase(win);
  box(win, 0, 0);
  mvwprintw(win, 0, 2, " Select the audio device (Up/Down, Enter) ");

  for (int i = 0; i < inner_h && (top + i) < count; ++i)
  {
    int idx = top + i;
    if (idx == highlight)
    {
      wattron(win, A_REVERSE);
    }
    mvwprintw(win, 1 + i, 2, "%-*.*s", inner_w, inner_w, items[idx]);
    if (idx == highlight)
    {
      wattroff(win, A_REVERSE);
    }
  }

  if (top > 0)
  {
    mvwprintw(win, 1, cols - 3, "^");
  }
  if (top + inner_h < count)
  {
    mvwprintw(win, rows - 2, cols - 3, "v");
  }

  wrefresh(win);
}

void draw_note_menu(WINDOW *win, float freq, const float* nfreqs, const char* const* notes) {
    int rows, cols;
    getmaxyx(win, rows, cols);
    int inner_h = rows - 2;
    int inner_w = cols - 4;

    werase(win);
    box(win, 0, 0);

    if (freq > 1e-3)
    {
        int i, step = 1 << 8;
        for (i = 0; step; step >>= 1)
            if (i + step < 60 && nfreqs[i + step] <= freq)
                i += step;

        i += (fabs(nfreqs[i] - freq) > fabs(nfreqs[i + 1] - freq));

        mvwprintw(win, inner_h / 2 - 1, inner_w / 2 - 8, "Frequency: %.2f", freq);
        mvwprintw(win, inner_h / 2, inner_w / 2 - 12, "Desired Frequency: %.2f", nfreqs[i]);
        mvwprintw(win, inner_h / 2 + 1, inner_w / 2 - 4, "Note: %s", notes[i]);
    } else {
        mvwprintw(win, inner_h / 2 - 1, inner_w / 2 - 8, "Frequency: -----");
        mvwprintw(win, inner_h / 2, inner_w / 2 - 12, "Desired Frequency: -----");
        mvwprintw(win, inner_h / 2 + 1, inner_w / 2 - 4, "Note: -----");
    }
    wrefresh(win);
}