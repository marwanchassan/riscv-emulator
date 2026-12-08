/* timer demo: a timer interrupt counts ticks and main prints them over the uart */

#define UART_DATA (*(volatile unsigned int *)0x40000000)
#define MTIME     (*(volatile unsigned int *)0x40001000)
#define MTIMECMP  (*(volatile unsigned int *)0x40001004)

#define INTERVAL 1000

/* volatile because the handler changes it behind main's back */
volatile unsigned int ticks = 0;

/* runs every time the timer fires, schedules the next one and counts */
void __attribute__((interrupt)) timer_handler(void) {
    ticks++;
    MTIMECMP = MTIME + INTERVAL;
}

static void put_char(char c) {
    UART_DATA = c;
}

static void put_str(const char *s) {
    while (*s) {
        put_char(*s);
        s++;
    }
}

int main(void) {
    unsigned int last = 0;

    /* point mtvec at the handler, set the first compare, then turn interrupts on */
    __asm__ volatile("csrw mtvec, %0" : : "r"(timer_handler));
    MTIMECMP = MTIME + INTERVAL;
    __asm__ volatile("csrs mie, %0" : : "r"(0x80));
    __asm__ volatile("csrs mstatus, %0" : : "r"(0x8));

    /* wait for 5 ticks, print each one when main notices it */
    while (last < 5) {
        if (ticks != last) {
            last = ticks;
            put_str("tick ");
            put_char('0' + last);
            put_char('\n');
        }
    }

    /* interrupts off before we stop */
    __asm__ volatile("csrc mstatus, %0" : : "r"(0x8));
    return 0;
}