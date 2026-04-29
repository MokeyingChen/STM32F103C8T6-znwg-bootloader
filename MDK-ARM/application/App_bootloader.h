#ifndef __APP_BOOTLOADER_H
#define __APP_BOOTLOADER_H

#include "Int_W25Q64.h"
#include "Int_AT24C02.h"
#include "Int_bootloader.h"
#include "App_reset.h"

extern uint8_t meta_app_buff[9];
extern uint32_t app_crc;
extern uint32_t app_size;

//
extern uint8_t flash_data_buff[1025];

//#define APP_LED_5000_CRC 0xe50a8f33
//#define APP_LED_4000_BIN 4160

//#define APP_znjj_CRC 0x7efc833f
//#define APP_znjj_BIN 48940

//#define APP_LED_5000_CRC 0xf5dad30b

//#define APP_LED3_5000_CRC 0x75b7d931
//#define APP_LED3_5000_BIN 4172

//#define APP_LED_6000_CRC 0x285e878c
//#define APP_LED_6000_BIN 4172
//#define APP_LED_6000_VER V1.0

/*                       at24c02                                 */

//当前版本号地址
#define OTA_VER_ADDR 0x00

// 更新标志地址
#define CHECK_UPDATE_ADDR 0x08

// 校验键地址
#define CHECK_KEY_ADDR 0x09
#define CHECK_KEY 0x5A6B 

// 更新标志值
#define BOOT_UPDATE 0x01
#define BOOT_NO_UPDATE 0x02
#define BOOT_UNABLE_UPDATE 0x03
#define BOOT_RESET 0X04
#define BOOT_BURN 0X05//烧录中，从外部flash的下载区下载到内部flash过程
#define BOOT_DOWNLOAD 0X06//下载中，通过外写入到外部flash下载区过程
#define BOOT_BACKUP 0X07//备份中，从内部flash的应用区备份到外部flash的备份区过程
#define BOOT_COVER 0x08//覆盖中，从外部flash的更新区覆盖到外部flash备份区过程
//更新次数地址
#define RETRY_UPDATE_COUNT_ADDR 0x0B
//最大更新次数
#define RETRY_UPDATE_COUNT_MAX 3
//复位次数地址
#define IGDE_RESET_COUNT_ADDR 0x0C
//最大复位次数
#define IGDE_RESET_COUNT_MAX 3

//芯片FLASH页大小
//#define FLASH_PAGE_SIZE 1024

uint8_t App_update_check_meta_data(uint32_t app_addr);
uint8_t App_update_write_app_flash(uint32_t app_addr);
 uint8_t App_update_check_app_crc(uint32_t app_size,uint32_t app_crc);

/**
 * @brief 检查是否有新的应用程序更新
 * 
 */
void App_bootloader_check_update(void);

void App_bootloader_check_default(void);

void App_bootloader_update(void);

void App_bootloader_jump_app(void);

void App_bootloader_jump_boot(void);
#endif

