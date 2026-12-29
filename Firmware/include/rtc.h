/******************************************************************************
*
*
*
*
*
******************************************************************************/
#ifndef RTC_LIB_H
#define RTC_LIB_H


#include "stm32g0xx.h"
#include <stdint.h>
#include <stdbool.h>


/*** Types and Structs *******************************************************/
typedef enum {
	RTC_WEEKDAY_FORBIDDEN    = 0b000,
	RTC_WEEKDAY_MONDAY       = 0b001,
	RTC_WEEKDAY_TUESDAY      = 0b010,
	RTC_WEEKDAY_WEDNESDAY    = 0b011,
	RTC_WEEKDAY_THURSDAY     = 0b100,
	RTC_WEEKDAY_FRIDAY       = 0b101,
	RTC_WEEKDAY_SATURDAY     = 0b110,
	RTC_WEEKDAY_SUNDAY       = 0b111,
} rtc_weekday_t;


typedef enum {
	RTC_ALARM_A,
	RTC_ALARM_B
} rtc_alarm_select_t;


typedef struct {
	uint8_t            year;        // 0 - 99
	uint8_t            month;       // 1 - 12
	uint8_t            day;         // 1 - 31
	rtc_weekday_t      weekday;     // MONDAY - SUNDAY

	bool               is_24hr;     // true = 24hr  false = 12hr
	bool               is_pm;       // true = pm    false = am
	uint8_t            hour;        // 0 - 23
	uint8_t            min;         // 0 - 59
	uint8_t            sec;         // 0 - 59
} rtc_timedate_t;


typedef struct {
	bool               weekday;     // Alarm On: true = Weekday  false = Date
	bool               mask_date;   // Masks the Date from the alarm time
	bool               mask_hour;   // Masks the Hours from the alarm time
	bool               mask_min;    // Masks the Minutes from the alarm time
	bool               mask_sec;    // Masks the Seconds from the alarm time
} rtc_alarm_config_t;


/*** Function Declarations ***************************************************/
/// @brief Enables LSCO on the internally mapped pin     NOTE: PA2 on the G030
/// using LSE as source
/// @param None
/// @return None
void rtc_enable_lcso(void);


/// @brief Disables LCSO on the internally mapped pin    NOTE: PA2 on the G030
/// @param None
/// @return None
void rtc_disable_lcso(void);


/// @brief Sets the RTC Calibration register based on the given Milli-ppm
/// offset measured as needed
/// @param None
/// @return None
void rtc_set_calibration(const int32_t ppm_milli);


/// @brief Sets the RTCs Time and Date from the given timedate struct
/// @param timedate, Pointer to Time and Date values to set
/// @return None
void rtc_set_timedate(const rtc_timedate_t *timedate);


/// @brief Reads the RTCs Time and Date into the given timedate struct
/// @param timedate, pointer to Time and Date struct to fill
/// @return None
void rtc_read_timedate(rtc_timedate_t *timedate);


/// @brief Sets the Time, Date, and confgifuration of the given alarm
/// @param alarm, Selected alarm to configure
/// @param timedate, the Time and Date settings to use
/// @param conf, configuration of the given alarm (including which alarm)
/// @return None
void rtc_set_alarm(const rtc_alarm_select_t alarm, const rtc_timedate_t *timedate, const rtc_alarm_config_t *conf);


/// @brief Reads the RTC Alarms Time and Date into the given timedate struct
/// @param alarm, Selected alarm to configure
/// @param timedate, pointer to Time and Date struct to fill
/// @return None
void rtc_read_alarm(const rtc_alarm_select_t alarm, rtc_timedate_t *timedate);


/// @brief Enables or Disables the given RTC Alarm
/// @param alarm, Selected Alarm to control
/// @param en, Enable = true   Disable = false
/// @return None
void rtc_enable_alarm(const rtc_alarm_select_t alarm, const bool en);


/// @brief Sets the RTC Wakeup Timer to the given number of seconds
/// @param seconds, Number of seconds to Wakup After
/// @return None
void rtc_set_wakeup_timer(const uint16_t seconds);


/// @brief Enables or Disables the RTC Wakeup Timer
/// @param en, Enable = true   Disable = false
/// @return None
void rtc_enable_wakeup_timer(const bool en);


#endif
