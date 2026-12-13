#include <string.h>
#include "HOST_COMM.h"
#include "HOST_COMM_Internal.h"
#include "Checksum16.h"
#include "SYSTEM_STRUCTS.h"
#include "system.h"
#include "utils.h"

#if IS_BOOT
#include "flash.h"
#else
#include "EEvar.h"
#include "SYSTEM_DATA.h"
#include "laser.h"
#endif

static const u16 activity_timeout_ms = 5000;

enum {
  STATUS_LSB_FIRST = 0x01,
  STATUS_BOOT = 0x08,
  STATUS_READ_MULTI = 0x80,
  REPLY_ERROR = 0x80
};

#if IS_BOOT
static const u16 flash_timer_inactive = 0xffff;
static const u16 flash_run_delay_ms = 1000;

enum {
  HOST_COMM_CMD_FLASH_WRITE = 0x42,
  HOST_COMM_CMD_FLASH_ADDRESS = 0x45,
  HOST_COMM_CMD_FLASH_ERASE = 0x48,
  HOST_COMM_CMD_FLASH_RUN = 0x49
};
#endif

enum {
  RET_ERROR,
  RET_OK,
  RET_NO_ANSWER
};

typedef struct {
  u8 code;
  u8 (*f)(u8 *request, u8 *reply);
} t_HOST_COMM_Command;

typedef struct {
  u8 flag_reset_ecu : 1;
  u8 flag_save_params : 1;
  u16 activity_timeout;
  u32 command_counter;
  u32 crc_error;
} HOST_COMM_Var_t;

__IO HOST_COMM_Var_t HOST_COMM_Var;

extern void HOST_COMM_reset_ecu_cb(void);
extern void HOST_COMM_save_params_cb(void);

void HOST_COMM_Init(void)
{
  HOST_COMM_Var.flag_reset_ecu = 0;
  HOST_COMM_Var.flag_save_params = 0;
  HOST_COMM_Var.activity_timeout = 0;
  HOST_COMM_Var.command_counter = 0;
}

void HOST_COMM_Task1ms(void)
{
  if (HOST_COMM_Var.activity_timeout)
    HOST_COMM_Var.activity_timeout--;
}

void HOST_COMM_TaskMain(void)
{
  if (HOST_COMM_Var.flag_reset_ecu)
  {
    HOST_COMM_Var.flag_reset_ecu = 0;
    HOST_COMM_reset_ecu_cb();
  }

  if (HOST_COMM_Var.flag_save_params)
  {
    HOST_COMM_Var.flag_save_params = 0;
    HOST_COMM_save_params_cb();
  }

  if (HOST_COMM_Var.command_counter && !HOST_COMM_Var.activity_timeout)
    HOST_COMM_Var.command_counter = 0;
}

static u16 read_u16_be(const u8 *bytes)
{
  return (u16)(((u16)bytes[0] << 8) | bytes[1]);
}

static void set_reply_header(u8 *reply, u8 command, u8 payload_size)
{
  reply[0] = payload_size;
  reply[1] = command;
}

static u8 system_status(u8 *request, u8 *reply)
{
  if (request[0] != 0)
    return RET_ERROR;

  set_reply_header(reply, request[1], 2);
  reply[2] = STATUS_LSB_FIRST | STATUS_READ_MULTI | (IS_BOOT ? STATUS_BOOT : 0);
  reply[3] = 0;
  return RET_OK;
}

static u8 firmware_info(u8 *request, u8 *reply)
{
  if (request[0] != 0)
    return RET_ERROR;

  set_reply_header(reply, request[1], SW_VERSION_SIZE);
  reply[2] = HOST_COMM_BUFFER_SIZE;
  memcpy(&reply[3], SW_VERSION, SW_VERSION_SIZE - 1);
  return RET_OK;
}

static u8 serial_number(u8 *request, u8 *reply)
{
  if (request[0] != 0)
    return RET_ERROR;

#if IS_BOOT
  const void *serial = SERIAL_NUMBER;
#else
  const void *serial = EEvar.SerialNumber;
#endif

  set_reply_header(reply, request[1], SERIAL_NUMBER_SIZE - 1);
  memcpy(&reply[2], serial, SERIAL_NUMBER_SIZE - 1);
  return RET_OK;
}

static u8 reset_ecu(u8 *request, u8 *reply)
{
  if (request[0] != 0)
    return RET_ERROR;

  HOST_COMM_Var.flag_reset_ecu = 1;
  set_reply_header(reply, request[1], 0);
  return RET_NO_ANSWER;
}

static u8 save_params(u8 *request, u8 *reply)
{
  if (request[0] != 0)
    return RET_ERROR;

  HOST_COMM_Var.flag_save_params = 1;
  set_reply_header(reply, request[1], 0);
  return RET_OK;
}

static const t_SystemStruct *find_parameter_range(u8 id, u16 offset, u8 size)
{
  const t_SystemStruct *entry = SYSTEM_STRUCTS_FindById(id);
  if (!entry || offset >= entry->size || size > entry->size - offset)
    return NULL;

  return entry;
}

static u8 read_param(const u8 *request, u8 *reply, u16 offset, u8 size)
{
  const t_SystemStruct *entry = find_parameter_range(request[2], offset, size);
  if (!entry || size > HOST_COMM_BUFFER_MAX_DATALEN)
    return RET_ERROR;

  set_reply_header(reply, request[1], size);
  memcpy(&reply[2], entry->addr + offset, size);
  return RET_OK;
}

static u8 write_param(const u8 *request, u8 *reply, u16 offset, u8 param_header_size)
{
  u8 size = request[0] - param_header_size;
  const t_SystemStruct *entry = find_parameter_range(request[2], offset, size);
  if (!entry)
    return RET_ERROR;

  memcpy(entry->addr + offset, &request[HOST_COMM_BUFFER_LEN_HEADER + param_header_size], size);
  set_reply_header(reply, request[1], 0);
  return RET_OK;
}

static u8 read_param_offset8(u8 *request, u8 *reply)
{
  if (request[0] != 3)
    return RET_ERROR;

  return read_param(request, reply, request[3], request[4]);
}

static u8 write_param_offset8(u8 *request, u8 *reply)
{
  if (request[0] <= 2)
    return RET_ERROR;

  return write_param(request, reply, request[3], 2);
}

static u8 read_param_offset16(u8 *request, u8 *reply)
{
  if (request[0] != 4)
    return RET_ERROR;

  return read_param(request, reply, read_u16_be(&request[3]), request[5]);
}

static u8 write_param_offset16(u8 *request, u8 *reply)
{
  if (request[0] <= 3)
    return RET_ERROR;

  return write_param(request, reply, read_u16_be(&request[3]), 3);
}

static u8 read_params_multi(u8 *request, u8 *reply)
{
  const u8 field_size = 4;
  u8 payload_size = request[0];
  if (payload_size % field_size != 0)
    return RET_ERROR;

  for (u16 i = 0; i < payload_size; i += field_size)
  {
    u16 pos = HOST_COMM_BUFFER_LEN_HEADER + i;
    u8 size = request[pos + 3];
    u16 offset = read_u16_be(&request[pos + 1]);
    const t_SystemStruct *entry = find_parameter_range(request[pos], offset, size);
    if (!entry || size > field_size)
      return RET_ERROR;

    // Each reply keeps the four-byte slot. UTdrive reads only the requested bytes.
    memmove(&reply[pos], &request[pos], field_size);
    memcpy(&reply[pos], entry->addr + offset, size);
  }

  set_reply_header(reply, request[1], payload_size);
  return RET_OK;
}

#if IS_BOOT

static u32 program_address;

static u8 flash_write(u8 *request, u8 *reply)
{
  u8 len = request[0];
  if (len != FLASH_WRITE_SIZE || !program_address)
    return RET_ERROR;

  UserTimers.PowerOnJump = flash_timer_inactive;
  u8 status = FlashWrite(program_address, len, &request[2]) ? 0 : 1;
  if (status == 0)
    program_address += len;

  set_reply_header(reply, request[1], 1);
  reply[2] = status;
  return RET_OK;
}

static u8 flash_set_address(u8 *request, u8 *reply)
{
  if (request[0] != 4)
    return RET_ERROR;

  u32 address = read_u32_le(&request[2]);
  if (address < USER_FLASH_ADDR || address > APPLICATION_ADDR + APPLICATION_MAX_SIZE - FLASH_WRITE_SIZE ||
      address % FLASH_WRITE_SIZE != 0)
    return RET_ERROR;

  program_address = address;
  UserTimers.PowerOnJump = flash_timer_inactive;
  set_reply_header(reply, request[1], 1);
  reply[2] = 0;
  return RET_OK;
}

static u8 flash_erase(u8 *request, u8 *reply)
{
  if (request[0] != 4)
    return RET_ERROR;

  u32 size = read_u32_le(&request[2]);
  if (!size || size > APPLICATION_ADDR + APPLICATION_MAX_SIZE - USER_FLASH_ADDR)
    return RET_ERROR;

  UserTimers.PowerOnJump = flash_timer_inactive;
  program_address = 0;
  if (!FlashErase(USER_FLASH_ADDR, size))
    return RET_ERROR;

  set_reply_header(reply, request[1], 1);
  reply[2] = 0;
  return RET_OK;
}

static u8 run_application(u8 *request, u8 *reply)
{
  if (request[0] != 0 || !System_UserProgramValid())
    return RET_ERROR;

  set_reply_header(reply, request[1], 0);
  UserTimers.FlashOpComplete = flash_run_delay_ms;
  return RET_OK;
}

#else

static void write_u16_be(u8 *bytes, u16 value)
{
  bytes[0] = (u8)(value >> 8);
  bytes[1] = (u8)value;
}

/*
  ricevo i seguenti segnali:
    u8  ManualMode
    s16 ManualTargetDuty
    s16 ManualTargetBalance
  rispondo con i seguenti:
    s16 Duty
    s16 Balance
    u16 PowerSupplies.Main
    s16 SensorPos
    u8  SensorOutRange
    u8  LASER_Is_ProtectedAreaDetected()
*/
static u8 _cmd_manual_v1(u8 *b, u8 *b1)
{
  if (b[0] != 5) return RET_ERROR; // richiesti 5 byte di dati
  // recupero i segnali
  SYSTEM_DATA.ManualParams.ManualMode          = b[2]; // deve essere a 1 per abilitare il "manual mode"
  SYSTEM_DATA.ManualParams.ManualTargetDuty    = (s16)read_u16_be(&b[3]);
  SYSTEM_DATA.ManualParams.ManualTargetBalance = (s16)read_u16_be(&b[5]);
  // 10 byte di risposta
  b1[0] = 10;
  b1[1] = b[1];
  // riempo il buffer
  write_u16_be(&b1[2], (u16)SYSTEM_DATA.DriveParams.Duty);
  write_u16_be(&b1[4], (u16)SYSTEM_DATA.DriveParams.Balance);
  write_u16_be(&b1[6], (u16)SYSTEM_DATA.PowerSupplies.Main);
  write_u16_be(&b1[8], (u16)SYSTEM_DATA.DriveParams.SensorPos);
  b1[10] = SYSTEM_DATA.DriveParams.SensorOutRange;
  b1[11] = LASER_Is_ProtectedAreaDetected();
  // ricarico il timer uscita da manual mode
  SYSTEM_DATA.ManualParams.TimeoutCommand = 2500;
  // ok
  return RET_OK;
}

#endif

static const t_HOST_COMM_Command HOST_COMM_Commands[] = {
  { 0x08, system_status },
  { 0x09, serial_number },
  { 0x0A, firmware_info },
  { 0x0B, reset_ecu },
  { 0x14, save_params },

  { 0x0C, read_param_offset8 },
  { 0x0D, write_param_offset8 },
  { 0x0E, read_param_offset16 },
  { 0x0F, write_param_offset16 },
  { 0x50, read_params_multi },

#if IS_BOOT
  { HOST_COMM_CMD_FLASH_WRITE,   flash_write },
  { HOST_COMM_CMD_FLASH_ADDRESS, flash_set_address },
  { HOST_COMM_CMD_FLASH_ERASE,   flash_erase },
  { HOST_COMM_CMD_FLASH_RUN,     run_application },
#else
  { 0x60, _cmd_manual_v1 },
#endif
};

static void set_error_reply(u8 *reply, u8 command)
{
  reply[0] = 0;
  reply[1] = command | REPLY_ERROR;
  Checksum16_Append(reply, HOST_COMM_BUFFER_LEN_HEADER);
}

static const t_HOST_COMM_Command *find_command(u8 code)
{
  for (u16 i = 0; i < sizeof(HOST_COMM_Commands) / sizeof(HOST_COMM_Commands[0]); i++)
  {
    if (HOST_COMM_Commands[i].code == code)
      return &HOST_COMM_Commands[i];
  }

  return 0;
}

HOST_COMM_ProcessCommandResult_t HOST_COMM_ProcessCommand(u8 *b_rx, u32 rx_len, u8 *b_tx)
{
  if (rx_len < HOST_COMM_BUFFER_OVERHEAD || rx_len > HOST_COMM_BUFFER_SIZE ||
      rx_len != (u32)(b_rx[0] + HOST_COMM_BUFFER_OVERHEAD) || !Checksum16_VerifyBuffer(b_rx, rx_len))
  {
    HOST_COMM_Var.crc_error++;
    return HOST_COMM_PROC_CMD_RES__CRC_ERR;
  }

  u8 code = b_rx[1];
#if IS_BOOT
  if (UserTimers.FlashOpComplete != flash_timer_inactive &&
      (code == HOST_COMM_CMD_FLASH_WRITE || code == HOST_COMM_CMD_FLASH_ADDRESS ||
       code == HOST_COMM_CMD_FLASH_ERASE))
  {
    set_error_reply(b_tx, code);
    return HOST_COMM_PROC_CMD_RES__SEND_MSG;
  }
#endif

  const t_HOST_COMM_Command *command = find_command(code);
  if (!command)
    return HOST_COMM_PROC_CMD_RES__NOT_FOUND;

  u8 result = command->f(b_rx, b_tx);
  HOST_COMM_Var.activity_timeout = activity_timeout_ms;
  HOST_COMM_Var.command_counter++;

  switch (result)
  {
    case RET_ERROR:
      set_error_reply(b_tx, code);
      return HOST_COMM_PROC_CMD_RES__SEND_MSG;

    case RET_OK:
      Checksum16_Append(b_tx, b_tx[0] + HOST_COMM_BUFFER_LEN_HEADER);
      return HOST_COMM_PROC_CMD_RES__SEND_MSG;

    default:
      return HOST_COMM_PROC_CMD_RES__NO_ANSWER;
  }
}
