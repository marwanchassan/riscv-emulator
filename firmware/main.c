// the uart data register from our memory map
#define UART_DATA (*(volatile unsigned int *)0x40000000)

// send each character to the uart one at a time
void print(const char *s) {
    while (*s) {
        UART_DATA = *s;
        s++;
    }
}

int main(void) {
    print("Hello from RISC-V!\n");
    return 0;
}