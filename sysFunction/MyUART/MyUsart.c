/************************* 头文件 *************************/
#include "MyUsart.h"
#include "gd32f4xx_usart.h"                   // Device header
#include <stdlib.h>
#include <string.h>
/************************* 本地变量 *************************/
// 串口接收环形缓冲区结构
typedef struct {
    uint8_t buffer[UART_RX_BUF_SIZE];
    volatile uint16_t head;
    volatile uint16_t tail;
    volatile uint8_t overflow;  // 溢出标志
} uart_rx_buffer_t;
static uart_rx_buffer_t rx_buf;
/************************* 宏 *************************/

/************************* 全局变量 *************************/


/************************* 本地函数 *************************/

/************************* 函数接口 *************************/

/************************* 函数接口 *************************/
void MyUsartInit(void)
{
	// 初始化缓冲区
    rx_buf.head = 0;
    rx_buf.tail = 0;
	rx_buf.overflow = 0;
    memset(rx_buf.buffer, 0, UART_RX_BUF_SIZE);
}
//串口接收中断服务回调函数
void USART0_IRQCallBack(void)
{
    if(RESET != usart_interrupt_flag_get(USART0, USART_INT_FLAG_RBNE))
    {
        uint8_t data = usart_data_receive(USART0);
        uint16_t next = (rx_buf.head + 1) % UART_RX_BUF_SIZE;
        
        if(next == rx_buf.tail) 
        {
            // 缓冲区溢出时设置标志位，但继续覆盖最旧数据
            rx_buf.overflow = 1;
            rx_buf.tail = (rx_buf.tail + 1) % UART_RX_BUF_SIZE; // 丢弃最旧数据
        }
        rx_buf.buffer[rx_buf.head] = data;
        rx_buf.head = next;
        
        usart_interrupt_flag_clear(USART0, USART_INT_FLAG_RBNE);
    }    
}
// 检查是否有完整命令 (包含错误恢复机制)
uint8_t uart_rx_ready(void) 
{
    if(rx_buf.overflow) // 如果有溢出标志，强制重置缓冲区
    {
        rx_buf.tail = rx_buf.head;  // 丢弃所有数据
        rx_buf.overflow = 0;
        return 0;
    }
    uint16_t pos = rx_buf.tail;
    uint16_t end_pos = rx_buf.head;
    uint8_t has_content = 0;
    
    // 跳过起始空白符
    while(pos != end_pos) {
        uint8_t c = rx_buf.buffer[pos];
        if(c != '\r' && c != '\n' && c != ' ' && c != '\t') {
            break;
        }
        pos = (pos + 1) % UART_RX_BUF_SIZE;
    }
    
    // 查找命令结束符
    while(pos != end_pos) {
        uint8_t c = rx_buf.buffer[pos];
        
        if(c == '\r' || c == '\n') {
            return has_content;  // 遇到结束符且之前有内容
        }
        
        if(c >= 0x20 && c <= 0x7E) {
            has_content = 1;
        }
        
        pos = (pos + 1) % UART_RX_BUF_SIZE;
    }
    
    // 处理未结束的长命令（超过缓冲区75%）
    uint16_t data_len = (end_pos >= rx_buf.tail) ? 
                       (end_pos - rx_buf.tail) : 
                       (UART_RX_BUF_SIZE - rx_buf.tail + end_pos);
    
    if(data_len > (UART_RX_BUF_SIZE * 3 / 4) && has_content) 
    {
        return 1;  // 强制处理长命令
    }
    
    return 0;
}
// 提取命令并重置缓冲区状态
int uart_get_command(char* out_buf, uint16_t max_len)
{
    uint16_t len = 0;
    uint16_t start_pos = rx_buf.tail;
    uint16_t end_pos = rx_buf.head;
    uint8_t found_end = 0;
    
    // 跳过起始空白符
    while(start_pos != end_pos && len < max_len - 1) {
        uint8_t c = rx_buf.buffer[start_pos];
        if(c != '\r' && c != '\n' && c != ' ' && c != '\t') {
            break;
        }
        start_pos = (start_pos + 1) % UART_RX_BUF_SIZE;
    }
    
    // 提取命令内容
    uint16_t pos = start_pos;
    while(pos != end_pos && len < max_len - 1) {
        uint8_t c = rx_buf.buffer[pos];
        
        if(c == '\r' || c == '\n') {
            found_end = 1;
            break;
        }
        
        if(c >= 0x20 && c <= 0x7E) {
            out_buf[len++] = c;
        }
        
        pos = (pos + 1) % UART_RX_BUF_SIZE;
    }
    out_buf[len] = '\0';
    
    // 寻找命令实际结束位置
    uint16_t new_tail = pos;
    if(found_end) {
        // 跳过所有连续结束符
        while(new_tail != end_pos) {
            uint8_t c = rx_buf.buffer[new_tail];
            if(c != '\r' && c != '\n') {
                break;
            }
            new_tail = (new_tail + 1) % UART_RX_BUF_SIZE;
        }
    } else {
        // 未找到结束符时，保留未处理部分
        new_tail = start_pos;
    }
    
    // 原子更新缓冲区
    __disable_irq();
    rx_buf.tail = new_tail;
    __enable_irq();
    
    return len;
}
//从串口接收浮点数
float parse_float_from_uart(void) {
	char cmd[UART_RX_CMD_MAX];
    while(1)//等待获取"浮点数"
    {
        if(uart_rx_ready()) 
        {
            uart_get_command(cmd, sizeof(cmd));
            return atof(cmd); // 字符串转浮点
        }
    }
}

