#include "utils.h"
#include <string.h>

u32 read_u32_le(const u8 *bytes)
{
  return (u32)bytes[0] | ((u32)bytes[1] << 8) |
         ((u32)bytes[2] << 16) | ((u32)bytes[3] << 24);
}

/*
void my_memcpy(U8 *dst, U8 *src, U32 size)
{
  U32 i;
  for (i = 0; i < size; i++) 
    *dst++ = *src++;  
}         
*/






/*
void memcpy(u8 *dst, u8 *src, u16 len)
{
  u16 i;
  for (i = 0; i < len; i++)
  {
    *dst++ = *src++;
  }
}
*/

u8 is_alpha_upper(u8 c)
{
  if (c >= '0' && c <= '9') return 1;
  if (c >= 'A' && c <= 'Z') return 1;
  return 0;
}

void to_upper(u8 *c)
{
  if (*c >= 'a' && *c <= 'z')
    *c += 'A' - 'a';	
}

/*
u16 strlen(u8 *str)
{
  u16 n = 0;
  while (*str != 0)
  {
    str++;
    n++;
  }
  return n;
}

// find leftmost instance of a character in a string.
char *strchr(const char *s, int ch)
{
  // scan from left to right
  while (*s) 
  {
    // if we hit it, return it 
    if (*s==ch) return (char *)s;
    s++;
  }
  // if we were looking for the 0, return that
  if (*s==ch) return (char *)s;
  // didn't find it
  return NULL;
}

// Compare strings
int strcmp(const char *s1, const char *s2)
{
  while (*s1 == *s2++)
    if (*s1++ == 0)
      return 0;
  return (*(const unsigned char *)s1 - *(const unsigned char *)(s2 - 1));
}
*/

void u8_to_hex(u8 b, unsigned char *c)
{
  u8 n = b >> 4;
  c[0] = (n < 10) ? n + '0' : n + 'A' - 10;
  n = b & 0x0F;
  c[1] = (n < 10) ? n + '0' : n + 'A' - 10;
}

u8 nibble_to_u8(u8 c)
{
  if (c >= '0' && c <= '9') return c - '0';
	if (c >= 'a' && c <= 'f') return c - 'a' + 10;
	if (c >= 'A' && c <= 'F') return c - 'A' + 10;
	return 0;
}

u8 hex_to_u8(u8 *b)
{
  u8 n = 0;
  n += nibble_to_u8(b[0]);
  n = n << 4;
  n += nibble_to_u8(b[1]);
  return n;
}

// ************************************************************

void tx_string(USART_TypeDef* USARTx, u8 *str)
{  
  while (*str != 0)
  {
    tx_byte(USARTx, *str);
    str++;
  }
}

void tx_byte(USART_TypeDef* USARTx, u8 b)
{
	while (USART_GetFlagStatus(USARTx, USART_FLAG_TXE) == RESET);
	USART_SendData(USARTx, b);	
}

void tx_hex(USART_TypeDef* USARTx, u8 b)
{
  u8 c[2];
  u8_to_hex(b, c);
  tx_byte(USARTx, '0');
  tx_byte(USARTx, 'x');
  tx_byte(USARTx, c[0]);
  tx_byte(USARTx, c[1]);  
}

// ************************************************************

#define USART_FLAGS_NUM 4

const uint16_t _usart_flags[USART_FLAGS_NUM] = {
  USART_FLAG_ORE,
  USART_FLAG_NE,
  USART_FLAG_FE,
  USART_FLAG_PE,
};

u8 check_usart_errors(USART_TypeDef *USARTx)
{
  u8 e = 0, i;	
  for (i = 0; i < USART_FLAGS_NUM; i++)
    if (USART_GetFlagStatus(USARTx, _usart_flags[i]) != RESET) 
    {
      e |= _usart_flags[i];
      USART_ClearFlag(USARTx, _usart_flags[i]);
    }
  return e;
}

// ************************************************************

s16 index_of_max_with_th(s16 *v, u8 v_size, s16 th)
{
    s8 i, pos = -1;
    s16 max = 0;
    for (i = 0; i < v_size; i++)
    {
        if (v[i] > th)
        {
            if (v[i] > max)
            {
                max = v[i];
                pos = i;
            }
        }
    }
    return pos;
}

s16 index_of_min_with_th(s16 *v, u8 v_size, s16 th)
{
    s8 i, pos = -1;
    s16 min = 0;
    for (i = 0; i < v_size; i++)
    {
        if (v[i] < th)
        {
            if (v[i] < min)
            {
                min = v[i];
                pos = i;
            }
        }
    }
    return pos;
}

s16 index_of_min_with_ths(s16 *v, u8 v_size, s16 *th)
{
    s8 i, pos = -1;
    s16 min = 0;
    for (i = 0; i < v_size; i++)
    {
        if (v[i] < th[i])
        {
            if (v[i] < min)
            {
                min = v[i];
                pos = i;
            }
        }
    }
    return pos;
}

// ************************************************************

void array_u16_sort(u16 *v, u8 len)
{
  u8 i = 0, exchange = 1; 
  u16 tmp = 0;

  while (exchange == 1) 
  { 
    exchange = 0; 
    for (i = 0; i < len - 1; i++) 
    {
      if (v[i] > v[i + 1])
      { 
        tmp = v[i]; 
        v[i] = v[i + 1]; 
        v[i + 1] = tmp; 
        exchange = 1; 
      }
    }
  } 
}

void array_s16_sort(s16 *v, u8 len)
{
  u8 i = 0, exchange = 1; 
  s16 tmp = 0;

  while (exchange == 1) 
  { 
    exchange = 0; 
    for (i = 0; i < len - 1; i++) 
    {
      if (v[i] > v[i + 1])
      { 
        tmp = v[i]; 
        v[i] = v[i + 1]; 
        v[i + 1] = tmp; 
        exchange = 1; 
      }
    }
  } 
}

// ************************************************************

// this function provides delay time in micro sec
void uDelay(const u32 usec)
{
  u32 count = 0;
  const u32 utime = (120 * usec / 7);
  do
  {
    if (++count > utime)
    {
      return;
    }
  }
  while (1);
}

void mDelay(const u32 msec)
{
  uDelay(msec * 1000);
}

// ************************************************************

void copy_bytes(u8 *dst, u8 *src, u16 len)
{
  u16 i = 0;
  while (i < len)
  {
    dst[i] = src[i];
    i++;
  }  
}

void copy_string(u8 *dst, u8 *src, u16 max_len)
{
  u16 i = 0, n = strlen((char*)src);
  while ((i < n) && (i < max_len))
  {
    dst[i] = src[i];
    i++;
  }  
}

// esempio con "R1B0001"
// n = 7
// max_len = 8
// dst = "R1B0001"  -> finisce con:  i = 7
// dst = "R1B0001_" -> finisce con:  i = 8
void copy_and_fill_string(u8 *dst, u8 *src, u16 max_len, u8 fill_char)
{
  u16 i = 0, n = strlen((char*)src);
  while ((i < n) && (i < max_len))
  {
    dst[i] = src[i];
    i++;
  }
  while (i < max_len)
  {
    dst[i] = fill_char;
    i++;
  }  
}

void init_string(u8 *s, u16 size, const char *default_value)
{
  u16 i = 0, n = strlen(default_value);
  while ((i < n) && (i < size - 1))
  {
    s[i] = default_value[i];
    i++;
  }
  while (i < size)
  {
    s[i] = 0;
    i++;
  }  
}

// ************************************************************

#include <stdlib.h>
#include <string.h>

u32 safe_atol(u8 *b, u16 len)
{
	#define LOCAL_BUFFER_SIZE 24
  u8 local_buffer[LOCAL_BUFFER_SIZE];
	
  u32 ret;
  
  // ci vuole >= perche' in posizione len vado a mettere il fine stringa!
  if (len >= LOCAL_BUFFER_SIZE) return 0;
  
  memcpy((u8*)local_buffer, b, len);  
  local_buffer[len] = 0;
          
  ret = atol((char*)local_buffer);
	return ret;	
}

// ************************************************************

void struct_to_zero(u8 *p, u32 len)
{
	u32 i;
	for (i = 0; i < len; i++) 
		p[i] = 0;	
}

void copy_struct(u8 *dst, u8 *src, u32 len)
{
	u32 i;
	for (i = 0; i < len; i++)
		dst[i] = src[i];
}
