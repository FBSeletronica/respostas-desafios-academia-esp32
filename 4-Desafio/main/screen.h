#ifndef SCREEN_H
#define SCREEN_H

#define SCREEN_LINES 4

/* Shows up to 4 lines of 16 characters. Use NULL to leave a line empty */
void screen_show(const char *line1, const char *line2, const char *line3, const char *line4);

/* Turns the display off, to save energy */
void screen_off(void);

#endif // SCREEN_H
