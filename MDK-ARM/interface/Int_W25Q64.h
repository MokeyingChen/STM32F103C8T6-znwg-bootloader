#ifndef __INT_W25Q64_H__
#define __INT_W25Q64_H__

#include "spi.h"

#define W25QXX_TYPE 64

#define W25Q64_READ_ID 0x9F
#define W25Q64_READ_STATUS_REG 0x05
#define W25Q64_STATUS_REG_BUSY 0x01

#define W25Q64_READ_DATA 0x03
#define W25Q64_WRITE_ENABLE 0x06
#define W25Q64_WRITE_DATA 0x02

#define W25Q64_ERASE_SECTOR 0x20
#define W25Q64_ERASE_BLOCK 0xD8 //64K块擦除


void Int_w25q64_start(void);

void Int_w25q64_stop(void);

void Int_w25q64_write_byte(uint8_t data);

uint8_t Int_w25q64_read_byte(void);

void Int_w25q64_read_id(uint8_t *mf_id, uint16_t *dev_id);

/**
 * @brief 读取W25Q64指定地址的数据
 * @param addr 读取地址一共22位，0x000000-0x7F F F FF  一次擦除4096字节 一次写入256字节
 * @param data 读取数据缓存
 * @param len 读取数据长度
 */
void Int_w25q64_read_data(uint8_t block,uint8_t sector,uint8_t page,uint8_t addr, uint8_t *data, uint16_t len);

void Int_w25q64_read_data_with_32addr(uint32_t addr, uint8_t *data, uint16_t len);

void Int_w25q64_write_data(uint8_t block,uint8_t sector,uint8_t page,uint8_t addr, uint8_t *data, uint16_t len);

void Int_w25q64_write_data_with_32addr(uint32_t addr, uint8_t *data, uint16_t len);

void Int_w25q64_erase_sector(uint8_t block,uint8_t sector);

void Int_w25q64_erase_block(uint8_t block);
#endif
