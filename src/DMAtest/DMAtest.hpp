// настраиваем ебучий DMA блять
#ifndef DMA_TEST_HPP
#define DMA_TEST_HPP

class DMAhandler {

public:
    uint8_t rx_buffer;             // переменная для приема символа

    void clock_setup();
    void gpio_setup();
    void usart_setup();
    void dma_write(uint8_t *data, uint16_t size);
    void processing_recv_data(uint8_t symbol);

};

#endif // DMA_TEST_HPP
