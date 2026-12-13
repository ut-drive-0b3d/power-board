#ifndef HOST_COMM_H
#define HOST_COMM_H

void HOST_COMM_Init(void);
void HOST_COMM_Task1ms(void);
void HOST_COMM_TaskMain(void);

void HOST_COMM_UART_Init(void);
void HOST_COMM_UART_DeInit(void);
void HOST_COMM_UART_Task1ms(void);
void HOST_COMM_UART_TaskMain(void);

#endif
