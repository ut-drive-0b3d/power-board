#ifndef __SPI_MUX_REG_H
#define __SPI_MUX_REG_H

// ************************************************************

#define LIS302DL_SPI                       SPI1
#define LIS302DL_SPI_RCC              		 RCC_APB2Periph_SPI1
#define LIS302DL_SPI_CLOCK_CMD        		 RCC_APB2PeriphClockCmd
        
#define LIS302DL_SPI_SCK_PIN               GPIO_Pin_5                  // PA.5
#define LIS302DL_SPI_SCK_GPIO_PORT         GPIOA                       // GPIOA 
#define LIS302DL_SPI_SCK_GPIO_CLK          RCC_AHB1Periph_GPIOA
#define LIS302DL_SPI_SCK_SOURCE            GPIO_PinSource5
#define LIS302DL_SPI_SCK_AF                GPIO_AF_SPI1

#define LIS302DL_SPI_MISO_PIN              GPIO_Pin_6                  // PA.6 
#define LIS302DL_SPI_MISO_GPIO_PORT        GPIOA                       // GPIOA 
#define LIS302DL_SPI_MISO_GPIO_CLK         RCC_AHB1Periph_GPIOA                 
#define LIS302DL_SPI_MISO_SOURCE           GPIO_PinSource6                     
#define LIS302DL_SPI_MISO_AF               GPIO_AF_SPI1                         
                                                                                
#define LIS302DL_SPI_MOSI_PIN              GPIO_Pin_7                  // PA.7 
#define LIS302DL_SPI_MOSI_GPIO_PORT        GPIOA                       // GPIOA 
#define LIS302DL_SPI_MOSI_GPIO_CLK         RCC_AHB1Periph_GPIOA                 
#define LIS302DL_SPI_MOSI_SOURCE           GPIO_PinSource7                     
#define LIS302DL_SPI_MOSI_AF               GPIO_AF_SPI1                         
                                                                                
#define LIS302DL_SPI_CS_PIN                GPIO_Pin_4                 // PA.4 
#define LIS302DL_SPI_CS_GPIO_PORT          GPIOA                       // GPIOA 
#define LIS302DL_SPI_CS_GPIO_CLK           RCC_AHB1Periph_GPIOA



// ************************************************************

#define CMD_STATUS        0x00
#define CMD_SETTINGS      0x01
#define CMD_WAKEUP_P      0x02
#define CMD_WAKEUP_G      0x03
#define CMD_METALLIC_P    0x04
#define CMD_METALLIC_G    0x05
#define CMD_ANALOG        0x06
#define CMD_WETTIMER_P    0x07
#define CMD_WETTIMER_G    0x08
#define CMD_TRISTATE_P    0x09
#define CMD_TRISTATE_G    0x0A
#define CMD_RESET         0x7F

// ************************************************************

#define AN_NONE            0
#define AN_SG0             1
#define AN_SG1             2 // ADC_TEMP
#define AN_SG2             3 // POWER_CART
#define AN_SG3             4 // IN_HALL
#define AN_SG4             5 // IO_SWITCH_STATUS
#define AN_SG5             6 // ADC_24V_MAIN
#define AN_SG6             7
#define AN_SG7             8
#define AN_SG8             9 // POWER_LASER_STATUS
#define AN_SG9            10 // ADC_24V_LASER 
#define AN_SG10           11 // ADC_LASER_OSSD1
#define AN_SG11           12 // ADC_24V_MOTORS
#define AN_SG12           13 // ADC_LASER_EDM
#define AN_SG13           14 // ADC_LASER_OSSD2
#define AN_SP0            15
#define AN_SP1            16
#define AN_SP2            17
#define AN_SP3            18
#define AN_SP4            19
#define AN_SP5            20
#define AN_SP6            21
#define AN_SP7            22

#endif
