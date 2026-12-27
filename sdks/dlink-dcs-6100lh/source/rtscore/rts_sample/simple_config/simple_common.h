#include <stdio.h>
#include <unistd.h>
#include <net/ethernet.h>
#include <errno.h>
#include <arpa/inet.h>
#include <linux/if.h>

/********************		Customize Part	*******************/
#define PROGRAM_VERSION			"v3.2.0"
#define WIFI_MODULE_NAME		"8188eu.ko"
#define USR_MODULE_PATH			"/usr/lib/modules/4.9.51/extra/8188eu.ko"
#define PROC_MODULE_PATH		"rtl8188eu"
#define TIME_CHSWITCH			200000			/* 0.2 seconds of staying in each channel */
#define TIME_CHECK_IP			30			/* seconds of waiting ip address obtained */





// Bandwidth Offset
#define HAL_PRIME_CHNL_OFFSET_DONT_CARE	0
#define HAL_PRIME_CHNL_OFFSET_LOWER	1
#define HAL_PRIME_CHNL_OFFSET_UPPER	2


#define DEFAULT_IF				"wlan0"
#define DEFAULT_WPAFILE_PATH		"/var/nm/wpa_supplicant.conf"
#define DEFAULT_DEVICE_NAME		"RS_IPCAM"
#define DEFAULT_PIN				"57289961"

#define	PATTERN_WEP		"[WEP]"
#define	PATTERN_WPA		"[WPA]"
#define	PATTERN_WPA2	"[WPA2]"
#define	PATTERN_WPS		"[WPS]"
#define	PATTERN_IBSS	"[IBSS]"
#define	PATTERN_ESS		"[ESS]"
#define	PATTERN_P2P		"[P2P]"
#define FLAG_WPA		0x0001
#define FLAG_WPA2		0x0002
#define FLAG_WEP		0x0004
#define FLAG_WPS		0x0008
#define FLAG_IBSS		0x0010
#define FLAG_ESS		0x0020
#define FLAG_P2P		0x0040

