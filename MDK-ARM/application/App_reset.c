#include "App_reset.h"

extern uint8_t app_boot_update_status;

uint8_t write_data_buff[257]={0};
//uint8_t w25q64_meta_buff[17]={0};

 uint8_t app_rec_start_buff[rec_buff_len]={0};
 uint16_t app_rec_start_len=0;
 // 应用程序接收数据总长度
 uint32_t app_rec_total_len=0;
 //接收到的crc
 uint32_t app_rec_crc=0;
 //接收到的版本号
 uint8_t app_rec_ver[8]={0};
 //发送完成标志
 uint8_t reset_flag=0;

 extern uint32_t last_rec_time;
 //实际接收数据长度
 extern uint16_t uart_rx_full_len;

 Bootloader_status boot_status=BOOTLOADER_STATUS_INIT_LEN;


FIRMWARE_InfoCB firm_info;
Onenet_InfoCB onenet_info;
uint8_t OTA_current_version[OTA_VER_MAX_LEN]={0};

void Onenet_Info_Set(void)
{
     while (1)
        {
            printf("输入设置ONENET云设备证书信息:\r\n");
            printf("格式如下：\r\n");                                                           
			printf("/ClientID(8)/ProductID(16)/DeviceKey(48)/USERID(8)/OTA_ACCESSKEY(40)/\r\n");
            HAL_UARTEx_ReceiveToIdle(&huart1,app_rec_start_buff,rec_buff_len,&app_rec_start_len,HAL_MAX_DELAY);
                if(sscanf((const char *)app_rec_start_buff,"/%[^/]/%[^/]/%[^/]/%[^/]/%[^/]/",onenet_info.ClientID,onenet_info.ProductID,onenet_info.DeviceKey,onenet_info.USERID,onenet_info.OTA_ACCESSKEY)==5)
                {
                    HAL_Delay(100);
                    AT24C02_WriteBytes(ONENET_INFO_ADDR, (uint8_t*)&onenet_info,ONENET_INFOCB_SIZE);
                    printf("设置ONENET云设备证书信息成功\r\n");
                    break;
                }else{
                    printf("数据输入格式错误\r\n");
                }
                
        }

}

void Onenet_Info_Read(void)
{
    memset(&onenet_info,0,ONENET_INFOCB_SIZE);
    AT24C02_ReadBytes(ONENET_INFO_ADDR,(uint8_t*)&onenet_info,ONENET_INFOCB_SIZE);
}

void Onenet_Info_Printf(void)
{
    printf("--------------------------ONENET云设备证书信息-------------------------\r\n");
    printf("ClientID: %s\r\n",onenet_info.ClientID);
    printf("ProductID: %s\r\n",onenet_info.ProductID);
    printf("DeviceKey: %s\r\n",onenet_info.DeviceKey);
    printf("USERID: %s\r\n",onenet_info.USERID);
    printf("OTA_ACCESSKEY: %s\r\n",onenet_info.OTA_ACCESSKEY);
    printf("---------------------------------------------------------------------\r\n\r\n");
}

void Flash_VER_Read(uint32_t addr)
{
    Int_w25q64_read_data_with_32addr( addr,(uint8_t*)&firm_info,FIRM_INFOCB_SIZE);
    // firm_info.firm_crc=(w25q64_meta_buff[0]<<24)|(w25q64_meta_buff[1]<<16)|(w25q64_meta_buff[2]<<8)|w25q64_meta_buff[3];
    // firm_info.firm_size=(w25q64_meta_buff[4]<<24)|(w25q64_meta_buff[5]<<16)|(w25q64_meta_buff[6]<<8)|w25q64_meta_buff[7];
    // memcpy(firm_info.firm_ver,w25q64_meta_buff+8,OTA_VER_MAX_LEN);
    
}

void Current_VER_Read(void)
{
    memset(OTA_current_version,0,OTA_VER_MAX_LEN);
    AT24C02_ReadBytes(OTA_VER_ADDR,(uint8_t*)OTA_current_version,OTA_VER_MAX_LEN);
}

void Current_VER_Write(uint8_t *ver)
{
    AT24C02_WriteBytes(OTA_VER_ADDR,ver,OTA_VER_MAX_LEN);
}

void Igde_and_update_count_rst(void)
{
    uint8_t data[2]={0};
    AT24C02_WriteBytes(RETRY_UPDATE_COUNT_ADDR,data,2);
}

void OTA_VER_Set(void)
{
    while (1)
        {
            printf("输入设置当前版本号:\r\n");
            printf("格式如下：\r\n");                                                           
			printf("V1.0\r\n");
            HAL_UARTEx_ReceiveToIdle(&huart1,app_rec_start_buff,rec_buff_len,&app_rec_start_len,HAL_MAX_DELAY);
            if(app_rec_start_len==OTA_VERSION_LEN)
            {
                uint32_t temp;
                if(sscanf((const char *)app_rec_start_buff,"V%d.%d",&temp,&temp)==2)
                {
                    memset(OTA_current_version,0,OTA_VER_MAX_LEN);  
                    memcpy(OTA_current_version,app_rec_start_buff,OTA_VERSION_LEN);
                    // memset(ota_info.ota_ver,0,OTA_VER_MAX_LEN);  
                    // memcpy(ota_info.ota_ver,app_rec_start_buff,OTA_VERSION_LEN);
                    HAL_Delay(100);
                    AT24C02_WriteBytes(OTA_VER_ADDR, OTA_current_version,OTA_VER_MAX_LEN);
                    // HAL_Delay(100);
                    // AT24C02_WriteBytes(OTA_INFO_ADDR,ota_info.ota_ver,OTA_VER_MAX_LEN);
                    printf("设置当前版本号成功\r\n");
                    break;
                }else{
                    printf("版本号格式错误\r\n");
                }
                
            }else{
                printf("版本号长度错误\r\n");
            }
        }
}

void App_Version_Rollback(void)
{
    //从外部flash的备份区回滚应用程序
        printf("rollback app...\r\n");
        App_update_write_app_flash(FLASH_META1_ADDR);
        if(App_update_check_app_crc(app_size,app_crc))
        {
            //擦除标志位
            HAL_Delay(100);
          AT24C02_WriteByte(CHECK_UPDATE_ADDR,BOOT_NO_UPDATE);
          HAL_Delay(100);
          //Flash_VER_Read(FLASH_META1_ADDR);
          Current_VER_Write(app_ver);
          HAL_Delay(100);
          Igde_and_update_count_rst();

          printf("rollback app ok\r\n");
        }else{
            //失败进入出厂程序
            printf("rollback app failed\r\n");
            app_boot_update_status=BOOT_RESET;
        }
}

 void Bootloader_Info(void)
 {
    
    while(1)
    {
        printf("\r\n");
        printf("[1]串口IAP下载\r\n");
        printf("[2]设置当前固件版本号\r\n");
        printf("[3]查询固件版本号\r\n");
        printf("[4]设置Onenet信息\r\n");
        printf("[5]查询Onenet信息\r\n");
        printf("[6]回退版本\r\n");
        printf("[7]重启\r\n");
        HAL_UARTEx_ReceiveToIdle(&huart1,app_rec_start_buff,rec_buff_len,&app_rec_start_len,HAL_MAX_DELAY);
        if(app_rec_start_len==1)
        {
            switch (app_rec_start_buff[0])
        {
        case '1':
           App_res_bootloader_work();         
            break;
        case '2':
           OTA_VER_Set();
            break;
        case '3':
            Current_VER_Read();
            printf("当前固件版本号:%s\r\n",OTA_current_version);
            Flash_VER_Read(FLASH_META1_ADDR);
            printf("备份区固件版本号:%s,固件CRC:0x%08x,固件大小:%d字节\r\n",firm_info.firm_ver,firm_info.firm_crc,firm_info.firm_size);
            Flash_VER_Read(FLASH_META2_ADDR);
            printf("更新区固件版本号:%s,固件CRC:0x%08x,固件大小:%d字节\r\n",firm_info.firm_ver,firm_info.firm_crc,firm_info.firm_size);
            break;
        case '4':
            Onenet_Info_Set();
            break;
        case '5':
            Onenet_Info_Read();
            Onenet_Info_Printf();
            break;
        case '6':
            App_Version_Rollback();
            break;
        case '7':
            NVIC_SystemReset();
            break;
        default:
        printf("data error\r\n");
            break;
        }
    }else{
        printf("data error\r\n");
    }
    }
 }

 /**
  * @brief 初始化bootloader=> 打印日志启动
  * 
  */
 void App_res_bootloader_init(void)
 {
     printf("reset start\r\n");
     printf("wait user send data\r\n");
     printf("send 'start:len' to start\r\n");
     //boot_status=BOOTLOADER_STATUS_INIT_LEN;
    memset(app_rec_start_buff, 0, rec_buff_len);
 }


 /**
  * @brief 等待用户传输确认
  * 
  */
 void App_res_bootloader_run_len(void)
 {
     //使用非中断接收
     HAL_UARTEx_ReceiveToIdle(&huart1,app_rec_start_buff,rec_buff_len,&app_rec_start_len,HAL_MAX_DELAY);
     if(app_rec_start_len>0 )
     {
     char *start_str=strstr((const char *)app_rec_start_buff,"start:");
     if(start_str!=NULL)
     {
         app_rec_total_len=atoi(start_str+6);
         if(app_rec_total_len>0&&app_rec_total_len<=APP_END_ADDR-APP_START_ADDR)
         {
             printf("total len:%d\r\n",app_rec_total_len); 
             boot_status=BOOTLOADER_STATUS_INIT_CRC;
             printf("send 'start:crc' to start\r\n");
         }
         else if(app_rec_total_len>APP_END_ADDR-APP_START_ADDR)
         {
             printf("len too long\r\n");
         }
         else
         {
             printf("len error\r\n");
         }
        
     }
     else
     {
         printf("data error\r\n");
     }
       memset(app_rec_start_buff, 0, rec_buff_len);
     }
 }

void App_res_bootloader_run_crc(void)
{
    //使用非中断接收
     HAL_UARTEx_ReceiveToIdle(&huart1,app_rec_start_buff,rec_buff_len,&app_rec_start_len,HAL_MAX_DELAY);
     if(app_rec_start_len>0 )
     {
     char *start_str=strstr((const char *)app_rec_start_buff,"start:");
     if(start_str!=NULL)
     {
         char *endptr;
         unsigned long crc_value=strtoul(start_str+6,&endptr,16);
         
         if(endptr != start_str+6 && *endptr == '\0')
         {
             app_rec_crc=(uint32_t)crc_value;
             printf("crc:0x%08x\r\n",app_rec_crc);
             boot_status=BOOTLOADER_STATUS_INIT_VER;
             printf("send 'start:ver' to start\r\n");
         }
         else
         {
            printf("CRC error\r\n");
         }
        
     }
     else
     {
         printf("data error\r\n");
     }
     memset(app_rec_start_buff, 0, rec_buff_len);
     }
}


void App_res_bootloader_run_ver(void)
{
    //使用非中断接收
     HAL_UARTEx_ReceiveToIdle(&huart1,app_rec_start_buff,rec_buff_len,&app_rec_start_len,HAL_MAX_DELAY);
     if(app_rec_start_len>0 )
     {
     char *start_str=strstr((const char *)app_rec_start_buff,"start:");
     if(start_str!=NULL)
     {
        if(sscanf(start_str,"start:%4s",app_rec_ver)==1)
         {
             printf("ver:%s\r\n",app_rec_ver);
             boot_status=BOOTLOADER_STATUS_RUN;
         }
         else
         {
            printf("ver error\r\n");
         }
     }
     else
     {
         printf("data error\r\n");
     }
     memset(app_rec_start_buff, 0, rec_buff_len);
     }
}



uint8_t App_backup_change_boot_mode(uint32_t app_id)
{
    //1.1擦除足够空间
   uint16_t block_erase_count=(app_rec_total_len/(4096*16))+2;
//    if(block_erase_count>W25QXX_TYPE)
//    {
//          printf("app too large to backup\r\n");
//          NVIC_SystemReset();
//          return 1;
//    }
   for (uint16_t i = 0; i < block_erase_count; i++)
   {
     Int_w25q64_erase_block((uint8_t)((app_id>>16)+i));
   }
   //1.2写入元数据
//    w25q64_meta_buff[0]=(app_rec_crc>>24)&0xFF;
//    w25q64_meta_buff[1]=(app_rec_crc>>16)&0xFF;
//    w25q64_meta_buff[2]=(app_rec_crc>>8)&0xFF;
//    w25q64_meta_buff[3]=(app_rec_crc)&0xFF;////////////////////////手脚
//    w25q64_meta_buff[4]=(app_rec_total_len>>24)&0xFF;
//    w25q64_meta_buff[5]=(app_rec_total_len>>16)&0xFF;
//    w25q64_meta_buff[6]=(app_rec_total_len>>8)&0xFF;
//    w25q64_meta_buff[7]=app_rec_total_len&0xFF;
//    w25q64_meta_buff[8]=app_rec_ver[0];
//    w25q64_meta_buff[9]=app_rec_ver[1];
//    w25q64_meta_buff[10]=app_rec_ver[2];
//    w25q64_meta_buff[11]=app_rec_ver[3];
//    w25q64_meta_buff[12]=app_rec_ver[4];
//    w25q64_meta_buff[13]=app_rec_ver[5];
//    w25q64_meta_buff[14]=app_rec_ver[6];
//    w25q64_meta_buff[15]=app_rec_ver[7];

      firm_info.firm_crc=app_rec_crc;
      firm_info.firm_size=app_rec_total_len;
      memset(firm_info.firm_ver, 0, OTA_VER_MAX_LEN);
      memcpy(firm_info.firm_ver,app_rec_ver,OTA_VER_MAX_LEN);

   Int_w25q64_write_data_with_32addr(app_id,(uint8_t*)&firm_info,FIRM_INFOCB_SIZE);
   uint16_t write_len=0;
   uint16_t write_tmp_len=0;
   uint32_t crc_val=0;
   __HAL_CRC_DR_RESET(&hcrc);

   while(write_len<app_rec_total_len)
   {
    if(app_rec_total_len-write_len>=256)
    {
        write_tmp_len=256;
    }
    else
    {
        write_tmp_len=app_rec_total_len-write_len;
    }
    for(uint16_t i=0;i<write_tmp_len;i++)
    {
        write_data_buff[i]=*(__IO uint8_t*)(APP_START_ADDR+write_len+i);
    }
    crc_val=HAL_CRC_Accumulate(&hcrc,(uint32_t*)write_data_buff,(write_tmp_len+3)/4);
    Int_w25q64_write_data_with_32addr((app_id+0x10000)+write_len,write_data_buff,write_tmp_len);
    write_len+=write_tmp_len;
   }
   if(crc_val!=app_rec_crc)
   {
        printf("crc error\r\n");
        return 1;
   }
   return 0;
}
 /**
  * @brief 接收用户数据
  * 
  */
 void App_res_bootloader_rec_data(void)
 {
     // (1)软件方式
      if(last_rec_time!=0 && HAL_GetTick()-last_rec_time>BOOTLOADER_TIMEOUT_MS)
      {
          boot_status=BOOTLOADER_STATUS_CHECK_DATA;
      }

 }

 /**
  * @brief 校验用户数据
  * 
  */
 uint8_t App_res_bootloader_check_data(void)
 {
     if(uart_rx_full_len==app_rec_total_len)
     {
         printf("data len check ok\r\n");
         //校验crc
         uint32_t crc=App_crc_cal(APP_START_ADDR,app_rec_total_len);
         if(crc==app_rec_crc)
         {
             printf("crc check ok\r\n");
             boot_status=BOOTLOADER_STATUS_WRITE_W25Q64;
             return 0;
         }
         else
         {
             printf("crc check error\r\n");
             return 1;
         }     
     }
     else
     {
         printf("data check error or timeout\r\n");
         return 1;
     }

 }

 /**
  * @brief 跳转至应用程序
  * 
  */
 uint8_t App_res_bootloader_jump_app(void)
 {
     printf("jump app\r\n");
     return Int_bootloader_jump_to_app(APP_START_ADDR);
 }
uint8_t eeprom_buff[4]={0};
 /**
  * @brief 在mainwhile中运行
  * 
  */
 void App_res_bootloader_work(void)
 {
    uint8_t back_count=0;
    while (1)
    {
        switch (boot_status)
     {
     case BOOTLOADER_STATUS_INIT_LEN:
         App_res_bootloader_init();
         App_res_bootloader_run_len();
         break;
     case BOOTLOADER_STATUS_INIT_CRC:
         App_res_bootloader_run_crc();
         break;
    case BOOTLOADER_STATUS_INIT_VER:
         App_res_bootloader_run_ver();
         break;
     case BOOTLOADER_STATUS_RUN:        
         Int_bootloader_erase_flash(APP_START_ADDR,(APP_END_ADDR-APP_START_ADDR)/FLASH_PAGE_SIZE);
         printf("erase flash ok\r\n");
         printf("ready to receive app\r\n");
         //flag=0;
         boot_status=BOOTLOADER_STATUS_REC_DATA;
         Int_bootloader_receive_app();
         break;
     case BOOTLOADER_STATUS_REC_DATA:
         App_res_bootloader_rec_data();
         break;
     case BOOTLOADER_STATUS_CHECK_DATA:
        
         if(App_res_bootloader_check_data())
         {
             printf("app rec error,reset\r\n");
             NVIC_SystemReset();
             return;
         }
         break;
     case BOOTLOADER_STATUS_WRITE_W25Q64:
         HAL_Delay(1000);
         printf("backing up...\r\n");
         AT24C02_WriteByte(CHECK_UPDATE_ADDR,BOOT_BACKUP);
         HAL_Delay(1000);
         
         while(App_backup_change_boot_mode(FLASH_META1_ADDR))
            {
                HAL_Delay(100);
                printf("backup error,try again\r\n");
                back_count++;
                if(back_count>3)
                {
                    printf("backup failed,reset\r\n");
                    NVIC_SystemReset();
                }
            }
         //App_backup_change_boot_mode(FLASH_META1_ADDR);
         //测试用
        //   eeprom_buff[0]=BOOT_UPDATE;
        //   eeprom_buff[1]=((uint8_t)(CHECK_KEY>>8)&0xFF);
        //   eeprom_buff[2]=(uint8_t)(CHECK_KEY&0xFF);
        //   eeprom_buff[3]=0x00;
        //   AT24C02_WriteBytes(CHECK_UPDATE_ADDR,eeprom_buff,4);
         AT24C02_WriteByte(CHECK_UPDATE_ADDR,BOOT_NO_UPDATE);
         HAL_Delay(100);
         Current_VER_Write(app_rec_ver);
         printf("write w25q64 ok\r\n");
         boot_status=BOOTLOADER_STATUS_JUMP_APP;
         break;
     case BOOTLOADER_STATUS_JUMP_APP:
         if(App_res_bootloader_jump_app())
         {
             printf("jump app error,reset\r\n");
             return;
         }
         break;
     default:
         break;
     }
    }
 }


 /**
  * @brief 计算crc32
  * 
  * @param flash_addr  flash地址
  * @param len         数据长度
  * @return uint32_t   crc32值
  */
 uint32_t App_crc_cal(uint32_t flash_addr,uint16_t len)
{
    uint32_t *crc_addr=(uint32_t *)flash_addr;
    uint16_t crc_count=(len+3)/4;

    __HAL_CRC_DR_RESET(&hcrc);
    uint32_t crc_val=HAL_CRC_Calculate(&hcrc,crc_addr,crc_count);
    return crc_val;
}
