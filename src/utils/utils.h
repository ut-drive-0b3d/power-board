#ifndef __UTILS_H
#define __UTILS_H

#include "system.h"
#include "stm32f4xx_conf.h"

#define ABS(x)         (x < 0) ? (-x) : x
#define MAX(a,b)       (a < b) ? (b) : a


//**************************************************************

u32 read_u32_le(const u8 *bytes);

//**************************************************************

u8 is_alpha_upper(u8 c);
void to_upper(u8 *c);
//u16  strlen(u8 *str);
//char *strchr(const char *s, int ch);
//int  strcmp(const char *s1, const char *s2);

void u8_to_hex(u8 b, unsigned char *c);
u8   hex_to_u8(u8 *b);

void tx_string(USART_TypeDef* USARTx, u8 *str);
void tx_byte(USART_TypeDef* USARTx, u8 b);
void tx_hex(USART_TypeDef* USARTx, u8 b);

u8   check_usart_errors(USART_TypeDef *USARTx);

s16  index_of_max_with_th(s16 *v, u8 v_size, s16 th);

s16  index_of_min_with_th(s16 *v, u8 v_size, s16 th);
s16  index_of_min_with_ths(s16 *v, u8 v_size, s16 *th); // una soglia per ogni elemento dell'array

void array_s16_sort(s16 *v, u8 len);
void array_u16_sort(u16 *v, u8 len);

void uDelay(const u32 usec);
void mDelay(const u32 msec);

void init_string(u8 *s, u16 size, const char *default_value);
void copy_bytes(u8 *dst, u8 *src, u16 len);
void copy_string(u8 *dst, u8 *src, u16 max_len);
void copy_and_fill_string(u8 *dst, u8 *src, u16 max_len, u8 fill_char);

u32 safe_atol(u8 *b, u16 len);

void struct_to_zero(u8 *p, u32 len);
void copy_struct(u8 *dst, u8 *src, u32 len);

#endif
