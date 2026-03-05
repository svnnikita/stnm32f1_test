// настраиваем ебучий DMA блять

#include <libopencm3/stm32/rcc.h>
#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/usart.h>
#include <libopencm3/stm32/dma.h>
#include <libopencm3/cm3/nvic.h>
#include <stdio.h>
#include <string.h>

#include "DMAtest/DMAtest.hpp"

// тактирование
void DMAhandler::clock_setup(void)
{
	rcc_periph_clock_enable(RCC_GPIOA);
	rcc_periph_clock_enable(RCC_GPIOB);
    
	rcc_periph_clock_enable(RCC_USART2);    // PA2

	rcc_periph_clock_enable(RCC_DMA1);
}

void DMAhandler::gpio_setup(void)
{
	/* Set GPIO8 (in GPIO port A) to 'output push-pull'. */
	gpio_set_mode(GPIOB, GPIO_MODE_OUTPUT_2_MHZ,
		      GPIO_CNF_OUTPUT_PUSHPULL, GPIO2);
}

// конфигурация USART2
void DMAhandler::usart_setup(void)
{
    // USART2_TX
    gpio_set_mode(GPIOA, GPIO_MODE_OUTPUT_50_MHZ,
		      GPIO_CNF_OUTPUT_ALTFN_PUSHPULL, GPIO_USART2_TX);

    // USART2_RX
	gpio_set_mode(GPIOA, GPIO_MODE_INPUT,
		      GPIO_CNF_INPUT_FLOAT, GPIO_USART2_RX);

	usart_set_baudrate(USART2, 115200);
	usart_set_databits(USART2, 8);
	usart_set_stopbits(USART2, USART_STOPBITS_1);

	usart_set_mode(USART2, USART_MODE_TX_RX);
    
	usart_set_parity(USART2, USART_PARITY_NONE);
	usart_set_flow_control(USART2, USART_FLOWCONTROL_NONE);

	/* Finally  enable the USART. */
	usart_enable(USART2);

    // включаем прерывания по принятии данных
    usart_enable_rx_interrupt(USART2);

    // устанавливаем приоритет (должен быть выше, чем у прерываний DMA)
    nvic_set_priority(NVIC_USART2_IRQ, 0);
    nvic_enable_irq(NVIC_USART2_IRQ);

    // устанавливаем приоритет прерывания (ниже, чем у USART2)
    nvic_set_priority(NVIC_DMA1_CHANNEL7_IRQ, 1);
    nvic_enable_irq(NVIC_DMA1_CHANNEL7_IRQ);
}

// конфигурация DMA на передачу
void DMAhandler::dma_write(uint8_t *data, uint16_t size)
{
	/*
	 * Using channel 7 for USART2_TX
	 */

	/* Reset DMA channel*/
	dma_channel_reset(DMA1, DMA_CHANNEL7);

    // устанавливаем адрес регистра периферийного устройства
    // данные будут перемещены на этот адрес из памяти после события
    // от периферийного устройства
	dma_set_peripheral_address(DMA1, DMA_CHANNEL7, (uint32_t)&USART2_DR);

    // устанавливаем адрес памяти
    // данные будут прочитаны из этой памяти после события периф. устройства
	dma_set_memory_address(DMA1, DMA_CHANNEL7, (uint32_t)data);

    // устанавливаем общее количество данных для передачи
    // после каждого события от периф. устройства это значение будет уменьшаться
	dma_set_number_of_data(DMA1, DMA_CHANNEL7, size);

    // устанавливаем направление данных на чтение из памяти
	dma_set_read_from_memory(DMA1, DMA_CHANNEL7);
	
    // устанавливаем увеличение текущего адреса памяти (инкремент)
    // после каждой передачи в зависимости от размера данных, 
    // установленного в dma_set_memory_size
    dma_enable_memory_increment_mode(DMA1, DMA_CHANNEL7);

    // настраиваем размер данных периферии
	dma_set_peripheral_size(DMA1, DMA_CHANNEL7, DMA_CCR_PSIZE_8BIT);

    // настраиваем размер данных памяти
	dma_set_memory_size(DMA1, DMA_CHANNEL7, DMA_CCR_MSIZE_8BIT);

    // настраиваем приоритет канала (устанавливаем очень высокий)
	dma_set_priority(DMA1, DMA_CHANNEL7, DMA_CCR_PL_HIGH);

    // включаем циклический режим передачи
    // dma_enable_circular_mode(DMA1, DMA_CHANNEL7);

    // настраиваем прерывание по завершению полной передачи данных
	dma_enable_transfer_complete_interrupt(DMA1, DMA_CHANNEL7);

    // включаем сконфигурированный канал 7 DMA1
	dma_enable_channel(DMA1, DMA_CHANNEL7);

    // включаем передачу по USART2 при помощи DMA1
    usart_enable_tx_dma(USART2);
}

// обрабатываем полученные данные
void DMAhandler::processing_recv_data(uint8_t symbol) {
    // обрабатываем полученный символ
    switch (symbol)
        {
        case 'r':
            // здесь будем отправлять команды датчику

            static uint8_t welcome1[] = "\r\nyou have sent r\r\n";
            dma_write(welcome1, sizeof(welcome1));
            break;

        case 'h':
            static uint8_t welcome2[] = "\r\nyou have sent h\r\n";
            dma_write(welcome2, sizeof(welcome2));
            break;
        
        default:
            break;
    }
}

// конфигурация DMA на прием
// void DMAhandler::dma_read(char *data, int size)
// {
// 	/*
// 	 * Using channel 6 for USART2_RX
// 	 */

// 	/* Reset DMA channel*/
// 	dma_channel_reset(DMA1, DMA_CHANNEL6);

//     // устанавливаем адрес регистра периферийного устройства
// 	dma_set_peripheral_address(DMA1, DMA_CHANNEL6, (uint32_t)&USART2_DR);

//     // устанавливаем адрес памяти
// 	dma_set_memory_address(DMA1, DMA_CHANNEL6, (uint32_t)data);

//     // устанавливаем общее количество данных для передачи 
// 	dma_set_number_of_data(DMA1, DMA_CHANNEL6, size);

//     // устанавливаем режим чтения из периферии
// 	dma_set_read_from_peripheral(DMA1, DMA_CHANNEL6);

//     // устанавливаем увеличение текущего адреса памяти (инкремент)
// 	dma_enable_memory_increment_mode(DMA1, DMA_CHANNEL6);

//     // настраиваем размер данных периферии
// 	dma_set_peripheral_size(DMA1, DMA_CHANNEL6, DMA_CCR_PSIZE_8BIT);

//     // настраиваем размер данных памяти
// 	dma_set_memory_size(DMA1, DMA_CHANNEL6, DMA_CCR_MSIZE_8BIT);

//     // устанавливаем приоритет
// 	dma_set_priority(DMA1, DMA_CHANNEL6, DMA_CCR_PL_HIGH);

//     // включаем прерывания по завершению передачи
// 	// dma_enable_transfer_complete_interrupt(DMA1, DMA_CHANNEL6);

//      // включаем сконфигурированный канал 6 DMA1
// 	dma_enable_channel(DMA1, DMA_CHANNEL6);

//     // включаем прием по USART2 при помощи DMA1
//     usart_enable_rx_dma(USART2);
// }

// void interrupts_setup() {
//     // устанавливаем приоритет прерываний по передаче данных
//     nvic_set_priority(NVIC_DMA1_CHANNEL7_IRQ, 0);
//     // включаем прерывания
// 	nvic_enable_irq(NVIC_DMA1_CHANNEL7_IRQ);

// 	nvic_set_priority(NVIC_DMA1_CHANNEL6_IRQ, 0);
//     // включаем прерывания по приему
// 	nvic_enable_irq(NVIC_DMA1_CHANNEL6_IRQ);
// }