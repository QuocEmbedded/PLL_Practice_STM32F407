#include <stdint.h>
#include "stm32f4xx.h"
#include "gpio.h"
#include "timer.h"

#define HSE_FREQ_HZ   8000000U
#define SYSCLK_HZ     168000000U
#define HCLK_HZ       168000000U
#define PCLK1_HZ      42000000U
#define PCLK2_HZ      84000000U

void My_Setup_HSICLock(void);
void My_Setup_HSECLock(void);
void My_Setup_PLL_HSE_8MHz_168MHz(void);
uint32_t SystemCoreClock;  

void SystemInit(void)
{
  /* FPU settings ------------------------------------------------------------*/
  #if (__FPU_PRESENT == 1) && (__FPU_USED == 1)
    SCB->CPACR |= ((3UL << 10*2)|(3UL << 11*2));  /* set CP10 and CP11 Full Access */
  #endif
    My_Setup_PLL_HSE_8MHz_168MHz();
}

int main(void)
{
    Timer2_Init();
    led_init();
    while(1)
    {
        led6_on();
        Delay_ms_TIM2(1000);
        led6_off();
        Delay_ms_TIM2(1000);
    }
}


void My_Setup_HSICLock(void)
{
    // Step1: Chose clock HSI source
    RCC->CR |= (1U<<0);
    // step 1.1: Wait until clock HSI stable
    while (!(RCC->CR & (1U<<1)));

    // Step 2: System Clock Mux
    RCC->CFGR &= ~(0x3U<<0); // chon HSI
    //step 2.2: wait until clock mux done
    while ((RCC->CFGR & (0x00U<<2)));

    // Step 3: AHB Presceler -> HCLK
    RCC->CFGR &= (~0xFU<<4); // reset bit hay noi cach khac la o chia
}

void My_Setup_HSECLock(void)
{
    // Step1: Chose clock HSE source
    RCC->CR |= (1U<<16);
    // step 1.1: Wait until clock HSE stable
    while (!(RCC->CR & (1U<<17)));

    // Step 2: System Clock Mux
    RCC->CFGR = ((RCC->CFGR & ~(3U<<0)) | (1U<<0)); 
    //step 2.2: wait until clock mux done
    while (!(RCC->CFGR & (0x01U<<2)));

    // Step 3: AHB Presceler -> HCLK
    RCC->CFGR &= ~(0xFU<<4); // reset bit hay noi cach khac la o chia
}


void My_Setup_PLL_HSE_8MHz_168MHz(void)
{
    /* 1. Bật clock PWR và chọn Regulator Scale 1 (bắt buộc cho 168 MHz) */
    RCC->APB1ENR |= RCC_APB1ENR_PWREN;
    PWR->CR |= PWR_CR_VOS;

    /* 2. Bật HSE và chờ ổn định */
    RCC->CR |= RCC_CR_HSEON;
    while (!(RCC->CR & RCC_CR_HSERDY))
    {
    }

    /* 3. Cấu hình Flash Latency (5 WS cho 168 MHz ở 2.7V..3.6V) + Cache/Prefetch */
    FLASH->ACR = FLASH_ACR_ICEN |
                 FLASH_ACR_DCEN |
                 FLASH_ACR_PRFTEN |
                 FLASH_ACR_LATENCY_5WS;

    /* 4. Cấu hình Prescaler cho AHB, APB1, APB2 */
    RCC->CFGR &= ~(RCC_CFGR_HPRE | RCC_CFGR_PPRE1 | RCC_CFGR_PPRE2);
    RCC->CFGR |= (RCC_CFGR_HPRE_DIV1  |  /* HCLK  = 168 MHz */
                  RCC_CFGR_PPRE1_DIV4 |  /* PCLK1 = 42 MHz  */
                  RCC_CFGR_PPRE2_DIV2);  /* PCLK2 = 84 MHz  */

    /* 5. Tắt PLL trước khi sửa PLLCFGR */
    RCC->CR &= ~RCC_CR_PLLON;
    while (RCC->CR & RCC_CR_PLLRDY)
    {
    }

    /* 6. PLL source = HSE (8 MHz), M = 4, N = 168, P = /2 (0b00), Q = 4
     * VCO_in  = 8 MHz / 4 = 2 MHz
     * VCO_out = 2 MHz * 168 = 336 MHz
     * PLLCLK  = 336 MHz / 2 = 168 MHz
     */
    RCC->PLLCFGR = (4U   << RCC_PLLCFGR_PLLM_Pos) |
                   (168U << RCC_PLLCFGR_PLLN_Pos) |
                   (0U   << RCC_PLLCFGR_PLLP_Pos) |
                   RCC_PLLCFGR_PLLSRC_HSE         |
                   (4U   << RCC_PLLCFGR_PLLQ_Pos);

    /* 7. Bật PLL và chờ khóa */
    RCC->CR |= RCC_CR_PLLON;
    while (!(RCC->CR & RCC_CR_PLLRDY))
    {
    }

    /* 8. Chuyển SYSCLK sang PLL và chờ SWS xác nhận */
    RCC->CFGR &= ~RCC_CFGR_SW;
    RCC->CFGR |= RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL)
    {
    }

    SystemCoreClock = HCLK_HZ;
}