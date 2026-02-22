/************************* 头文件 *************************/
#include "MyFlash.h"
#include "MyUsart.h"
#include "SPI_FLASH.h"
#include "User.h"
#include <stdio.h>
/************************* 本地变量 *************************/

/************************* 宏 *************************/

/************************* 全局变量 *************************/
uint32_t flash_id = 0;		 //记录读取到的外部flash id

/************************* 本地函数 *************************/

/************************* 函数接口 *************************/
float read_ratio_from_flash() 
{
    float value;
    spi_flash_buffer_read((uint8_t *)&value, RATIO_ADDRESS, sizeof(float));
    return value;
}

// 将变比写入Flash
void write_ratio_to_flash(float value) 
{
	spi_flash_sector_erase(RATIO_ADDRESS & ~0xFFF); 
    spi_flash_buffer_write((uint8_t*)&value, RATIO_ADDRESS, sizeof(float));
}

// 从Flash中读取阈值
float read_limit_from_flash() 
{
    float value;
    spi_flash_buffer_read((uint8_t*)&value, LIMIT_ADDRESS, sizeof(float));
    return value;
}

// 将阈值写入Flash
void write_limit_to_flash(float value) 
{
	spi_flash_sector_erase(LIMIT_ADDRESS & ~0xFFF);
    spi_flash_buffer_write((uint8_t*)&value, LIMIT_ADDRESS, sizeof(float));
}
void ReadWritePowerCnt(void) 
{
    
    spi_flash_buffer_read((uint8_t*)&power_on_count, powercount_ADDRESS, sizeof(power_on_count));//读取上电次数
    
    power_on_count++;

    //写回并验证
    spi_flash_sector_erase(powercount_ADDRESS & ~0xFFF);  // 扇区擦除，地址对齐到扇区边界
    spi_flash_buffer_write((uint8_t*)&power_on_count, powercount_ADDRESS, sizeof(power_on_count));
    uint16_t verify;
    spi_flash_buffer_read((uint8_t*)&verify, powercount_ADDRESS, sizeof(power_on_count));
    if (verify != power_on_count) 
    {
        printf("Flash write failed! Expected: %d, Got: %d\r\n", power_on_count, verify);
    }
    else
    {
        printf("Flash write succeeded. Power count updated to: %d\r\n", power_on_count);
    }
}

