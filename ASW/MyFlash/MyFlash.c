/************************* 头文件 *************************/
#include "MyFlash.h"
#include "MyUsart.h"
#include "SPI_FLASH.h"


/************************* 本地变量 *************************/

/************************* 宏 *************************/

/************************* 全局变量 *************************/
uint32_t flash_id = 0;		 //记录读取到的外部flash id

/************************* 本地函数 *************************/

/************************* 函数接口 *************************/
float read_ratio_from_flash() {
    float value;
    spi_flash_buffer_read((uint8_t *)&value, RATIO_ADDRESS, sizeof(float));
    return value;
}

// 将变比写入Flash
void write_ratio_to_flash(float value) {
	  spi_flash_sector_erase(RATIO_ADDRESS & ~0xFFF); 
    spi_flash_buffer_write((uint8_t*)&value, RATIO_ADDRESS, sizeof(float));
}

// 从Flash中读取阈值
float read_limit_from_flash() {
    float value;
    spi_flash_buffer_read((uint8_t*)&value, LIMIT_ADDRESS, sizeof(float));
    return value;
}

// 将阈值写入Flash
void write_limit_to_flash(float value) {
	  spi_flash_sector_erase(LIMIT_ADDRESS & ~0xFFF);
    spi_flash_buffer_write((uint8_t*)&value, LIMIT_ADDRESS, sizeof(float));
}

