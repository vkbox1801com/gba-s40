#include <sys/time.h>
#include <stdint.h>
extern uint32_t s40_uptime_ms(void);
int _gettimeofday(struct timeval *tv, void *tz){(void)tz;if(tv){uint32_t ms=s40_uptime_ms();tv->tv_sec=ms/1000u;tv->tv_usec=(ms%1000u)*1000u;}return 0;}
