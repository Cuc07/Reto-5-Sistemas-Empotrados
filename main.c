#include <stdint.h>
#include "lpc2378.h" 
#include "uart.h"


volatile uint8_t flags;
volatile uint16_t temporizador;


const char* uint8_tToString(uint8_t number)
{
    static char sNumber[3];
    if(number >= 100)
    {
        sNumber[0] = (number / 100) + '0';
        number %= 100;
        if(number >= 10)
            sNumber[1] = (number / 10) + '0';
        else
            sNumber[1] = '0'; 
        number %= 10;
        sNumber[2] = number + '0'; 
    }
    else if(number >= 10)
    {
        sNumber[0] = (number / 10) + '0';
        number %= 10;
        sNumber[1] = number + '0';
        sNumber[2] = 0;
    }
    else
    {
        sNumber[0] = number + '0';
        sNumber[1] = 0;
        sNumber[2] = 0;
    }

    return sNumber;
}

void delay_ms(uint32_t ms)
{
    if (ms == 0u)
        return;

    T0TCR = 2u;
    T0TCR = 1u;
    while (T0TC < ms)
    {
        // Espera activa
    }
    T0TCR = 0u;
}

/* Required by startup.S */
void irq_handler_c(void)
{
    if (VICIRQStatus & (1u << 14))
    {
        flags |= (1u << 0);
        T0TCR = 2u;
        T0TCR = 1u;
        EXTINT = (1u << 0);
    }
    else if(VICIRQStatus & (1u << 4))
    {
        if(T0IR & (1u << 0))
        {
            flags |= (1u << 1);
            T0TCR = 2u;
            T0TCR = 1u;
            T0IR = (1u << 0);
        }   
    }
}

/* Required by startup.S */
void fiq_handler_c(void)
{
    for (;;) {
    }
}

int main(void)
{
    PINSEL4 &= ~(1111111111111111);
    PINSEL4 &= ~(1 << 21);
    PINSEL4 |= (1u << 20);

    FIO2DIR0 = 255u;
    FIO2DIR1 &= ~(1 << 2);
    PINMODE4 &= ~(3u << 20);

    lpc_uart myUart1;
    uint8_t err = uart_init(1, 9600, &myUart1);
    if(err == ERR_UART_OK)
    {
        FIO2SET0 = (1u << 0);
    }
    else if (err == ERR_UART_INVALID_UART)
    {
        FIO2SET0 = (1u << 1);
    }
    else if (err == ERR_UART_INVALID_BAUDS)
    {
        FIO2SET0 = (1u << 2);
    }
    else
        FIO2SET0 = (1u << 3);
    if(myUart1.configured)
        uart_print(&myUart1, "VERSIÓN 0.1 DE LA PRUEBA 5 \r\n");

    EXTMODE |= (1u << 0);
    EXTPOLAR &= ~(1u << 0);
    EXTINT = (1u << 0);
    VICIntSelect &= ~(1u << 14);
    
    temporizador = 1000; // empezamos en 1000 ms -> 1 segundo

    PCLKSEL0 &= ~(1u << 3);
    PCLKSEL0 |= (1u << 2);
    T0PR = 3999u;
    T0MR0 = temporizador;
    T0MCR = 3u;
    T0IR = 0xFFu;
    VICIntSelect &= ~(1u << 4);

    uint8_t counter = 0;
    flags = 0;

    VICIntEnable |=(1u << 14);
    VICIntEnable |=(1u << 4);
    T0TCR = 1u;

    while(1)
    {
        PCON |= (1u << 0);
        if(flags)
        {
            if (flags & (1u << 0)) {
                if (temporizador < 32000) {
                    uart_print(&myUart1, "botón pulsado! Duplicando el temporizador...\r\n ");
                    temporizador *= 2;
                }

                else {
                    uart_print(&myUart1, "botón pulsado! Se han alcanzado los 32 seg. Reiniciando el ciclo...\r\n");
                    temporizador = 1000;
                }

                T0MR0 = temporizador;
            }

            else if (flags & (1u << 1)) {
                uart_print(&myUart1, "tiempo expirado! sumando el contador...\r\n "); 
                counter++;
                FIO2CLR0 = ~counter; 
                FIO2SET0 = counter;
                uart_print(&myUart1, "printing number: ");
                uart_print(&myUart1, uint8_tToString(counter));
                uart_print(&myUart1, "\r\n");
            }

            flags = 0;
        }
    }
    return 0;
}