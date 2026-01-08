#ifndef __GALVANOMETER_H__
#define __GALVANOMETER_H__	
#include "sys.h"

#define PI	3.1415926

#define XY2_100_RCC_CLK		RCC_AHB1Periph_GPIOB
#define XY2_100_PORT 		GPIOB
#define XY2_100_GPIO_CLK	GPIO_Pin_3
#define XY2_100_GPIO_SYN	GPIO_Pin_4
#define XY2_100_GPIO_CHX	GPIO_Pin_5
#define XY2_100_GPIO_CHY	GPIO_Pin_6

#define GAL_CLK PBout(3)	// CLK
#define GAL_SYN PBout(4)	// SYN	
#define GAL_CHX PBout(5)	// CHX
#define GAL_CHY PBout(6)	// CHY	


#define XY_DATA_DIG_MAX					65535	// 数字量最大值
#define X_CTRL_INIT						0x40
#define Y_CTRL_INIT						0x40
#define X_DATA_CENTER					32768
#define Y_DATA_CENTER					32768

#define FIELD_FOCAL						256		// 场镜焦距，单位：mm
#define GALVA_ANGLE_MIN					-15		// 振镜最小角度
#define GALVA_ANGLE_MAX					15		// 振镜最大角度

/******************************************激光器初始化值******************************************/
#define FILL_LINE_INDEX					1		// 线形填充索引
#define FILL_RECTANGEL_INDEX			2		// 矩形填充索引
#define FILL_CIRCLE_INDEX				3		// 圆形填充索引
#define FILL_ELLIPSE_INDEX				4		// 椭圆形填充索引
#define FILL_EIGHT_INDEX				5		// 8字形填充索引

// 暂时未实现
//#define FILL_HELIX_INDEX				6		// 螺旋线形填充索引
//#define FILL_SPIRAL_CIRCLE_INDEX		7		// 螺旋圆形填充索引
//#define FILL_PARA_INTERSECTION_INDEX	8		// 平行交叉形填充索引

//#define TRACK_RECTANGEL_INDEX			1		// 矩形轨迹索引
//		
//#define CIRCLE_RADIUS					10		// 圆形填充半径，单位：1丝（0.01mm）
//		
//#define ELLIPSE_MAJOR_AXIS				10		// 椭圆填充长轴
//#define ELLIPSE_MINOR_AXIS				5		// 椭圆填充短轴
//		
//#define RECTANGLE_WIDTH					10		// 矩形填充宽度
//#define RECTANGLE_HEIGHT				10		// 矩形填充高度
//		

#define TRACK_REC_WIDTH					5000	// 矩形轨迹宽度
#define TRACK_REC_HEIGHT				5000	// 矩形轨迹高度
		
#define FILL_GAP						50		// 填充间隔：默认0.1mm
		
#define FILL_POINTS_TOTAL				180		// 一个填充循环点数，点数越多形状越精细，速度也会更慢
#define LEN_TO_DIG_FAC					3.12	// 实际长度到角度的转换系数（需要根据激光器实际测量）

#define FILL_X_CENTER					0		// 形状中心点坐标
#define FILL_Y_CENTER					0

// xy2-100协议相关数据结构体
typedef struct XY2_100_DATA
{
	u8  x_ctrl;					// X轴控制字节
	u8  y_ctrl;					// Y轴控制字节
		
	u16 x_data;					// X轴数据字节
	u16 y_data;					// Y轴数据字节
		
	u16 point_cur;				// 填充形状当前点
	u16 point_total;			// 填充形状总点数
	
	double length_to_dig_fac;	// 长度到数字量的转换因子
} XY2_100_OutputTypeDef;

// 填充和轨迹相关参数结构体
typedef struct FILL_AND_TRACK
{
	u8 fill_shape;
//	u8 track_shape;
	
	int fill_x_center;
	int fill_y_center;
	
	// 填充参数
//	u16 circle_radius;
//	
//	u16 ellipse_major_axis;
//	u16 ellipse_minor_axis;
//	
//	u16 rectangle_width;
//	u16 rectangle_height;
	
	// 轨迹参数
//	u16 fill_gap;
	
	u16 rec_track_width;
	u16 rec_track_height;
	
	u16 x_track_count;
	u16 y_track_count;
	
	
}Fill_And_TrackTypeDef;

extern XY2_100_OutputTypeDef XY2_100_OutputStructure;
extern Fill_And_TrackTypeDef Fill_And_TrackStructure;


extern void Galva_GPIO_Init(void);
extern void Galva_Param_Init(void);
extern void Galva_Param_Reset(void);

void Send_xy2_Frame(u16 x, u16 y, u8 ctl_x, u8 ctl_y);

extern u8 Line_Fill(int x_center, int y_center, u16 len);
extern u8 Rectangle_Fill(int x_center, int y_center, u16 width, u16 height);
extern u8 Circle_Fill(int x_center, int y_center, u16 radius);
extern u8 Ellipse_Fill(int x_center, int y_center, u16 major_axis, u16 minor_axis);
extern u8 Eight_Fill(int x_center, int y_center, u16 major_axis, u16 minor_axis);

extern u8 Rectangle_Track(u16 width, u16 height, u16 fill_gap, u8 fill_shape);
extern u8 Line_Track(u16 len, u16 fill_gap, u8 fill_shape);

#endif
