#ifndef __SDCARD_PROCESS_H
#define __SDCARD_PROCESS_H																			   
#include "stm32f4xx.h" 													   


#define FILE1_NAME	"油污.txt"
#define FILE2_NAME	"锈蚀.txt"
#define FILE3_NAME	"氧化层.txt"
#define FILE4_NAME	"油漆.txt"
#define FILE5_NAME	"木材去油漆.txt"
#define FILE6_NAME	"镀层剥除.txt"
#define FILE7_NAME	"备选1.txt"
#define FILE8_NAME	"备选2.txt"
#define FILE9_NAME	"备选3.txt"

#define CHECK_FILE_NAME "check.txt"

#define CHECK_WORD 1234

extern u8 Sdcard_File_Check(void);
extern void Sdcard_File_Read_Switch(void);
#endif 

