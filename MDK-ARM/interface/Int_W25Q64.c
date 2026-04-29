#include "Int_W25Q64.h"


void Int_w25q64_start(void)
{
    HAL_GPIO_WritePin(W25Q64_CS_GPIO_Port, W25Q64_CS_Pin, GPIO_PIN_RESET);
}

void Int_w25q64_stop(void)
{
    HAL_GPIO_WritePin(W25Q64_CS_GPIO_Port, W25Q64_CS_Pin, GPIO_PIN_SET);
}

void Int_w25q64_write_byte(uint8_t data)
{
    HAL_SPI_Transmit(&hspi2, &data, 1, 100);
}

uint8_t Int_w25q64_read_byte(void)
{
     uint8_t data;
     HAL_SPI_Receive(&hspi2, &data, 1, 100);
     return data;
}

void Int_w25q64_read_id(uint8_t *mf_id, uint16_t *dev_id)
{
    Int_w25q64_start();
    Int_w25q64_write_byte(W25Q64_READ_ID);
    *mf_id = Int_w25q64_read_byte();
    *dev_id = Int_w25q64_read_byte() << 8;
    *dev_id |= Int_w25q64_read_byte();
    Int_w25q64_stop();
}

static void Int_w25q64_wait_busy(void)
{
    Int_w25q64_start();
    Int_w25q64_write_byte(W25Q64_READ_STATUS_REG);
     while (Int_w25q64_read_byte() & W25Q64_STATUS_REG_BUSY)
     {
         Int_w25q64_stop();
         Int_w25q64_start();
         Int_w25q64_write_byte(W25Q64_READ_STATUS_REG);
     }
    Int_w25q64_stop();
}

/**
 * @brief 读取W25Q64指定地址的数据
 * @param addr 读取地址一共22位，0x000000-0x7FFFFF  一次擦除4096字节 一次写入256字节
 * @param data 读取数据缓存
 * @param len 读取数据长度
 */
void Int_w25q64_read_data(uint8_t block,uint8_t sector,uint8_t page,uint8_t addr, uint8_t *data, uint16_t len)
{
     Int_w25q64_wait_busy();
     Int_w25q64_start();
     Int_w25q64_write_byte(W25Q64_READ_DATA);
     uint32_t addr_24=(uint32_t)block<<16|(uint32_t)sector<<12|(uint32_t)page<<8|(uint32_t)addr;
     Int_w25q64_write_byte((uint8_t)(addr_24>>16));
     Int_w25q64_write_byte((uint8_t)(addr_24>>8));
     Int_w25q64_write_byte((uint8_t)addr_24);
     for (uint16_t i = 0; i < len; i++)
     {
         data[i] = Int_w25q64_read_byte();
     }
     Int_w25q64_stop();
}

void Int_w25q64_read_data_with_32addr(uint32_t addr, uint8_t *data, uint16_t len)
{
     Int_w25q64_wait_busy();
     Int_w25q64_start();
     Int_w25q64_write_byte(W25Q64_READ_DATA);
     Int_w25q64_write_byte((uint8_t)(addr>>16)&0xFF);
     Int_w25q64_write_byte((uint8_t)(addr>>8)&0xFF);
     Int_w25q64_write_byte((uint8_t)addr&0xFF);
     for (uint16_t i = 0; i < len; i++)
     {
         data[i] = Int_w25q64_read_byte();
     }
     Int_w25q64_stop();
}

static void Int_w25q64_write_enable(void)
{
    Int_w25q64_wait_busy();
    Int_w25q64_start();
    Int_w25q64_write_byte(W25Q64_WRITE_ENABLE);
    Int_w25q64_stop();
}

void Int_w25q64_write_data(uint8_t block,uint8_t sector,uint8_t page,uint8_t addr, uint8_t *data, uint16_t len)
{
    Int_w25q64_write_enable();
    Int_w25q64_start();
    uint32_t addr_24=(uint32_t)block<<16|(uint32_t)sector<<12|(uint32_t)page<<8|(uint32_t)addr;
    Int_w25q64_write_byte(W25Q64_WRITE_DATA);
    Int_w25q64_write_byte((uint8_t)(addr_24>>16));
    Int_w25q64_write_byte((uint8_t)(addr_24>>8));
    Int_w25q64_write_byte((uint8_t)addr_24);
    for (uint16_t i = 0; i < len; i++)
    {
        Int_w25q64_write_byte(data[i]);
    }
    Int_w25q64_stop();
    Int_w25q64_wait_busy();
}

void Int_w25q64_write_data_with_32addr(uint32_t addr, uint8_t *data, uint16_t len)
{
    Int_w25q64_write_enable();
    Int_w25q64_start();
    Int_w25q64_write_byte(W25Q64_WRITE_DATA);
    Int_w25q64_write_byte((uint8_t)(addr>>16)&0xFF);
    Int_w25q64_write_byte((uint8_t)(addr>>8)&0xFF);
    Int_w25q64_write_byte((uint8_t)addr&0xFF);
    for (uint16_t i = 0; i < len; i++)
    {
        Int_w25q64_write_byte(data[i]);
    }
    Int_w25q64_stop();
    Int_w25q64_wait_busy();
}


void Int_w25q64_erase_sector(uint8_t block,uint8_t sector)
{
    Int_w25q64_write_enable();
    Int_w25q64_start();
    Int_w25q64_write_byte(W25Q64_ERASE_SECTOR);
    uint32_t addr_24=(uint32_t)block<<16|(uint32_t)sector<<12;
    Int_w25q64_write_byte((uint8_t)(addr_24>>16)&0xFF);
    Int_w25q64_write_byte((uint8_t)(addr_24>>8)&0xFF);
    Int_w25q64_write_byte((uint8_t)addr_24&0xFF);
    Int_w25q64_stop();
    Int_w25q64_wait_busy();
}

void Int_w25q64_erase_block(uint8_t block)
{
    Int_w25q64_write_enable();
    Int_w25q64_start();
    Int_w25q64_write_byte(W25Q64_ERASE_BLOCK);
    uint32_t addr_24=(uint32_t)block<<16;
    Int_w25q64_write_byte((uint8_t)(addr_24>>16)&0xFF);
    Int_w25q64_write_byte((uint8_t)(addr_24>>8)&0xFF);
    Int_w25q64_write_byte((uint8_t)addr_24&0xFF);
    Int_w25q64_stop();
    Int_w25q64_wait_busy();
}
