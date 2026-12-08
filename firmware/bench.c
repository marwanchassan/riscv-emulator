/* busy loop so we can measure how fast the emulator runs */
#define UART_DATA (*(volatile unsigned int *)0x40000000)

int main(void) {
    volatile unsigned int sum = 0;
    for (unsigned int i = 0; i < 5000000; i++) {
        sum = sum + i;
    }
    UART_DATA = 'o';
    UART_DATA = 'k';
    UART_DATA = '\n';
    return 0;
}