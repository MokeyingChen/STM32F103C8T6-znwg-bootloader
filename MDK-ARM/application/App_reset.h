#ifndef __APP_RESET_H__
#define __APP_RESET_H__

#include "Int_bootloader.h"
#include "crc.h"
#include "Int_W25Q64.h"
#include "App_bootloader.h"
#include "Int_AT24C02.h"
#include <stdint.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

#define rec_buff_len 128
#define BOOTLOADER_TIMEOUT_MS 2000

#define OTA_VER_MAX_LEN  8
#define FIRM_INFOCB_SIZE sizeof(FIRMWARE_InfoCB)
//OTA版本号长度  格式: V1.0
#define OTA_VERSION_LEN  4

typedef struct
{

    uint32_t firm_crc;
    uint32_t firm_size;
	  uint8_t firm_ver[OTA_VER_MAX_LEN];
}FIRMWARE_InfoCB;

#define ONENET_INFO_ADDR 0x30
#define ONENET_INFOCB_SIZE sizeof(Onenet_InfoCB)

typedef struct
{
  uint8_t ClientID[8];
  uint8_t ProductID[16];
  uint8_t DeviceKey[48];
  uint8_t USERID[8];
  uint8_t OTA_ACCESSKEY[40];
}Onenet_InfoCB;



 typedef enum
 {
  BOOTLOADER_STATUS_INFO,

   BOOTLOADER_STATUS_INIT_LEN,
   BOOTLOADER_STATUS_INIT_CRC,
   BOOTLOADER_STATUS_INIT_VER,
   BOOTLOADER_STATUS_RUN,
   BOOTLOADER_STATUS_REC_DATA,
   BOOTLOADER_STATUS_CHECK_DATA,
   BOOTLOADER_STATUS_WRITE_W25Q64,
   BOOTLOADER_STATUS_JUMP_APP
 }Bootloader_status;


extern uint8_t app_ver[OTA_VER_MAX_LEN];
extern FIRMWARE_InfoCB firm_info;

extern uint8_t OTA_current_version[OTA_VER_MAX_LEN];

void Flash_VER_Read(uint32_t addr);
void Current_VER_Read(void);  
void Current_VER_Write(uint8_t *ver);
void Igde_and_update_count_rst(void);
void App_Version_Rollback(void);
void Bootloader_Info(void);

 /**
  * @brief 初始化bootloader=> 打印日志启动
  * 
  */
 void App_res_bootloader_init(void);

 /**
  * @brief 等待用户传输确认
  * 
  */
 void App_res_bootloader_run_len(void);

 void App_res_bootloader_run_crc(void);

 uint8_t App_backup_change_boot_mode(uint32_t app_id);
 /**
  * @brief 接收用户数据
  * 
  */
 void App_res_bootloader_rec_data(void);

 /**
  * @brief 校验用户数据
  * 
  * @return uint8_t 校验结果 0:成功 1:失败
  */
 uint8_t App_res_bootloader_check_data(void);

 /**
  * @brief 跳转至应用程序
  * 
  */
 uint8_t App_res_bootloader_jump_app(void);

 /**
  * @brief 在mainwhile中运行
  * 
  */
 void App_res_bootloader_work(void);
/**
 * @brief 计算crc32
 * 
 * @param flash_addr  flash地址
 * @param len         数据长度
 * @return uint32_t   crc32值
 */
 uint32_t App_crc_cal(uint32_t flash_addr,uint16_t len);
#endif

