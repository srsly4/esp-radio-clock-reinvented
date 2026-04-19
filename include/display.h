#ifndef __DISPLAY__
#define __DISPLAY__

#define DISPLAY_MODE_CLOCK 0x01
#define DISPLAY_MODE_BOOT 0x00
#define DISPLAY_MODE_BT_PAIR 0x02
#define DISPLAY_MODE_VOLUME 0x03

void set_display_mode(uint8_t mode);

void start_display_task();

#endif