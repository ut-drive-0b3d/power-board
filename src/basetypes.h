#ifndef __BASETYPES_H
#define __BASETYPES_H	

#include "stm32f4xx.h"

#define PORT_NULL (GPIO_TypeDef*)0

// ****************************************************************************

// alcuni di questi nomi sono troppo brevi !!!
// controllare e eventualmente rivederli come fatto per t_ActionValue

typedef enum {
  OFF = 0,
  ON
} t_ENABLE;

typedef enum {
  NOT_TRIGGERED = 0,
  TRIGGERED
} t_TRIGGER;

typedef enum {
  LEVEL_LOW = 0,
  LEVEL_HIGH,
} t_LEVEL;

typedef enum {
  OPEN = 0,
  CLOSE
} t_STATUS;

typedef enum {
  READY = 0,
  GO
} t_ONESHOT;

typedef enum {
  FALSE = 0,
  TRUE
} t_BOOL;

typedef enum {
	ACTION_VALUE__NONE 	= 0,
	ACTION_VALUE__GO 	 	= 0xA5 // = 165
} t_ActionValue;

typedef enum {
	SAVE_VALUE__NONE 		= 0,
	SAVE_VALUE__GO 	 		= 0x8E 
} t_SaveValue;



typedef unsigned char       BOOLEAN;	
typedef unsigned char       U8;		    
typedef signed char         S8;		    
typedef unsigned short      U16;		
typedef signed short        S16;		
typedef unsigned long       U32;		
typedef signed long         S32;	

//typedef unsigned char     u8;		    
//typedef signed char       s8;		    
//typedef unsigned short    u16;		
//typedef signed short      s16;		
//typedef unsigned long     u32;		
//typedef signed long       s32;	

typedef u8                  CHAR; // da usare per il tool, specificare sempre il size fra []

/** \brief Boolean true value. */
#define BLT_TRUE       (1)
/** \brief Boolean false value. */
#define BLT_FALSE      (0)
/** \brief NULL pointer value. */
#define BLT_NULL       ((void *)0)

typedef unsigned char   blt_bool;                     /**<  boolean type               */
typedef char            blt_char;                     /**<  character type             */
typedef unsigned long   blt_addr;                     /**<  memory address type        */
typedef unsigned char   blt_int8u;                    /**<  8-bit unsigned integer     */
typedef signed char     blt_int8s;                    /**<  8-bit   signed integer     */
typedef unsigned short  blt_int16u;                   /**< 16-bit unsigned integer     */
typedef signed short    blt_int16s;                   /**< 16-bit   signed integer     */
typedef unsigned int    blt_int32u;                   /**< 32-bit unsigned integer     */
typedef signed int      blt_int32s;                   /**< 32-bit   signed integer     */

#define U8_MAX     (255)
#define S8_MAX     (127)
#define S8_MIN     (-128)
#define U16_MAX    (65535u)
#define S16_MAX    (32767)
#define S16_MIN    (-32768)
#define U32_MAX    (4294967295uL)
#define S32_MAX    (2147483647)
#define S32_MIN    (-2147483648uL)

#endif
