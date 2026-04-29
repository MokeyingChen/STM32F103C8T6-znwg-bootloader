#ifndef __INT_BOOTLOADER_H__
#define __INT_BOOTLOADER_H__ 

#include "usart.h"
#include "stdlib.h"
#include "string.h"
#include "Int_W25Q64.h"

#define UART_RX_BUFF_LEN 512

//程序写入地址 =>  B区20K A区(64-20)K
#define APP_START_ADDR 0x08006000
#define APP_END_ADDR 0x08010000
#define STACK_ADDR 0x20000000

/*                       w25q64                                 */
//备份区 元数据信息地址
#define META_APP1_ADDR_BLOCK 0x00
#define META_APP1_ADDR_SECTOR 0x00
#define META_APP1_ADDR_PAGE 0x00
#define META_APP1_ADDR_ADDR 0x00

#define META_APP2_ADDR_BLOCK 0x01
#define META_APP2_ADDR_SECTOR 0x00
#define META_APP2_ADDR_PAGE 0x00
#define META_APP2_ADDR_ADDR 0x00

//程序存储判断
#define APP_START_ADDR_MIN 0x001000
#define APP_SIZE_MAX APP_END_ADDR-APP_START_ADDR
#define APP_SIZE_MIN 500

//w25q64备份区  元数据存储地址    放到第0块第0个扇区
#define FLASH_META1_ADDR 0x000000|((0)<<16)
//w25q64备份区  应用程序存储地址  放到第0块第一个扇区
#define FLASH_APP1_ADDR 0x000000|((0+1)<<16)

//w25q64下载区  元数据存储地址    放到第中间块第0个扇区
#define FLASH_META2_ADDR 0x000000|(W25QXX_TYPE<<16)
//w25q64下载区  应用程序存储地址  存放到第中间块第一个扇区
#define FLASH_APP2_ADDR 0x000000|((W25QXX_TYPE+1)<<16)



/**
 * @brief  串口接收 
 * 
 */
void Int_bootloader_receive_app(void);
/**
 * @brief 跳转到A区
 */
uint8_t Int_bootloader_jump_to_app(uint32_t app_start_addr);

/**
 * @brief  外部可调用，提前擦除flash
 * 
 */
void Int_bootloader_erase_flash(uint32_t page_addr,uint16_t pages);
#endif
