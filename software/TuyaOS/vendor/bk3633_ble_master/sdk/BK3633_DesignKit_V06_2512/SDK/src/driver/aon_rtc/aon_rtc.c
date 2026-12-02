/**
****************************************************************************************
* @addtogroup RTC
* @ingroup beken corp
* @brief RTC
* @author Alen
*
* This is the driver block for RTC
* @{
****************************************************************************************
*/


#include <stdint.h>        // standard integer definition
#include <string.h>        // string manipulation
#include <stddef.h>        // standard definition
#include "aon_rtc.h"
#include "user_config.h"
#include "BK3633_RegList.h"
#include "uart2.h"


#if 0//(AON_RTC_DRIVER)

uint32_t rtc_cnt = 0;
 
void aon_rtc_init(void)
{
    setf_rtc_aon_Reg0x0_rtc_clk_en ;  //enable rtc clk
#ifdef __HID_TSET__
    addrtc_aon_Reg0x1 = AON_RTC_8MS;//AON_RTC_1000MS;//AON_RTC_UP_VALUE;// set up_val
    addrtc_aon_Reg0x2 = AON_RTC_8MS;//AON_RTC_1000MS;//set  tick_val
#else
    addrtc_aon_Reg0x1 = 60*AON_RTC_1000MS;     // set up_val
    addrtc_aon_Reg0x2 = 60*AON_RTC_1000MS;     // set tick_val
    
#endif
    setf_rtc_aon_Reg0x0_rtc_aon_int;        // clear aon int
    setf_rtc_aon_Reg0x0_rtc_tick_int;       // clear tick int
    setf_rtc_aon_Reg0x0_rtc_tick_int_en;    // rtc tick_int_enable
    setf_rtc_aon_Reg0x0_rtc_aon_int_en;     // rtc aon_int_enable

    setf_SYS_Reg0x10_int_aon_rtc_en;        // rtc int enable
}

void aon_rtc_isr(void)
{   
    setf_rtc_aon_Reg0x0_rtc_tick_int;
    
    rtc_cnt += 60;
    //uart_printf("rtc_cnt=%d\r\n", rtc_cnt);
}

#endif



