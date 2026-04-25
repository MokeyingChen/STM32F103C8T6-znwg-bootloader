#include "Int_AT24C02.h"


uint8_t AT24C02_ReadByte(uint8_t addr)
{
    uint8_t data = 0;
    HAL_I2C_Mem_Read(&hi2c1, AT24C02_ADDR_R, addr, I2C_MEMADD_SIZE_8BIT, &data, 1, 100);
    return data;
}
void AT24C02_WriteByte(uint8_t addr, uint8_t data)
{
    HAL_I2C_Mem_Write(&hi2c1, AT24C02_ADDR_W, addr, I2C_MEMADD_SIZE_8BIT, &data, 1, 200);
}
void AT24C02_ReadBytes(uint8_t addr, uint8_t *data, uint16_t len)
{
    HAL_I2C_Mem_Read(&hi2c1, AT24C02_ADDR_R, addr, I2C_MEMADD_SIZE_8BIT, data, len, 1000);
}

/**
 * @brief  一次最多写一页需要判断，超过一页需要分多次写
 * @param  addr: Address to write
 * @param  data: Data to write
 * @param  len: Number of bytes to write
 * @retval None
 */
void AT24C02_WriteBytes(uint8_t addr, uint8_t *data, uint16_t len)
{
    if(addr + len> 255)
    {
        printf("超出AT24C02存储范围\r\n");
        return;
    }
    uint8_t page_remain_len = AT24C02_PAGE_SIZE - addr % AT24C02_PAGE_SIZE;

    if(len <= page_remain_len)
    {
        HAL_I2C_Mem_Write(&hi2c1, AT24C02_ADDR_W, addr, I2C_MEMADD_SIZE_8BIT, data, len, 1000);
    }
    else
    {
      uint8_t start_page_addr = addr;
      uint8_t page_count = 0;
      while(len > page_remain_len)
      {
        HAL_I2C_Mem_Write(&hi2c1, AT24C02_ADDR_W, start_page_addr, I2C_MEMADD_SIZE_8BIT, data + page_count * AT24C02_PAGE_SIZE, page_remain_len, 1000);
        page_count++;
        start_page_addr += page_remain_len;
        len -= page_remain_len;
        page_remain_len = AT24C02_PAGE_SIZE;
        HAL_Delay(10);
      }
      if(len != 0)
      {
        HAL_I2C_Mem_Write(&hi2c1, AT24C02_ADDR_W, start_page_addr, I2C_MEMADD_SIZE_8BIT, data + page_count * AT24C02_PAGE_SIZE, len, 1000);
      }
    }
}

