#include "galvanometer.h"
#include "math.h"


XY2_100_OutputTypeDef XY2_100_OutputStructure;
Fill_And_TrackTypeDef Fill_And_TrackStructure;

/*********************************************************
函数功能：振镜相关引脚初始化和参数初始化
入口参数：无
函数返回：无
备    注：无
*********************************************************/
void Galva_GPIO_Init(void)
{    	 
	GPIO_InitTypeDef  GPIO_InitStructure;

	RCC_AHB1PeriphClockCmd(XY2_100_RCC_CLK, ENABLE);		//使能GPIOB时钟
	
	//GPIOB3、B4、B5、B6初始化设置（CLK、SYN、CHX、CHY）
	GPIO_InitStructure.GPIO_Pin 	= XY2_100_GPIO_CLK | XY2_100_GPIO_SYN | XY2_100_GPIO_CHX | XY2_100_GPIO_CHY;
	GPIO_InitStructure.GPIO_Mode 	= GPIO_Mode_OUT;		// 普通输出模式
	GPIO_InitStructure.GPIO_OType 	= GPIO_OType_PP;		// 推挽输出
	GPIO_InitStructure.GPIO_Speed 	= GPIO_Speed_100MHz;	// 100MHz
	GPIO_InitStructure.GPIO_PuPd 	= GPIO_PuPd_UP;			// 上拉
	GPIO_Init(XY2_100_PORT, &GPIO_InitStructure);					// 初始化

	GPIO_SetBits(XY2_100_PORT, XY2_100_GPIO_CLK | XY2_100_GPIO_SYN | XY2_100_GPIO_CHX | XY2_100_GPIO_CHY);		// 复位拉高
}

/*********************************************************
函数功能：振镜相关参数初始化
入口参数：无
函数返回：无
备    注：无
*********************************************************/
void Galva_Param_Init(void)
{
	// xy2-100协议结构体初始化
	XY2_100_OutputStructure.x_ctrl = X_CTRL_INIT;
	XY2_100_OutputStructure.y_ctrl = Y_CTRL_INIT;
	XY2_100_OutputStructure.x_data = X_DATA_CENTER;
	XY2_100_OutputStructure.y_data = Y_DATA_CENTER;
	
	XY2_100_OutputStructure.point_cur = 0;
	XY2_100_OutputStructure.point_total = FILL_POINTS_TOTAL;
	XY2_100_OutputStructure.length_to_dig_fac = LEN_TO_DIG_FAC;
	
	// 填充和轨迹结构体初始化
	Fill_And_TrackStructure.fill_shape = FILL_EIGHT_INDEX;
//	Fill_And_TrackStructure.track_shape = TRACK_RECTANGEL_INDEX;
	
	Fill_And_TrackStructure.fill_x_center = FILL_X_CENTER;
	Fill_And_TrackStructure.fill_y_center = FILL_Y_CENTER;
	
//	Fill_And_TrackStructure.circle_radius = CIRCLE_RADIUS;
//	
//	Fill_And_TrackStructure.ellipse_major_axis = ELLIPSE_MAJOR_AXIS;
//	Fill_And_TrackStructure.ellipse_minor_axis = ELLIPSE_MINOR_AXIS;
//	
//	Fill_And_TrackStructure.rectangle_width = RECTANGLE_WIDTH;
//	Fill_And_TrackStructure.rectangle_height = RECTANGLE_HEIGHT;
	
//	Fill_And_TrackStructure.fill_gap = FILL_GAP;
	
	Fill_And_TrackStructure.rec_track_width = TRACK_REC_WIDTH;
	Fill_And_TrackStructure.rec_track_height = TRACK_REC_HEIGHT;
	
	Fill_And_TrackStructure.x_track_count = 0;
	Fill_And_TrackStructure.y_track_count = 0;
}

/*********************************************************
函数功能：振镜相关参数复位
入口参数：无
函数返回：无
备    注：无
*********************************************************/
void Galva_Param_Reset(void)
{
	XY2_100_OutputStructure.point_cur = 0;
	
	Fill_And_TrackStructure.x_track_count = 0;
	Fill_And_TrackStructure.y_track_count = 0;
}

/*********************************************************
函数功能：根据数据，封装xy2-100帧
入口参数：data-需要封装的数据
		  control_bits-控制位
函数返回：frame-凭借封装好的数据【20位有效：控制位（3位）+数据位（16位）+奇偶校验位（1位）】
备    注：内部调用，不引出接口
*********************************************************/
static u32 generate_frame(u16 data, u8 control_bits) 
{
    u32 frame = 0;

    // 拼接控制位和数据位
    frame |= ((control_bits & 0x07) << 17); // 控制位
    frame |= ((data & 0xFFFF) << 1);        // 数据位

    // 计算奇偶校验
    u8 parity = 0;
    u32 temp = frame;
    while (temp) {
        parity ^= temp & 1;
        temp >>= 1;
    }

    frame |= parity; // 添加奇偶校验
    return frame;
}

/*********************************************************
函数功能：xy2-100协议发送
入口参数：x-X振镜角度数字量；（0~65535）
		  y-Y振镜角度数字量；
函数返回：无
备    注：无
*********************************************************/
void Send_xy2_Frame(u16 x, u16 y, u8 ctl_x, u8 ctl_y) 
{
    u32 x_frame = generate_frame(x, ctl_x); // X轴数据帧
    u32 y_frame = generate_frame(y, ctl_y); // Y轴数据帧

    // 传输20个时钟周期
    for (int bit = 19; bit >= 0; --bit) 
	{
        // 输出SYNC信号（第一个位时拉高）
        if (bit == 19) 
		{
            GPIO_SetBits(XY2_100_PORT, XY2_100_GPIO_SYN);
        } 
		else if (bit == 0) 
		{
            GPIO_ResetBits(XY2_100_PORT, XY2_100_GPIO_SYN);
        }

        // 输出X和Y数据位
        GPIO_WriteBit(XY2_100_PORT, XY2_100_GPIO_CHX, (BitAction)((x_frame >> bit) & 0x01));
        GPIO_WriteBit(XY2_100_PORT, XY2_100_GPIO_CHY, (BitAction)((y_frame >> bit) & 0x01));

        // 时钟信号
        GPIO_SetBits(XY2_100_PORT, XY2_100_GPIO_CLK);  	// 上升沿
		
		__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();
		__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();
		__NOP();__NOP();__NOP();__NOP();
		
        GPIO_ResetBits(XY2_100_PORT, XY2_100_GPIO_CLK); // 下降沿
		
		__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();
		__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();

    }
	
	// 数据复位
//	GPIO_WriteBit(XY2_100_PORT, XY2_100_GPIO_CHX, Bit_RESET);
//	GPIO_WriteBit(XY2_100_PORT, XY2_100_GPIO_CHY, Bit_RESET);
}

/***********************************************************************填充方式***********************************************************************/
/**********注：所有入口参数的单位都为1丝（0.01mm）**********/
/*********************************************************
函数功能：线形填充
入口参数：len：线形长度
		  fill_gap：填充间隔
函数返回：0-循环未结束
		  1-循环结束
备    注：直接作为清洗系统的线形非填充轨迹
*********************************************************/
u8 Line_Fill(int x_center, int y_center, u16 len)
{
	u8 res = 0;
	
	double step = len / XY2_100_OutputStructure.point_total;
	
	// 计算实际坐标位置
	double x_coord = x_center + -0.5 * len + step * XY2_100_OutputStructure.point_cur;
	double y_coord = y_center;
	
	// 计算最后的数据
	XY2_100_OutputStructure.x_data = (u16)(X_DATA_CENTER + XY2_100_OutputStructure.length_to_dig_fac * x_coord);
	XY2_100_OutputStructure.y_data = (u16)(Y_DATA_CENTER + XY2_100_OutputStructure.length_to_dig_fac * y_coord);
	
	// 更新点索引
	XY2_100_OutputStructure.point_cur++;
	if(XY2_100_OutputStructure.point_cur >= XY2_100_OutputStructure.point_total)
	{
		XY2_100_OutputStructure.point_cur = 0;
		res = 1;
	}
	
	return res;
	
}

/*********************************************************
函数功能：矩形填充
入口参数：x_center：矩形中心x坐标
		  y_center：矩形中心y坐标
		  width：矩形长
		  height：矩形宽
函数返回：0-循环未结束
		  1-循环结束
备    注：对于矩形尽量保证总点数是4的倍数
		  也可以直接作为清洗系统的矩形非填充轨迹
*********************************************************/
u8 Rectangle_Fill(int x_center, int y_center, u16 width, u16 height)
{
	u8 res = 0;
	
	double step = 2 * PI / XY2_100_OutputStructure.point_total;
		
	double theta = XY2_100_OutputStructure.point_cur * step;	// 计算角度θ
	
	// 计算矩形的左上角和右下角坐标
    int left = x_center - width / 2;
    int right = x_center + width / 2;
    int top = y_center + height / 2;
    int bottom = y_center - height / 2;
	
	// 计算每条边的基本点数和多余的点
    int basePointsPerEdge = (XY2_100_OutputStructure.point_total) / 4;    // 每条边的最小点数
    int extraPoints = (XY2_100_OutputStructure.point_total) % 4;          // 余数，分配给部分边
	
	// 为了保证总点数为points，确保多余的点分配到每条边
    int pointsTop = basePointsPerEdge + (extraPoints > 0 ? 1 : 0);    	// 上边点数
    int pointsRight = basePointsPerEdge + (extraPoints > 1 ? 1 : 0);    // 右边点数
    int pointsBottom = basePointsPerEdge + (extraPoints > 2 ? 1 : 0); 	// 下边点数
    int pointsLeft = basePointsPerEdge;   								// 左边点数

	// 计算步进
    double stepTopBottom = (double)width / (pointsTop);  			// 水平方向的步进
    double stepLeftRight = (double)height / (pointsLeft); 			// 垂直方向的步进
	
	double x_coord = 0.0;
	double y_coord = 0.0;
	// 绘制左边
	if(XY2_100_OutputStructure.point_cur < pointsTop)
	{
		x_coord = left + XY2_100_OutputStructure.point_cur * stepTopBottom;
		y_coord = top;
	}
	else if(XY2_100_OutputStructure.point_cur < (pointsTop + pointsRight))
	{
		x_coord = right;
		y_coord = top - (XY2_100_OutputStructure.point_cur - pointsTop) * stepLeftRight;
	}
	else if(XY2_100_OutputStructure.point_cur < (pointsTop + pointsRight + pointsBottom))
	{
		
		x_coord = right - (XY2_100_OutputStructure.point_cur - pointsTop - pointsRight) * stepTopBottom;
		y_coord = bottom;
	}
	else
	{
		x_coord = left;
		y_coord = bottom + (XY2_100_OutputStructure.point_cur - pointsTop - pointsRight - pointsBottom) * stepLeftRight;
	}
	
	// 计算最后的数据
	XY2_100_OutputStructure.x_data = (u16)(X_DATA_CENTER + XY2_100_OutputStructure.length_to_dig_fac * x_coord);
	XY2_100_OutputStructure.y_data = (u16)(Y_DATA_CENTER + XY2_100_OutputStructure.length_to_dig_fac * y_coord);
	
	// 更新点索引
	XY2_100_OutputStructure.point_cur++;
	if(XY2_100_OutputStructure.point_cur >= XY2_100_OutputStructure.point_total)
	{
		XY2_100_OutputStructure.point_cur = 0;
		res = 1;
	}
	
	return res;
}

/*********************************************************
函数功能：圆形填充（通过极坐标）
入口参数：x_center：圆心x坐标
		  y_center：圆心y坐标
		  diameter：圆形直径
函数返回：0-循环未结束
		  1-循环结束
备    注：也可以直接作为清洗系统的圆形非填充轨迹
*********************************************************/
u8 Circle_Fill(int x_center, int y_center, u16 diameter)
{
	u8 res = 0;
	
	double step = 2 * PI / XY2_100_OutputStructure.point_total;
		
	double theta = XY2_100_OutputStructure.point_cur * step;	// 计算角度θ
	
	// 计算实际坐标位置
	double x_coord = x_center + diameter / 2.0 * cos(theta);
	double y_coord = y_center + diameter / 2.0 * sin(theta);
	
	// 计算最后的数据
	XY2_100_OutputStructure.x_data = (u16)(X_DATA_CENTER + XY2_100_OutputStructure.length_to_dig_fac * x_coord);
	XY2_100_OutputStructure.y_data = (u16)(Y_DATA_CENTER + XY2_100_OutputStructure.length_to_dig_fac * y_coord);
	
	// 更新点索引
	XY2_100_OutputStructure.point_cur++;
	if(XY2_100_OutputStructure.point_cur >= XY2_100_OutputStructure.point_total)
	{
		XY2_100_OutputStructure.point_cur = 0;
		res = 1;
	}
	
	return res;
}

/*********************************************************
函数功能：椭圆形填充
入口参数：x_center：椭圆形中心x坐标
		  y_center：椭圆形中心y坐标
		  major_axis：椭圆形长轴
		  minor_axis：椭圆形短轴
函数返回：0-循环未结束
		  1-循环结束
备    注：也可以直接作为清洗系统的椭圆形非填充轨迹
*********************************************************/
u8 Ellipse_Fill(int x_center, int y_center, u16 major_axis, u16 minor_axis)
{
	u8 res = 0;
	
	double step = 2 * PI / XY2_100_OutputStructure.point_total;
		
	double theta = XY2_100_OutputStructure.point_cur * step;	// 计算角度θ
	
	// 计算实际坐标位置
	double x_coord = x_center + major_axis / 2.0 * cos(theta);
	double y_coord = y_center + minor_axis/ 2.0 * sin(theta);
	
	// 计算最后的数据
	XY2_100_OutputStructure.x_data = (u16)(X_DATA_CENTER + XY2_100_OutputStructure.length_to_dig_fac * x_coord);
	XY2_100_OutputStructure.y_data = (u16)(Y_DATA_CENTER + XY2_100_OutputStructure.length_to_dig_fac * y_coord);
	
	// 更新点索引
	XY2_100_OutputStructure.point_cur++;
	if(XY2_100_OutputStructure.point_cur >= XY2_100_OutputStructure.point_total)
	{
		XY2_100_OutputStructure.point_cur = 0;
		res = 1;
	}
	
	return res;
}

/*********************************************************
函数功能：8字形填充
入口参数：x_center：8字形中心x坐标
		  y_center：8字形中心y坐标
		  major_axis：8字形宽
		  minor_axis：8字形高
函数返回：0-循环未结束
		  1-循环结束
备    注：也可以直接作为清洗系统的椭圆形非填充轨迹
*********************************************************/
u8 Eight_Fill(int x_center, int y_center, u16 major_axis, u16 minor_axis)
{
    u8 res = 0;

    // 将总点数分为四部分
    int quarter_points = XY2_100_OutputStructure.point_total / 4;

    // 每点步进角
    double step = PI / quarter_points;
    double theta = (XY2_100_OutputStructure.point_cur % quarter_points) * step; // 当前角度

    // 计算当前点属于哪个部分
    double x_coord, y_coord;
	major_axis = major_axis / 2.0;
	minor_axis = minor_axis;
	
    if (XY2_100_OutputStructure.point_cur < quarter_points) {
        // 左椭圆上半部分（顺时针）
		theta = theta + PI;
        x_coord = x_center - major_axis / 2.0 + major_axis / 2.0 * cos(theta);
        y_coord = y_center - minor_axis / 2.0 * sin(PI - theta);
    } else if (XY2_100_OutputStructure.point_cur < 2 * quarter_points) {
        // 右椭圆下半部分（逆时针）
        theta = theta + PI; // 调整角度范围
        x_coord = x_center + major_axis / 2.0 + major_axis / 2.0 * cos(theta);
        y_coord = y_center + minor_axis / 2.0 * sin(theta);
    } else if (XY2_100_OutputStructure.point_cur < 3 * quarter_points) {
        // 右椭圆上半部分（逆时针）
        theta = 2 * PI - theta; // 调整角度范围
        x_coord = x_center + major_axis / 2.0 + major_axis / 2.0 * cos(theta);
        y_coord = y_center - minor_axis / 2.0 * sin(theta);
    } else {
        // 左椭圆下半部分（顺时针）
        theta = 2 * PI - theta; // 调整角度范围
        x_coord = x_center - major_axis / 2.0 + major_axis / 2.0 * cos(theta);
        y_coord = y_center + minor_axis / 2.0 * sin(theta);
    }

    // 转换到数字系统数据格式
    XY2_100_OutputStructure.x_data = (u16)(X_DATA_CENTER + XY2_100_OutputStructure.length_to_dig_fac * x_coord);
    XY2_100_OutputStructure.y_data = (u16)(Y_DATA_CENTER + XY2_100_OutputStructure.length_to_dig_fac * y_coord);

    // 更新点索引
    XY2_100_OutputStructure.point_cur++;
    if (XY2_100_OutputStructure.point_cur >= XY2_100_OutputStructure.point_total) {
        XY2_100_OutputStructure.point_cur = 0;
        res = 1; // 绘制完成
    }

    return res;
}

/***********************************************************************轨迹类型***********************************************************************/
/*********************************************************
函数功能：矩形轨迹
入口参数：width：矩形轨迹长度
		  height：矩形轨迹宽度
		  fill_gap：填充间隔
		  fill_shape：填充形状
函数返回：0-一次轨迹未结束
		  1-一次轨迹已结束
备    注：走线轨迹，主要控制填充形状的中心点
*********************************************************/
//u8 Rectangle_Track(u16 width, u16 height, u16 fill_gap, u8 fill_shape)
//{
//	u8 fill_res = 0;
//	u8 res = 0;
//	u16 x_point_total = width / fill_gap + 1;	// x方向点数
//	u16 y_point_total = height / fill_gap + 1;	// y方向点数
//	
//	// 计算矩形的左上角和右下角坐标
//    int left = - width / 2;
//    int top = height / 2;
//	
//	Fill_And_TrackStructure.fill_x_center = left + fill_gap * Fill_And_TrackStructure.x_track_count;
//	Fill_And_TrackStructure.fill_y_center = top - fill_gap * Fill_And_TrackStructure.y_track_count;
//	
//	// 填充形状选择
//	switch(fill_shape)
//	{
//		case FILL_RECTANGEL_INDEX:
//			fill_res = Rectangle_Fill(Fill_And_TrackStructure.fill_x_center, Fill_And_TrackStructure.fill_y_center,
//									  Fill_And_TrackStructure.rectangle_width, Fill_And_TrackStructure.rectangle_height);
//			break;
//		case FILL_CIRCLE_INDEX:
//			fill_res = Circle_Fill(Fill_And_TrackStructure.fill_x_center, Fill_And_TrackStructure.fill_y_center,
//								   Fill_And_TrackStructure.circle_radius);
//			break;
//		case FILL_ELLIPSE_INDEX:
//			fill_res = Ellipse_Fill(Fill_And_TrackStructure.fill_x_center, Fill_And_TrackStructure.fill_y_center,
//									Fill_And_TrackStructure.ellipse_major_axis, Fill_And_TrackStructure.ellipse_minor_axis);
//			break;
//		default:
//			break;
//	}
//	
//	if(fill_res == 1)	// 一个填充循环已结束
//	{
//		Fill_And_TrackStructure.x_track_count++;
//		if(Fill_And_TrackStructure.x_track_count == x_point_total)	// 一行填充已结束
//		{
//			Fill_And_TrackStructure.x_track_count = 0;
//			Fill_And_TrackStructure.y_track_count++;
//			if(Fill_And_TrackStructure.y_track_count == y_point_total)	// 所有填充已结束
//			{
//				Fill_And_TrackStructure.y_track_count = 0;
//				res = 1;
//			}
//		}
//	}
//	
//	return res;
//}

/*********************************************************
函数功能：线形轨迹
入口参数：len：线形轨迹长度
		  fill_gap：填充间隔
		  fill_shape：填充形状
函数返回：0-一次轨迹未结束
		  1-一次轨迹已结束
备    注：走线轨迹，主要控制填充形状的中心点
*********************************************************/
//u8 Line_Track(u16 len, u16 fill_gap, u8 fill_shape)
//{
//	u8 fill_res = 0;
//	u8 res = 0;
//	u16 x_point_total = len / fill_gap + 1;	// x方向点数
//	
//	// 计算矩形的左上角和右下角坐标
//    int left = - len / 2;
//	
//	Fill_And_TrackStructure.fill_x_center = left + fill_gap * Fill_And_TrackStructure.x_track_count;
//	Fill_And_TrackStructure.fill_y_center = 0;
//	
//	// 填充形状选择
//	switch(fill_shape)
//	{
//		case FILL_RECTANGEL_INDEX:
//			fill_res = Rectangle_Fill(Fill_And_TrackStructure.fill_x_center, Fill_And_TrackStructure.fill_y_center,
//									  Fill_And_TrackStructure.rectangle_width, Fill_And_TrackStructure.rectangle_height);
//			break;
//		case FILL_CIRCLE_INDEX:
//			fill_res = Circle_Fill(Fill_And_TrackStructure.fill_x_center, Fill_And_TrackStructure.fill_y_center,
//								   Fill_And_TrackStructure.circle_radius);
//			break;
//		case FILL_ELLIPSE_INDEX:
//			fill_res = Ellipse_Fill(Fill_And_TrackStructure.fill_x_center, Fill_And_TrackStructure.fill_y_center,
//									Fill_And_TrackStructure.ellipse_major_axis, Fill_And_TrackStructure.ellipse_minor_axis);
//			break;
//		default:
//			break;
//	}
//	
//	if(fill_res == 1)	// 一个填充循环已结束
//	{
//		Fill_And_TrackStructure.x_track_count++;
//		if(Fill_And_TrackStructure.x_track_count == x_point_total)	// 一行填充已结束
//		{
//			Fill_And_TrackStructure.x_track_count = 0;
//			res = 1;
//		}
//	}
//	
//	return res;
//}
