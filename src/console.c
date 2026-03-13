#include "platform.h"
#include "stdint.h"
#include "screen.h"
#include "console.h"

void init_uart() {

    // 1
    uint8_t *addr_config = (uint8_t *)(UART_BASE + UART_LCR);
    *addr_config |= (1 << 7);

    uint16_t rapport_div_freq = UART_CLOCK_FREQ / (16 * UART_BAUD_RATE);

    uint8_t *addr_vitesse_L = (uint8_t *)(UART_BASE + UART_DLL);
    uint8_t *addr_vitesse_H = (uint8_t *)(UART_BASE + UART_DLH);

    *addr_vitesse_L = (uint8_t) rapport_div_freq & 0xFF;
    *addr_vitesse_H = (uint8_t) (rapport_div_freq >> 8) & 0xFF;

    // 2
    uint8_t *addr_fifo = (uint8_t *)(UART_BASE + UART_FCR);
    *addr_fifo |= 1;

    // 3
    *addr_config = (*addr_config & 0b01111111) | 0b1011;
}

void traite_car_uart(char c) {
    *(uint8_t *)(UART_BASE + UART_THR) = c;
}


void console_putbytes(const char *s, int len){
    //init_uart();
    //init_ecran();
    for (int i = 0; i <len; i++)
    {
        traite_car_uart(s[i]);
        traite_car(s[i]); 
    }
}
