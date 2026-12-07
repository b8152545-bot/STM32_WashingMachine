#ifndef PORT_MAPPING_H
#define PORT_MAPPING_H

/*  Конфигурация портов STM32F103RCT6 - 64 pins

Назначение          Порт/пин	Периферия / Альт. функция       Примечания
Кварцы_______________________________			
HSE (8 МГц)         PD0, PD1	OSC_IN, OSC_OUT                 обязательно
LSE (32.768 кГц)	PC14, PC15	OSC32_IN, OSC32_OUT             для RTC
SWD                 PA13, PA14	SWDIO, SWCLK                    для отладки
BOOT0               60
BOOT1               PB2
Дисплей (SPI2)_______________________			
MOSI	            PB15	SPI2_MOSI	
MISO	            PB14	SPI2_MISO	
SCK	                PB13	SPI2_SCK	
NSS (CS)	        PB12	SPI2_NSS	
DS (Data/Command)	PB11	(GPIO)	
RESET	            PB10	(GPIO)	
UART (связь)_________________________			
TX	                PA9	    USART1_TX	
RX	                PA10	USART1_RX	
I2C (EEPROM)_________________________			
SCL	                PB6	    I2C1_SCL	
SDA	                PB7	    I2C1_SDA	
ADC__________________________________			
Температура         PC0	    ADC1_IN10
резервный канал   	PC1	    ADC1_IN11
Энкодер______________________________			
CLK (A)	            PA0	    TIM2_CH1	
DT (B)	            PA1	    TIM2_CH2	
SW (кнопка)	        PA2	    (GPIO)	
_____________________________________
Zero-cross	        PA6	    TIM3_CH1 – вход захват
Управление дверью	PС5	    (GPIO)	
Ос. Двери           PA7     EXTI*   прерывание
Клапаны______________________________			
Valve 1             PA11	(GPIO)	
Valve 2             PA12	(GPIO)	
Помпы________________________________			
Pump Circul.	    PC3	    (GPIO)	
Pump Drain	        PB5	    (GPIO)	
Двигатель____________________________			
Triac управление	PA8	    TIM1_CH1 (выход OPM)    фазовое регулирование
_____________________________________
ТЭН	                PA5	    (GPIO)	управление реле
Реле направления_____________________			
DIR_FWD_Relay	    PB	    (GPIO)	управление реле
DIR_REV_Relay	    PA15	(GPIO)	управление реле
Relay_3           	PB9	    (GPIO)	управление реле 3
_____________________________________
DiGiTAL_PRESS	    PB1     TIM3 CH4 	вход от прессостата
PowerManagement	    PB3	    (GPIO)	
Зуммер	            PB8	    TIM4_CH3	
Тахогенератор	    PB0	    TIM3_CH3 (вход захват)	для обратной связи по оборотам
Светодиод на плате  PC13    (используется для отладки)
Свободные / резерв			
PC3, PC4,  PC6, PC7, PC8, PC9, PC10, PC11, PC12, 	GPIO (некоторые – аналоговые)	
TIM4 CH4 (PB9)
TIM2 CH4 (PA3)-верхнее плечо не работет
*/

// Назначение выводов для исполнительных устройств
#define DOOR_PORT       GPIOC  // перепаять разъём на плате
#define DOOR_PIN        5       

#define VALVE_1_PORT    GPIOA
#define VALVE_1_PIN     11

#define VALVE_2_PORT    GPIOA
#define VALVE_2_PIN     12

#define PUMP_CIRC_PORT  GPIOC
#define PUMP_CIRC_PIN   3

#define PUMP_DRAIN_PORT GPIOB
#define PUMP_DRAIN_PIN  5

#define TEN_PORT        GPIOA
#define TEN_PIN         5

#define DIR_FWD_PORT    GPIOA
#define DIR_FWD_PIN     15

#define DIR_REV_PORT    GPIOB
#define DIR_REV_PIN     4

#define RELAY_3_PORT    GPIOC
#define RELAY_3_PIN     4

#define POWER_MANAGEMENT_PORT   GPIOB
#define POWER_MANAGEMENT_PIN    3   

#define ZUMMER_PORT     GPIOB
#define ZUMMER_PIN      8

#define LED_PORT        GPIOC
#define LED_PIN         13

// Макросы для атомарной установки и сброса пинов через регистры BSRR/BRR
#define GPIO_SET_PIN(port, pin)   ((port)->BSRR = (uint32_t)(1 << (pin)))
#define GPIO_RESET_PIN(port, pin) ((port)->BRR  = (uint32_t)(1 << (pin)))

#define TRIAC_PIN_MODE_OUTPUT() do { GPIOA->CRH = (GPIOA->CRH & ~(0xF << 0)) | (0x1 << 0); } while(0)
#define TRIAC_PIN_MODE_AF()      do { GPIOA->CRH = (GPIOA->CRH & ~(0xF << 0)) | (0xA << 0); } while(0)


#endif