#include "Int_bootloader.h"
#include "main.h"
// 串口接收缓冲区
uint8_t uart_rx_buff[UART_RX_BUFF_LEN]={0};
uint16_t uart_rx_len=0;
uint16_t uart_rx_full_len=0;

uint16_t write_tmp_len=0;
//记录当前写入程序的偏移量
uint32_t flash_write_offset=0;
//记录前一次接收数据的时间
uint32_t last_rec_time=0;

//末尾可能出现的字节
uint8_t last_byte_flag=0;
uint8_t last_byte=0;
//  static void Int_flash_earse(void)
//  {
//      uint8_t is_erase = 0;
//          uint32_t page_addr = 0;
//          for (uint16_t i = 0; i < uart_rx_len; i++)
//          {
//              // 读取每个位置的值
//              uint8_t val = *(__IO uint8_t *)(APP_START_ADDR + flash_write_offset + i);
//              if (val != 0xff)
//              {
//                  //printf("erase:%d,%d,%c\r\n",i,flash_write_offset,val);
//                  is_erase = 1;
//                  page_addr = (APP_START_ADDR + flash_write_offset + i) - ((APP_START_ADDR + flash_write_offset + i) % FLASH_PAGE_SIZE);
//                  break;
//              }
//          }
//          // 2.2如果需要擦除则擦除当前页
//          if (is_erase)
//          {
//              FLASH_EraseInitTypeDef erase_init;
//              erase_init.TypeErase = FLASH_TYPEERASE_PAGES;
//              erase_init.Banks = FLASH_BANK_1;
//              erase_init.PageAddress = page_addr;
//              erase_init.NbPages = 1;
//              uint32_t page_error = 0;
//              HAL_FLASHEx_Erase(&erase_init, &page_error);
//          }
//  }

 static void Int_flash_write_with_last(void)
 {
     for (uint16_t i = 0; i < uart_rx_len; i += 2)
     {
         uint32_t flash_addr = APP_START_ADDR + flash_write_offset + i;
         uint16_t data16;
         if (i == 0)
         {
             data16 = last_byte | (uart_rx_buff[i] << 8);
         }
         else
         {
             data16 = uart_rx_buff[i - 1] | (uart_rx_buff[i] << 8);
         }
         HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD, flash_addr, data16);
     }
 }

 static void Int_flash_write_no_last(void)
 {
     for (uint16_t i = 0; i < uart_rx_len; i += 2)
     {
         uint32_t flash_addr = APP_START_ADDR + flash_write_offset + i;
         uint16_t data16;
         if(i+1<uart_rx_len)
         {
             data16 = uart_rx_buff[i] | (uart_rx_buff[i + 1] << 8);
             HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD, flash_addr, data16);
         }      
     }
 }

 static void Int_flash_write_halfword(void)
 {
     // 判断当前写入的长度是否为偶数
         if ((uart_rx_len + last_byte_flag) % 2 == 0)
         {
             if (last_byte_flag)
             {
                 // 说明上次遗留了一个字节 需要先写入这个字节和本次接收的第一个字节组成的16位数据
                 Int_flash_write_with_last();
                 // 2.4更新当前写入的偏移量
                 flash_write_offset += uart_rx_len+1;              
             }
             else
             {
                 // 正好能够写入，不会遗留字节
                 Int_flash_write_no_last();
                 // 2.4更新当前写入的偏移量
                 flash_write_offset += uart_rx_len;
             }
              last_byte_flag=0;
         }
         else
         {
             if (last_byte_flag)
             {
                 //上次遗留字节，但是偶数
                 Int_flash_write_with_last();
                 // 
                 flash_write_offset += uart_rx_len;
             }
             else
             {
                 Int_flash_write_no_last();
                 // 遗留最后一个字节
                 flash_write_offset += uart_rx_len-1;
             }
             last_byte=uart_rx_buff[uart_rx_len-1];
             last_byte_flag=1;
         }  
 }

/**
 * @brief  串口接收回调函数
 * @param  huart UART handler
 * @param  Size 
 */
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    if (huart == &huart1)
    {
        // 记录当前时间
        last_rec_time=HAL_GetTick();

        uart_rx_len = Size;
        uart_rx_full_len += uart_rx_len;   
        // printf("buff:%d\r\n",uart_rx_full_len);
        HAL_FLASH_Unlock();
        // 2.判断当前写入的地址是否为新一页 => 如果是则擦除当前页
        // 2.1遍历需要写入的地址―长度为当前接收的数据长度︰如果全部内容都是0xff 则说明已经擦除过了
        //擦除一页需要20-30ms
        //Int_flash_earse();
        // 2.3使用16位写入
        
        //flash写入16位数据要40us*256=10ms左右
        Int_flash_write_halfword();

        HAL_FLASH_Lock();

        memset(uart_rx_buff, 0, UART_RX_BUFF_LEN);

        __HAL_UART_CLEAR_OREFLAG(&huart1);
        __HAL_UART_CLEAR_IDLEFLAG(&huart1);
        HAL_UARTEx_ReceiveToIdle_IT(&huart1, uart_rx_buff, UART_RX_BUFF_LEN);
    }
}

/**
 * @brief 跳转到A区
 */
uint8_t Int_bootloader_jump_to_app(uint32_t app_start_addr)
{
    typedef void (*pFunc)(void);
    //1.校验
    //栈顶地址的值
    uint32_t app_stack_ptr=*(__IO uint32_t *)(app_start_addr);
    uint32_t app_reset_handle=*(__IO uint32_t *)(app_start_addr+4);

    //1.1校验栈顶地址
    if((app_stack_ptr&0xFFFF0000)!=STACK_ADDR)
    {
        printf("stack addr error\r\n");
        return 1;
    }

    //1.2校验复位中断地址
    if(app_reset_handle<app_start_addr||app_reset_handle>APP_END_ADDR)
    {
        printf("reset handle error\r\n");
        return 1;
    }
    printf("ready jump\r\n");
    //2注销bootloader程序
    //开启看门狗
    My_IWDG_Init();
	//2.1关闭中断
    __disable_irq();
	//手动注销内核
   NVIC_DisableIRQ(EXTI15_10_IRQn);
   NVIC_DisableIRQ(USART1_IRQn);

   //关闭systick
   SysTick->CTRL=0;
   SysTick->LOAD=0;
   SysTick->VAL=0;

    //关闭HAL库 注销外设配置 但不会注销内核
    HAL_DeInit();

    

    //2.2设置堆栈指针
    __set_MSP(app_stack_ptr);

    //2.3重定向中断向量表
    SCB->VTOR=app_start_addr;

    //跳转到A程序复位中断
    pFunc jump_to_app=(pFunc)app_reset_handle;
    jump_to_app();
    return 0;

}
/**
 * @brief  串口接收 
 * 
 */
void Int_bootloader_receive_app(void)
{
    __HAL_UART_CLEAR_OREFLAG(&huart1);
    __HAL_UART_CLEAR_IDLEFLAG(&huart1);
    HAL_UARTEx_ReceiveToIdle_IT(&huart1,uart_rx_buff,UART_RX_BUFF_LEN);
}

/**
 * @brief  外部可调用，提前擦除flash
 * 
 */
void Int_bootloader_erase_flash(uint32_t page_addr, uint16_t pages)
{
    HAL_FLASH_Unlock();
    FLASH_EraseInitTypeDef erase_init;
    erase_init.TypeErase = FLASH_TYPEERASE_PAGES;
    erase_init.Banks = FLASH_BANK_1;
    erase_init.PageAddress = page_addr;
    erase_init.NbPages = pages;
    uint32_t page_error = 0;
    HAL_FLASHEx_Erase(&erase_init, &page_error);
    HAL_FLASH_Lock();
}

