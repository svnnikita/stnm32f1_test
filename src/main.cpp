#include <libopencm3/stm32/rcc.h>
#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/usart.h>
#include <libopencm3/stm32/dma.h>
#include <libopencm3/cm3/nvic.h>
#include <string.h>

#include "DMAtest/DMAtest.hpp"

DMAhandler DMAmaster;

// обработчик прерываний USART2
void usart2_isr() {
    if (usart_get_flag(USART2, USART_FLAG_RXNE)) {

        // принимаем символ
        uint8_t received_byte = usart_recv(USART2);

        // пересылаем его обратно (эхо)
        DMAmaster.dma_write(&received_byte, sizeof(received_byte));

        // обрабатываем полученный символ
        DMAmaster.processing_recv_data(received_byte);
    }
}

// обработчик прерываний DMA1
void dma1_channel7_isr(void) {
	if (dma_get_interrupt_flag(DMA1, DMA_CHANNEL7, DMA_TCIF)) {
        // очищаем бит 
		dma_clear_interrupt_flags(DMA1, DMA_CHANNEL7, DMA_TCIF);

        dma_disable_channel(DMA1, DMA_CHANNEL7);
        usart_disable_tx_dma(USART2);

		gpio_toggle(GPIOB, GPIO2);
    }
}


int main(void)
{
    DMAmaster.clock_setup();
    DMAmaster.gpio_setup();
    DMAmaster.usart_setup();

    while (1) {
        
    }
    
    return 0;
}