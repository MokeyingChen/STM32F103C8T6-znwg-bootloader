#include "App_bootloader.h"
#include "main.h"
uint8_t app_boot_update_status=BOOT_NO_UPDATE;
uint16_t app_boot_flag=0;



/**
 * @brief 检查是否有新的应用程序更新
 * 
 */
void App_bootloader_check_update(void)
{
    HAL_Delay(100);
    //printf("app_crc_val=0x%08x\r\n",App_crc_cal(APP_START_ADDR,4172));
    // uint8_t meta_app1_buff[9];
    // Int_w25q64_read_data_with_32addr(FLASH_META1_ADDR,meta_app1_buff,8);
    // uint32_t app1_crc=(meta_app1_buff[0]<<24)|(meta_app1_buff[1]<<16)|(meta_app1_buff[2]<<8)|meta_app1_buff[3];
    // uint32_t app1_size=(meta_app1_buff[4]<<24)|(meta_app1_buff[5]<<16)|(meta_app1_buff[6]<<8)|meta_app1_buff[7];
    // uint8_t app1_ver[OTA_VER_MAX_LEN]={0};
    // memcpy(app1_ver,meta_app1_buff+8,OTA_VER_MAX_LEN);
    // printf("app1_crc=%d,app1_size=%d,app1_ver=%s\r\n",app1_crc,app1_size,app1_ver);
    

    printf("bootloader start\r\n");
    printf("check update\r\n");
    uint8_t data[4];
    AT24C02_ReadBytes(CHECK_UPDATE_ADDR,data,4);
    uint16_t key=(data[1]<<8)|data[2];
    if(key!=CHECK_KEY)
    {
        printf("check key reset\r\n");
        data[0]=BOOT_NO_UPDATE;
        data[1]=((uint8_t)(CHECK_KEY>>8));
        data[2]=(uint8_t)CHECK_KEY;
        data[3]=0x00;
        AT24C02_WriteBytes(CHECK_UPDATE_ADDR,data,4);
        HAL_Delay(10);
    }
    else
    {
        if(__HAL_RCC_GET_FLAG(RCC_FLAG_IWDGRST)!=RESET)
	{
		__HAL_RCC_CLEAR_RESET_FLAGS();
        printf("iwdg reset\r\n");
        uint8_t reset_count=0;
        HAL_Delay(100);
        reset_count=AT24C02_ReadByte(IGDE_RESET_COUNT_ADDR);
        HAL_Delay(100);
        if(reset_count<IGDE_RESET_COUNT_MAX)
        {
            reset_count++;
            AT24C02_WriteByte(IGDE_RESET_COUNT_ADDR,reset_count);
        }
        else
        {
            printf("reset count max\r\n");
            reset_count=0;
            AT24C02_WriteByte(IGDE_RESET_COUNT_ADDR,reset_count);
            app_boot_update_status=0x55;
        }
        
	}else{
        app_boot_update_status=data[0];
    }
            
    }
    


}

 //按键回调
  void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
 {
     if(GPIO_Pin==KEY1_Pin)
     {
        if(app_boot_flag==0)
        {
            app_boot_update_status=BOOT_RESET;
            
        }
        
     }
 }

void App_bootloader_check_default(void)
{
    printf("3秒内按下按键进入出厂设置程序\r\n");
    HAL_Delay(3000);

}

uint8_t meta_app_buff[9];
uint32_t app_crc=0;
uint32_t app_size=0;
uint8_t app_ver[OTA_VER_MAX_LEN]={0};
//
uint8_t flash_data_buff[1025]={0};

//校验应用程序元数据信息
 uint8_t App_update_check_meta_data(uint32_t app_addr)
{
    Int_w25q64_read_data_with_32addr( app_addr,meta_app_buff,8);
    app_crc=(meta_app_buff[0]<<24)|(meta_app_buff[1]<<16)|(meta_app_buff[2]<<8)|meta_app_buff[3];
    app_size=(meta_app_buff[4]<<24)|(meta_app_buff[5]<<16)|(meta_app_buff[6]<<8)|meta_app_buff[7];
    for(uint8_t i=0;i<OTA_VER_MAX_LEN;i++)
    {
        app_ver[i]=meta_app_buff[i+8];
    }
    
    // if(app_addr<APP_START_ADDR_MIN)
    // {
    //     printf("app start addr error\r\n");
    //     return;
    // }
    if(app_size>APP_SIZE_MAX||app_size%2!=0)
    {
        printf("app size error\r\n");
        return 1;
    }
    //读程序判断2个字节
    Int_w25q64_read_data_with_32addr( app_addr|0x001000,meta_app_buff,8);
    //1.1校验栈顶地址
    uint32_t app_stack_ptr=meta_app_buff[0]|(meta_app_buff[1]<<8)|(meta_app_buff[2]<<16)|(meta_app_buff[3]<<24);
    uint32_t app_reset_handle=meta_app_buff[4]|(meta_app_buff[5]<<8)|(meta_app_buff[6]<<16)|(meta_app_buff[7]<<24);

    if((app_stack_ptr&0xFFFF0000)!=STACK_ADDR)
    {
        printf("stack addr error\r\n");
        return 1;
    }
    //1.2校验复位中断地址
    if(app_reset_handle<APP_START_ADDR||app_reset_handle>APP_END_ADDR)
    {
        printf("reset handle error\r\n");
        return 1;
    }
    return 0;
}

 uint8_t App_update_write_app_flash(uint32_t app_addr)
{
    // 1.1 读取元数据信息 前4个字节为应用程序地址，后4个字节为应用程序大小，高位在前
    // 2 校验元数据信息
    if(App_update_check_meta_data(app_addr)!=0)
    {
        return 1;
    }
    //3.写入程序
    Int_bootloader_erase_flash(APP_START_ADDR,(app_size/FLASH_PAGE_SIZE)+1);

    HAL_FLASH_Unlock();
    uint32_t app_size_left=app_size;
    uint16_t data_tmp;
    uint32_t write_data_size=0;
    while(app_size_left>=FLASH_PAGE_SIZE)
    {
        write_data_size=app_size-app_size_left;
        Int_w25q64_read_data_with_32addr( (app_addr|0x001000)+write_data_size,flash_data_buff,FLASH_PAGE_SIZE);
        app_size_left-=FLASH_PAGE_SIZE;
        for (uint16_t i = 0; i < FLASH_PAGE_SIZE; i += 2)
        {   
            if (i + 1 < FLASH_PAGE_SIZE)
            {
                data_tmp = flash_data_buff[i] | (flash_data_buff[i + 1] << 8);
                HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD, APP_START_ADDR + write_data_size + i, data_tmp);
            }
        }
    }
    if(app_size_left>0)
    {
        write_data_size=app_size-app_size_left;
        Int_w25q64_read_data_with_32addr( (app_addr|0x001000)+write_data_size,flash_data_buff,app_size_left);
        for (uint16_t i = 0; i < app_size_left; i += 2)
        {
            if (i + 1 < app_size_left)
            {
                data_tmp = flash_data_buff[i] | (flash_data_buff[i + 1] << 8);
                HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD, APP_START_ADDR + write_data_size + i, data_tmp);
            }
        }
    }
    HAL_FLASH_Lock();
    return 0;
}

 uint8_t App_update_check_app_crc(uint32_t app_size,uint32_t app_crc)
{
    uint32_t app_crc_tmp=0;
    app_crc_tmp=App_crc_cal(APP_START_ADDR,app_size);
    if(app_crc_tmp!=app_crc)
    {
        printf("app crc error\r\n");
        return 0;
    }
    else
    {
        printf("app crc ok\r\n");
        return 1;
    }
    
}

void App_bootloader_update(void)
{
    if(app_boot_update_status==BOOT_UPDATE||app_boot_update_status==BOOT_BURN)
    {
        HAL_Delay(100);
        AT24C02_WriteByte(CHECK_UPDATE_ADDR,BOOT_BURN);
        //将W25Q64中的程序写到Flash
        printf("updateing app...\r\n");
        if(App_update_write_app_flash(FLASH_META2_ADDR))
        {
            printf("update pack check error\r\n");
            AT24C02_WriteByte(CHECK_UPDATE_ADDR,BOOT_NO_UPDATE);
            return;
        }
        printf("update pack download ok,check crc...\r\n");

         if(App_update_check_app_crc(app_size,app_crc))
         {

        // //提取crc并保存
        // uint8_t meta_app_buff[8];
        // app_crc=App_crc_cal(APP_START_ADDR,app_size);
        // Int_w25q64_erase_sector((uint8_t)(FLASH_META2_ADDR>>16),0);
        // //1.2写入元数据
        // meta_app_buff[0]=(app_crc>>24)&0xFF;
        // meta_app_buff[1]=(app_crc>>16)&0xFF;
        // meta_app_buff[2]=(app_crc>>8)&0xFF;
        // meta_app_buff[3]=(app_crc)&0xFF;
        // meta_app_buff[4]=(app_size>>24)&0xFF;
        // meta_app_buff[5]=(app_size>>16)&0xFF;
        // meta_app_buff[6]=(app_size>>8)&0xFF;
        // meta_app_buff[7]=app_size&0xFF;
        // Int_w25q64_write_data_with_32addr(FLASH_META2_ADDR,meta_app_buff,8);
            //更新标志位
            HAL_Delay(100);
          AT24C02_WriteByte(CHECK_UPDATE_ADDR,BOOT_NO_UPDATE);
          HAL_Delay(100);
          Igde_and_update_count_rst();
          HAL_Delay(100);
          Current_VER_Write(app_ver);
        //   HAL_Delay(100);
        //   OTA_InfoCB_Read();
        //   memcpy(OTA_current_version,ota_info.ota_ver,OTA_VER_MAX_LEN);
        //   HAL_Delay(100);
        //   AT24C02_WriteBytes(OTA_VER_ADDR,OTA_current_version,OTA_VER_MAX_LEN);

          //如果校验成功,正常启动。。在下一次更新时在将更新区覆盖备份区
         }
         else
         {
             HAL_Delay(100);
             uint8_t retry_count=AT24C02_ReadByte(RETRY_UPDATE_COUNT_ADDR);
             if(retry_count<RETRY_UPDATE_COUNT_MAX)
             {
                 retry_count++;
                 printf("update failed:%d,reset",retry_count);
                 HAL_Delay(100);
                 AT24C02_WriteByte(RETRY_UPDATE_COUNT_ADDR,retry_count);
                 NVIC_SystemReset();
             }
             else
             {
                 printf("Unable to update,max retry count\r\n");
                 HAL_Delay(100);
                 AT24C02_WriteByte(CHECK_UPDATE_ADDR,BOOT_UNABLE_UPDATE);
                 HAL_Delay(100);
                 Igde_and_update_count_rst();
                 NVIC_SystemReset();
             }
         }
    }
    else if(app_boot_update_status==BOOT_UNABLE_UPDATE)
    {
        //从外部flash的备份区回滚应用程序
        printf("unable update,rollback app...\r\n");
         App_Version_Rollback();

        // App_update_write_app_flash(FLASH_META1_ADDR);
        // if(App_update_check_app_crc(app_size,app_crc))
        // {
        //     //擦除标志位
        //     HAL_Delay(100);
        //   AT24C02_WriteByte(CHECK_UPDATE_ADDR,BOOT_NO_UPDATE);
        //   HAL_Delay(100);
        //   AT24C02_WriteBytes(OTA_VER_ADDR,app_ver,OTA_VER_MAX_LEN);
        //   HAL_Delay(100);
        //   AT24C02_WriteByte(IGDE_RESET_COUNT_ADDR,0);
        //   printf("rollback app ok\r\n");
        // }else{
        //     //失败进入出厂程序
        //     printf("rollback app failed\r\n");
        //     app_boot_update_status = BOOT_RESET;
        // }

    }
    else if(app_boot_update_status==BOOT_RESET||app_boot_update_status==BOOT_BACKUP)
    {
        printf("go to reset \r\n"); 
    }
    else if(app_boot_update_status==BOOT_NO_UPDATE)
    {
        printf("no update\r\n");
    }
    else if(app_boot_update_status==0x55)
    {
        printf("iwdg set and rollback app \r\n");
        App_Version_Rollback();
        
    }
    else
    {
        printf("else status:%d\r\n",app_boot_update_status);
    }
}

void App_bootloader_jump_app(void)
{
    if (app_boot_update_status != BOOT_RESET&&app_boot_update_status!=BOOT_BACKUP)
    {
        HAL_Delay(100);
        if(Int_bootloader_jump_to_app(APP_START_ADDR))
        {
            printf("jump app failed\r\n");
            App_Version_Rollback();
            if(Int_bootloader_jump_to_app(APP_START_ADDR))
        {
            printf("jump app failed too,reset\r\n");
        }

        }
    }
       App_bootloader_jump_boot();

}


void App_bootloader_jump_boot(void)
{
    app_boot_flag=1;
    //点亮led表示运行恢复出厂设置程序
    HAL_GPIO_WritePin(LED_GPIO_Port,LED_Pin,GPIO_PIN_RESET);

    Bootloader_Info();
    
}
