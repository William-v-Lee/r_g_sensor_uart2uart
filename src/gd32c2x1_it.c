/*
    \file  gd32c2x1_it.c
*/
/*
    Copyright (c) 2026, GigaDevice Semiconductor Inc.

    All rights reserved.

    Redistribution and use in source and binary forms, with or without modification,
are permitted provided that the following conditions are met:

    1. Redistributions of source code must retain the above copyright notice, this
       list of conditions and the following disclaimer.
    2. Redistributions in binary form must reproduce the above copyright notice,
       this list of conditions and the following disclaimer in the documentation
       and/or other materials provided with the distribution.
    3. Neither the name of the copyright holder nor the names of its contributors
       may be used to endorse or promote products derived from this software without
       specific prior written permission.

    THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT,
INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY
OF SUCH DAMAGE.
*/

#include "gd32c2x1_it.h"
#include "gd32c2x1.h"
#include "gd32c2x1_init.h"

/* External Includes*/
/* user code [External Includes] begin */

/* user code [External Includes] end */

/* Private Type Definitions */
/* user code [Private Type Definitions] begin */
typedef enum {
    UART0_RX_WAIT_HEAD0 = 0,
    UART0_RX_WAIT_HEAD1,
    UART0_RX_WAIT_VER,
    UART0_RX_WAIT_SRC,
    UART0_RX_WAIT_DST,
    UART0_RX_WAIT_LEN,
    UART0_RX_WAIT_PAYLOAD,
    UART0_RX_WAIT_CRC_LOW,
    UART0_RX_WAIT_CRC_HIGH
} uart0_rx_state_t;

/* user code [Private Type Definitions] end */

/* Private Macros */
#define SRAM_ECC_ERROR_HANDLE(s) \
    do {                          \
    } while(1)
/* user code [Private Macros] begin */
#define RUN_LED_GPIO_PORT         GPIOB
#define RUN_LED_GPIO_PIN          GPIO_PIN_4
#define RUN_LED_BLINK_PERIOD_MS   333U
#define FRAME_HEAD_0              0xAAU
#define FRAME_HEAD_1              0x55U
#define PROTOCOL_VER              0x01U
#define PORT_UART0                0x00U
#define PORT_UART1                0x01U
#define PORT_UART2                0x02U
#define PORT_BROADCAST            0xFFU
#define UART0_MAX_PAYLOAD_LEN     64U

/* user code [Private Macros] end */

/* Private Constants */
/* user code [Private Constants] begin */

/* user code [Private Constants] end */

/* Private Variables */
/* user code [Private Variables] begin */
static unsigned int run_led_tick_ms = 0U;
volatile unsigned int g_systick_ms = 0U;
volatile unsigned int g_usart0_rx_count = 0U;
volatile unsigned int g_usart1_rx_count = 0U;
volatile unsigned int g_usart2_rx_count = 0U;
static volatile uart0_rx_state_t g_uart0_rx_state = UART0_RX_WAIT_HEAD0;
static volatile unsigned char g_uart0_rx_ver = 0U;
static volatile unsigned char g_uart0_rx_src = 0U;
static volatile unsigned char g_uart0_rx_dst = 0U;
static volatile unsigned char g_uart0_rx_len = 0U;
static volatile unsigned char g_uart0_rx_payload[UART0_MAX_PAYLOAD_LEN];
static volatile unsigned char g_uart0_rx_index = 0U;
static volatile unsigned char g_uart0_rx_crc_low = 0U;

/* user code [Private Variables] end */

/* Private Function Declaration */
/* user code [Private Function Declaration] begin */
static void usart_send_byte_blocking(uint32_t usart_periph, unsigned char data);
static unsigned short calc_crc16(const unsigned char *data, unsigned char len);
static void usart0_send_frame(unsigned char src, unsigned char dst, const unsigned char *payload, unsigned char len);
static void route_to_downlink(unsigned char dst, const unsigned char *payload, unsigned char len);
static void reset_uart0_parser(void);
static void handle_uart0_rx_byte(unsigned char rx_data);

/* user code [Private Function Declaration] end */

/* Extern Variables */
/* user code [Extern Variables] begin */

/* user code [Extern Variables] end */
/*!
    \brief      Non Maskable Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void NMI_Handler(void)
{
    /* user code [NMI_IRQn local 0] begin */

    /* user code [NMI_IRQn local 0] end */
    if(SET == syscfg_interrupt_flag_get(SYSCFG_FLAG_ECCME)) {
        SRAM_ECC_ERROR_HANDLE("SRAM two bits non-correction check error\r\n");
    } else if(SET == syscfg_interrupt_flag_get(SYSCFG_FLAG_ECCSE)) {
        SRAM_ECC_ERROR_HANDLE("RAM single bit correction check error\r\n");
    } else {
        /* if NMI exception occurs, go to infinite loop */
        /* HXTAL clock monitor NMI error or NMI pin error */
        while(1) {
            /* user code [NMI_IRQn local 1] begin */

            /* user code [NMI_IRQn local 1] end */
        }
    }

    /* user code [NMI_IRQn local 2] begin */

    /* user code [NMI_IRQn local 2] end */
}

/*!
    \brief      HardFault Exception Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void HardFault_Handler(void)
{
    /* user code [HardFault_IRQn local 0] begin */

    /* user code [HardFault_IRQn local 0] end */
	while(1) {
        /* user code [HardFault_IRQn local 1] begin */

        /* user code [HardFault_IRQn local 1] end */
	}
}

/*!
    \brief      System Service Call Via SWI Instruction Exception Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void SVC_Handler(void)
{
    /* user code [SVC_IRQn local 0] begin */

    /* user code [SVC_IRQn local 0] end */
    while(1) {
    	/* user code [SVC_IRQn local 1] begin */

    	/* user code [SVC_IRQn local 1] end */
    }
}

/*!
    \brief      PendSV Exception Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void PendSV_Handler(void)
{
    /* user code [PendSV_IRQn local 0] begin */

    /* user code [PendSV_IRQn local 0] end */
    while(1) {
    	/* user code [PendSV_IRQn local 1] begin */

    	/* user code [PendSV_IRQn local 1] end */
    }
}

/*!
    \brief      SysTick Timer Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void SysTick_Handler(void)
{
    /* user code [SysTick_IRQn local 0] begin */
    g_systick_ms++;
    run_led_tick_ms++;
    if(run_led_tick_ms >= RUN_LED_BLINK_PERIOD_MS) {
        run_led_tick_ms = 0U;
    }

    if(run_led_tick_ms < (RUN_LED_BLINK_PERIOD_MS / 2U)) {
        gpio_bit_set(RUN_LED_GPIO_PORT, RUN_LED_GPIO_PIN);
    } else {
        gpio_bit_reset(RUN_LED_GPIO_PORT, RUN_LED_GPIO_PIN);
    }

    /* user code [SysTick_IRQn local 0] end */

    /* user code [SysTick_IRQn local 1] begin */

    /* user code [SysTick_IRQn local 1] end */
}

/*!
    \brief      FMC Global Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void FMC_IRQHandler(void)
{
    /* user code [FMC_IRQn local 0] begin */

    /* user code [FMC_IRQn local 0] end */

    /* user code [FMC_IRQn local 1] begin */

    /* user code [FMC_IRQn local 1] end */
}

/*!
    \brief      USART0 Global Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void USART0_IRQHandler(void)
{
    /* user code [USART0_IRQn local 0] begin */
    if(RESET != usart_interrupt_flag_get(USART0, USART_INT_FLAG_RBNE)) {
        unsigned char rx_data = (unsigned char)usart_data_receive(USART0);
        g_usart0_rx_count++;
        handle_uart0_rx_byte(rx_data);
    }

    /* user code [USART0_IRQn local 0] end */

    /* user code [USART0_IRQn local 1] begin */

    /* user code [USART0_IRQn local 1] end */
}

/*!
    \brief      USART1 Global Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void USART1_IRQHandler(void)
{
    /* user code [USART1_IRQn local 0] begin */
    if(RESET != usart_interrupt_flag_get(USART1, USART_INT_FLAG_RBNE)) {
        unsigned char rx_data = (unsigned char)usart_data_receive(USART1);
        g_usart1_rx_count++;
        usart0_send_frame(PORT_UART1, PORT_UART0, &rx_data, 1U);
    }

    /* user code [USART1_IRQn local 0] end */

    /* user code [USART1_IRQn local 1] begin */

    /* user code [USART1_IRQn local 1] end */
}

/*!
    \brief      USART2 Global Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void USART2_IRQHandler(void)
{
    /* user code [USART2_IRQn local 0] begin */
    if(RESET != usart_interrupt_flag_get(USART2, USART_INT_FLAG_RBNE)) {
        unsigned char rx_data = (unsigned char)usart_data_receive(USART2);
        g_usart2_rx_count++;
        usart0_send_frame(PORT_UART2, PORT_UART0, &rx_data, 1U);
    }

    /* user code [USART2_IRQn local 0] end */

    /* user code [USART2_IRQn local 1] begin */

    /* user code [USART2_IRQn local 1] end */
}


/* user code [Global Functions Implementations] begin */

/* user code [Global Functions Implementations] end */

/* user code [Static Functions Implementations] begin */
static void usart_send_byte_blocking(uint32_t usart_periph, unsigned char data)
{
    while(RESET == usart_flag_get(usart_periph, USART_FLAG_TBE)) {
    }
    usart_data_transmit(usart_periph, data);
}

static unsigned short calc_crc16(const unsigned char *data, unsigned char len)
{
    unsigned short crc = 0xFFFFU;
    unsigned char i = 0U;

    while(i < len) {
        unsigned char bit = 0U;
        crc ^= (unsigned short)data[i];
        i++;
        while(bit < 8U) {
            if((crc & 0x0001U) != 0U) {
                crc = (unsigned short)((crc >> 1U) ^ 0xA001U);
            } else {
                crc >>= 1U;
            }
            bit++;
        }
    }
    return crc;
}

static void usart0_send_frame(unsigned char src, unsigned char dst, const unsigned char *payload, unsigned char len)
{
    unsigned char frame_buf[4U + UART0_MAX_PAYLOAD_LEN];
    unsigned char i = 0U;
    unsigned short crc = 0U;

    if(len > UART0_MAX_PAYLOAD_LEN) {
        return;
    }

    frame_buf[0] = PROTOCOL_VER;
    frame_buf[1] = src;
    frame_buf[2] = dst;
    frame_buf[3] = len;

    while(i < len) {
        frame_buf[4U + i] = payload[i];
        i++;
    }

    crc = calc_crc16(frame_buf, (unsigned char)(4U + len));

    usart_send_byte_blocking(USART0, FRAME_HEAD_0);
    usart_send_byte_blocking(USART0, FRAME_HEAD_1);
    usart_send_byte_blocking(USART0, frame_buf[0]);
    usart_send_byte_blocking(USART0, frame_buf[1]);
    usart_send_byte_blocking(USART0, frame_buf[2]);
    usart_send_byte_blocking(USART0, frame_buf[3]);

    i = 0U;
    while(i < len) {
        usart_send_byte_blocking(USART0, payload[i]);
        i++;
    }

    usart_send_byte_blocking(USART0, (unsigned char)(crc & 0x00FFU));
    usart_send_byte_blocking(USART0, (unsigned char)((crc >> 8U) & 0x00FFU));
}

static void route_to_downlink(unsigned char dst, const unsigned char *payload, unsigned char len)
{
    unsigned char i = 0U;

    while(i < len) {
        if((dst == PORT_UART1) || (dst == PORT_BROADCAST)) {
            usart_send_byte_blocking(USART1, payload[i]);
        }
        if((dst == PORT_UART2) || (dst == PORT_BROADCAST)) {
            usart_send_byte_blocking(USART2, payload[i]);
        }
        i++;
    }
}

static void reset_uart0_parser(void)
{
    g_uart0_rx_state = UART0_RX_WAIT_HEAD0;
    g_uart0_rx_ver = 0U;
    g_uart0_rx_src = 0U;
    g_uart0_rx_dst = 0U;
    g_uart0_rx_len = 0U;
    g_uart0_rx_index = 0U;
    g_uart0_rx_crc_low = 0U;
}

static void handle_uart0_rx_byte(unsigned char rx_data)
{
    unsigned short crc = 0U;
    unsigned short recv_crc = 0U;
    unsigned char crc_buf[4U + UART0_MAX_PAYLOAD_LEN];
    unsigned char i = 0U;

    switch(g_uart0_rx_state) {
    case UART0_RX_WAIT_HEAD0:
        if(rx_data == FRAME_HEAD_0) {
            g_uart0_rx_state = UART0_RX_WAIT_HEAD1;
        }
        break;

    case UART0_RX_WAIT_HEAD1:
        if(rx_data == FRAME_HEAD_1) {
            g_uart0_rx_state = UART0_RX_WAIT_VER;
        } else if(rx_data == FRAME_HEAD_0) {
            g_uart0_rx_state = UART0_RX_WAIT_HEAD1;
        } else {
            g_uart0_rx_state = UART0_RX_WAIT_HEAD0;
        }
        break;

    case UART0_RX_WAIT_VER:
        g_uart0_rx_ver = rx_data;
        g_uart0_rx_state = UART0_RX_WAIT_SRC;
        break;

    case UART0_RX_WAIT_SRC:
        g_uart0_rx_src = rx_data;
        g_uart0_rx_state = UART0_RX_WAIT_DST;
        break;

    case UART0_RX_WAIT_DST:
        g_uart0_rx_dst = rx_data;
        g_uart0_rx_state = UART0_RX_WAIT_LEN;
        break;

    case UART0_RX_WAIT_LEN:
        g_uart0_rx_len = rx_data;
        g_uart0_rx_index = 0U;
        if(g_uart0_rx_len > UART0_MAX_PAYLOAD_LEN) {
            reset_uart0_parser();
        } else if(g_uart0_rx_len == 0U) {
            g_uart0_rx_state = UART0_RX_WAIT_CRC_LOW;
        } else {
            g_uart0_rx_state = UART0_RX_WAIT_PAYLOAD;
        }
        break;

    case UART0_RX_WAIT_PAYLOAD:
        g_uart0_rx_payload[g_uart0_rx_index] = rx_data;
        g_uart0_rx_index++;
        if(g_uart0_rx_index >= g_uart0_rx_len) {
            g_uart0_rx_state = UART0_RX_WAIT_CRC_LOW;
        }
        break;

    case UART0_RX_WAIT_CRC_LOW:
        g_uart0_rx_crc_low = rx_data;
        g_uart0_rx_state = UART0_RX_WAIT_CRC_HIGH;
        break;

    case UART0_RX_WAIT_CRC_HIGH:
        crc_buf[0] = g_uart0_rx_ver;
        crc_buf[1] = g_uart0_rx_src;
        crc_buf[2] = g_uart0_rx_dst;
        crc_buf[3] = g_uart0_rx_len;

        while(i < g_uart0_rx_len) {
            crc_buf[4U + i] = g_uart0_rx_payload[i];
            i++;
        }

        crc = calc_crc16(crc_buf, (unsigned char)(4U + g_uart0_rx_len));
        recv_crc = (unsigned short)g_uart0_rx_crc_low | ((unsigned short)rx_data << 8U);

        if((g_uart0_rx_ver == PROTOCOL_VER) &&
           (g_uart0_rx_src == PORT_UART0) &&
           (crc == recv_crc)) {
            route_to_downlink(g_uart0_rx_dst, (const unsigned char *)g_uart0_rx_payload, g_uart0_rx_len);
        }

        reset_uart0_parser();
        break;

    default:
        reset_uart0_parser();
        break;
    }
}

/* user code [Static Functions Implementations] end */
