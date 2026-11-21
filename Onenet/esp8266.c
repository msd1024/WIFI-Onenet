
//单片机头文件
#include "stm32f10x.h"

//网络设备驱动
#include "esp8266.h"

//硬件驱动
#include "bsp_delay.h"
#include "bsp_usart.h"

//C库
#include <string.h>
#include <stdio.h>


#define ESP8266_WIFI_INFO		"AT+CWJAP=\"CMCC-2.4G\",\"18253035943\"\r\n"//wifi的账号和密码

#define ESP8266_ONENET_INFO		"AT+CIPSTART=\"TCP\",\"mqtts.heclouds.com\",1883\r\n"


//这里利用串口单个发命令，逐步去看一下返回的响应值

unsigned char esp8266_buf[512];
unsigned short esp8266_cnt = 0, esp8266_cntPre = 0;


//==========================================================
//	函数名称：	ESP8266_Clear
//
//	函数功能：	清空缓存
//
//	入口参数：	无
//
//	返回参数：	无
//
//	说明：		
//==========================================================
void ESP8266_Clear(void)
{

	memset(esp8266_buf, 0, sizeof(esp8266_buf));
	esp8266_cnt = 0;

}

//==========================================================
//	函数名称：	ESP8266_WaitRecive
//
//	函数功能：	等待接收完成
//
//	入口参数：	无
//
//	返回参数：	REV_OK-接收完成		REV_WAIT-接收超时未完成
//
//	说明：		循环调用检测是否接收完成
//==========================================================

_Bool ESP8266_WaitRecive(void)
{

	if(esp8266_cnt == 0)  //未接受							//如果接收计数为0 则说明没有处于接收数据中，所以直接跳出，结束函数
		return REV_WAIT;
		
	if(esp8266_cnt == esp8266_cntPre)				//如果上一次的值和这次相同，则说明接收完毕
	{
		int i;  // 先声明变量
      			UsartPrintf(USART_DEBUG, "[BUF HEX] ");  // %s 遇到0x00会停止打印，这里要打印16进制看实际数据
			for (i = 0; i < esp8266_cnt; i++) {
			    UsartPrintf(USART_DEBUG, "%02X ", esp8266_buf[i]);
			}
			UsartPrintf(USART_DEBUG, "打印\r\n");
		esp8266_cnt = 0;							//清0接收计数
			
		return REV_OK;		//接受完毕						//返回接收完成标志
	}
		
	esp8266_cntPre = esp8266_cnt;					//置为相同
	
	return REV_WAIT;		//接受中						//返回接收未完成标志 多次调用时候

}

//==========================================================
//	函数名称：	ESP8266_SendCmd
//
//	函数功能：	发送命令
//
//	入口参数：	cmd：命令
//				res：需要检查的返回指令
//
//	返回参数：	0-成功	1-失败
//
//	说明：		
//==========================================================
//_Bool ESP8266_SendCmd(char *cmd, char *res)
//{
//	
//	unsigned char timeOut = 200;

//	Usart_SendString(USART2, (unsigned char *)cmd, strlen((const char *)cmd));

//	
//	while(timeOut--)
//	{
//		if(ESP8266_WaitRecive() == REV_OK)							//如果收到数据
//		{
//			if(strstr((const char *)esp8266_buf, res) != NULL)		//如果检索到关键词
//			{
//				
//				ESP8266_Clear();									//清空缓存
//				
//				return 0;
//			}
//		}
//		
//		DelayXms(10);
//	}
//	
//	return 1;

//}




_Bool ESP8266_SendCmd(char *cmd, char *res)
{
    unsigned char timeOut = 200;

    Usart_SendString(USART2, (unsigned char *)cmd, strlen((const char *)cmd));

    while (timeOut--)
    {
        if (ESP8266_WaitRecive() == REV_OK)          // 如果收到数据
        {
            /* ===== 调试打印：每次收到数据都原样打出来 ===== */
            UsartPrintf(USART_DEBUG, "[RAW] %s\r\n", (char *)esp8266_buf);
            /* ============================================ */

            if (strstr((const char *)esp8266_buf, res) != NULL)  // 如果检索到关键词
            {
                ESP8266_Clear();                     // 清空缓存
                return 0;
            }
        }

        DelayXms(10);
    }

    return 1;
}

//==========================================================
//	函数名称：	ESP8266_SendData
//
//	函数功能：	发送数据
//
//	入口参数：	data：数据
//				len：长度
//
//	返回参数：	无
//
//	说明：		
//==========================================================
void ESP8266_SendData(unsigned char *data, unsigned short len)
{

	char cmdBuf[32];
	
	ESP8266_Clear();								//清空接收缓存
	sprintf(cmdBuf, "AT+CIPSEND=%d\r\n", len);		//发送命令
	if(!ESP8266_SendCmd(cmdBuf, ">"))				//收到‘>’时可以发送数据
	{
	
        Usart_SendString(USART2, data, len);       // 发送数据

        /* ===== 调试：等 500ms 把缓冲区内容打出来 ===== */
        DelayXms(500); // 这里必须等，让 SEND OK 和 +IPD 都进了缓冲区，ESP8266_GetIPD 一次就找到了 IPD
        UsartPrintf(USART_DEBUG, "[AFTER SEND RAW] %s\r\n", (char *)esp8266_buf); // 这里将单片机接收esp的回应原始消息打印出来
        /* =========================================== *///发送设备连接请求数据
	}

}

//==========================================================
//	函数名称：	ESP8266_GetIPD
//
//	函数功能：	获取平台返回的数据
//
//	入口参数：	等待的时间(乘以10ms)
//
//	返回参数：	平台返回的原始数据
//
//	说明：		不同网络设备返回的格式不同，需要去调试
//				如ESP8266的返回格式为	"+IPD,x:yyy"	x代表数据长度，yyy是数据内容


//==========================================================
unsigned char *ESP8266_GetIPD(unsigned short timeOut)
{

	char *ptrIPD = NULL;
	
	do
	{
		if(ESP8266_WaitRecive() == REV_OK)								//如果接收完成
		{	
			

			ptrIPD = strstr((char *)esp8266_buf, "IPD,");				//搜索“IPD”头
			
			if(ptrIPD == NULL)											//如果没找到，可能是IPD头的延迟，还是需要等待一会，但不会超过设定的时间
			{
				UsartPrintf(USART_DEBUG, "\"IPD\" not found\r\n");
			}
			else
			{
				ptrIPD = strchr(ptrIPD, ':');							//找到':'
				if(ptrIPD != NULL)
				{
					ptrIPD++;
					return (unsigned char *)(ptrIPD);
				}
				else
					return NULL;
				
			}
		}
		
		DelayXms(5);
        timeOut--;		//延时等待
	} while(timeOut>0);
	
	return NULL;														//超时还未找到，返回空指针

}

//==========================================================
//	函数名称：	ESP8266_Init
//
//	函数功能：	初始化ESP8266
//
//	入口参数：	无
//
//	返回参数：	无
//
//	说明：		
//==========================================================
//void ESP8266_Init(void)
//{
//		
//	
//	     
//	    // 这里进行实际测试返回值
//		ESP8266_Clear();
//	
//		UsartPrintf(USART_DEBUG, "1. AT\r\n");
//		while(ESP8266_SendCmd("AT\r\n", "OK"))
//		DelayXms(500);
//	
//		UsartPrintf(USART_DEBUG, "2. CWMODE\r\n");
//		while(ESP8266_SendCmd("AT+CWMODE=1\r\n", "OK"))
//		DelayXms(500);
//	
//		UsartPrintf(USART_DEBUG, "3. AT+CWDHCP\r\n");
//		while(ESP8266_SendCmd("AT+CWDHCP=1,1\r\n", "OK"))
//		DelayXms(500);
//	
//		UsartPrintf(USART_DEBUG, "4. CWJAP\r\n");
//		while(ESP8266_SendCmd(ESP8266_WIFI_INFO, "GOT IP"))
//		DelayXms(500);
//	
//		UsartPrintf(USART_DEBUG, "5. CIPSTART\r\n");
//		while(ESP8266_SendCmd(ESP8266_ONENET_INFO, "CONNECT"))
//		DelayXms(500);
//	
//		UsartPrintf(USART_DEBUG, "6. ESP8266 Init OK\r\n");
//}



void ESP8266_Init(void)
{
    /* 上电后模块可能正在自动重连并主动上报 ready / WIFI CONNECTED / WIFI GOT IP，
     * 先把接收缓冲区读空，避免后续命令被杂散数据干扰 */
    ESP8266_Clear();

    /* 1. 测试 AT 通信是否正常（手册 3.1.2）                     响应：OK */
    UsartPrintf(USART_DEBUG, "1. AT\r\n");
    while (ESP8266_SendCmd("AT\r\n", "OK"))
        DelayXms(500);

    /* 2. 设为 Station 模式，并关闭"切模式时自动重连 AP"（手册 3.2.3）
     *    第 2 个参数 0 = 禁用自动连接，避免模块自己抢先连 AP 打印上报，
     *    让连接动作完全由 MCU 掌控；若希望保留自动重连，写成 "AT+CWMODE=1\r\n" 即可
     *    响应：OK                                                     */
    UsartPrintf(USART_DEBUG, "2. CWMODE\r\n");
    while (ESP8266_SendCmd("AT+CWMODE=1,0\r\n", "OK"))
        DelayXms(500);

    /* 3. 开启 Station 的 DHCP（手册 3.2.13）
     *    参数：operate=1 启用；mode bit0 = Station DHCP，bit1 = SoftAP DHCP
     *    只有启用 DHCP 才能拿到路由器下发的 IPv4 地址，否则需另用 AT+CIPSTA 配静态 IP
     *    响应：OK                                                     */
    UsartPrintf(USART_DEBUG, "3. CWDHCP\r\n");
    while (ESP8266_SendCmd("AT+CWDHCP=1,1\r\n", "OK"))
        DelayXms(500);

    /* 4. 连接 AP（手册 3.2.5）
     *    成功响应：WIFI CONNECTED\r\nWIFI GOT IP\r\nOK
     *    这里等 "WIFI GOT IP"（等价于原代码的 "GOT IP"），比只等 "OK" 更可靠，
     *    可排除掉前面 CWMODE/CWDHCP 的 OK 造成的误匹配。
     *    失败时返回 +CWJAP:<error code>\r\nERROR，可在 SendCmd 超时分支里打印错误码定位。
     *    注意：本命令默认超时 15 s，重试间隔请保持 500 ms 以上、且不要限制总重试次数过少。 */
    UsartPrintf(USART_DEBUG, "4. CWJAP\r\n");
    while (ESP8266_SendCmd(ESP8266_WIFI_INFO, "WIFI GOT IP"))
        DelayXms(500);

    /* 4.1（可选）确认已拿到 IP，便于排查"连上但没 IP"（手册 3.2.4 / 3.3.14）
     *     AT+CWSTATE?  -> +CWSTATE:2,"your_ssid"   (2 = 已连 AP 且已获 IPv4)
     *     AT+CIPSTA?   -> +CIPSTA:ip:"192.168.3.112" ...                      */

    /* 5. 与服务器建立 TCP 连接（手册 3.3.6）
     *    单连接模式(AT+CIPMUX=0，默认)响应：CONNECT\r\nOK
     *    这里刻意匹配完整的 "CONNECT\r\nOK"：
     *    ESP32-C3 断线时主动上报的是 "WIFI DISCONNECT"（含 CONNECT 子串）和 "CLOSED"，
     *    只等 "CONNECT" 会被 DISCONNECT 误触发，这正是原 ESP8266 代码注释里踩过的坑。
     *    若需要多连接，先发 AT+CIPMUX=1，此时响应变为 "0,CONNECT\r\nOK"。 */
	UsartPrintf(USART_DEBUG, "5. CIPSTART\r\n");
	while (ESP8266_SendCmd(ESP8266_ONENET_INFO, "CONNECT\r\n\r\nOK"))
		DelayXms(500);

	UsartPrintf(USART_DEBUG, "CIPSTART loop exited!\r\n");  // 确认循环退出

    UsartPrintf(USART_DEBUG, "6. ESP32-C3 Init OK\r\n");

}


//==========================================================
//	函数名称：	USART2_IRQHandler
//
//	函数功能：	串口2收发中断
//
//	入口参数：	无
//
//	返回参数：	无
//
//	说明：		
//==========================================================
void USART2_IRQHandler(void)
{

	if(USART_GetITStatus(USART2, USART_IT_RXNE) != RESET) //接收中断
	{
		if(esp8266_cnt >= sizeof(esp8266_buf))	esp8266_cnt = 0; //防止串口被刷爆
		esp8266_buf[esp8266_cnt++] = USART2->DR;
				
		USART_ClearFlag(USART2, USART_FLAG_RXNE);
	}

}
