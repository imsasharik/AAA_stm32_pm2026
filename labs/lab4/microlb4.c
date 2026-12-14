#include <stdint.h>
#include "stm32f10x.h"

#define PIN_DC 1U    // PA1
#define PIN_RES 2U   // PA2
#define PIN_CS 4U    // PA4
#define PIN_SCK 5U   // PA5 (CLK)
#define PIN_MOSI 7U  // PA7 (DIN)

void sys_delay(uint32_t ticks) {
    for (volatile uint32_t i = 0; i < ticks; i++);
}


void spi_init(void) {

    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_AFIOEN | RCC_APB2ENR_SPI1EN;


    GPIOA->CRL &= ~(0xF0FF0FF0U);

 
    GPIOA->CRL |= (0x3U << 4) | (0x3U << 8) | (0x3U << 16);

 
    GPIOA->CRL |= (0xBU << 20) | (0xBU << 28);

 
    GPIOA->ODR |= (1U << PIN_CS) | (1U << PIN_RES);

 
    SPI1->CR1 = SPI_CR1_CPOL | SPI_CR1_CPHA | SPI_CR1_MSTR |
        SPI_CR1_BR | SPI_CR1_SSM | SPI_CR1_SSI | SPI_CR1_SPE;
}

void spi_write(uint8_t data) {

    while (!(SPI1->SR & SPI_SR_TXE));

    SPI1->DR = data;

    while (!(SPI1->SR & SPI_SR_RXNE));
    (void)SPI1->DR;

    while (SPI1->SR & SPI_SR_BSY);
}

uint8_t spi_read(void) {
    while (!(SPI1->SR & SPI_SR_TXE));
    SPI1->DR = 0; 
    while (!(SPI1->SR & SPI_SR_RXNE));
    uint8_t data = (uint8_t)SPI1->DR;
    while (SPI1->SR & SPI_SR_BSY);
    return data;
}

void oled_send_cmd(uint8_t cmd) {
    GPIOA->ODR &= ~(1U << PIN_CS); 
    GPIOA->ODR &= ~(1U << PIN_DC); 
    sys_delay(100);
    spi_write(cmd);
    GPIOA->ODR |= (1U << PIN_CS); 
}

void oled_send_data(uint8_t data) {
    GPIOA->ODR &= ~(1U << PIN_CS); 
    GPIOA->ODR |= (1U << PIN_DC);  
    sys_delay(100);
    spi_write(data);
    GPIOA->ODR |= (1U << PIN_CS); 
}

void oled_init(void) {

    GPIOA->ODR &= ~(1U << PIN_RES);
    sys_delay(50000);
    GPIOA->ODR |= (1U << PIN_RES);
    sys_delay(50000);

    oled_send_cmd(0xAE);

    oled_send_cmd(0xA8);
    oled_send_cmd(0x3F);
    oled_send_cmd(0xD3);
    oled_send_cmd(0x00);
    oled_send_cmd(0x40);
    oled_send_cmd(0xDA);
    oled_send_cmd(0x12);
    oled_send_cmd(0xA4);
    oled_send_cmd(0xA6);

    oled_send_cmd(0x20);
    oled_send_cmd(0x00);

    oled_send_cmd(0x8D);
    oled_send_cmd(0x14);

}

// отрисовка доски
void oled_draw_board(void) {
    oled_send_cmd(0x21);
    oled_send_cmd(0x00);
    oled_send_cmd(0x7F);

    oled_send_cmd(0x22);
    oled_send_cmd(0x00);
    oled_send_cmd(0x07);

    const uint8_t display_width = 128U;
    const uint8_t cell_pixels = 8U;
    const uint8_t board_width = 8U * cell_pixels;
    const uint8_t board_left = (display_width - board_width) / 2U;
    const uint8_t board_right = board_left + board_width;

    for (uint8_t page = 0; page < 8; page++) {
        for (uint8_t col = 0; col < display_width; col++) {
            if (col >= board_left && col < board_right &&
                ((page + (col - board_left) / cell_pixels) & 1U) == 0U) {
                oled_send_data(0xFF);
            }
            else {
                oled_send_data(0x00);
            }
        }
    }
}

int main(void) {
    spi_init();
    oled_init();
    oled_draw_board();
    oled_send_cmd(0xAF);

    while (1) {
    }
}