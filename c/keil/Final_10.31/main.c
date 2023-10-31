#include <reg51.h>
#include "I2C.h"						//软件模拟的 I2C 接口函数原型的定义

//主板上数码管显示电路
#define LED_seg	P0					//8位数码管的段码和位码驱动通过P0端口锁存 
#define LED_dig	P0

//定义驱动引脚
sbit Echo = P3^2;	//Echo
sbit Trig = P3^3;	//Trig

sbit LED_seg_control = P2^6;	   	//数码管段选信号(74HC573的LE_)，高电平允许输出跟随输入变化，低电平锁存有效
sbit LED_dig_control = P2^7;	   	//数码管位选信号(74HC573的LE_)，高电平允许输出跟随输入变化，低电平锁存有效

sbit PWM_IN1 = P1^4; 	// 高电平1：左电机后退（反转）
sbit PWM_IN2 = P1^5; 	// 高电平1：左电机前进（正转）

sbit PWM_IN3 = P1^6; 	// 高电平1：右电机前进（正转）	
sbit PWM_IN4 = P1^7; 	// 高电平1：右电机后退（反转）

sbit PWM_EN1 = P1^2; 	// 高电平1：使能左电机 
sbit PWM_EN2 = P1^3; 	// 高电平1：使能右电机

sbit KEY1 = P3^4;		//定义按键K1，定位距离'+'按键（控制定位距离增加，不大于15cm），对应核心板上K1
sbit KEY2 = P3^5;		//定义按键K2，定位距离'-'按键（控制定位距离减少，不少于10cm），对应核心板上K2

bit Counter_overflag = 0;		//T0定时器溢出标志
bit Echo_Over = 0; 					//超声波测距完成标志，无论收到回波或没有收到，总要置位一次

sbit LED1 = P1^0;		//LED
sbit BUZZER = P2^3;	//有源蜂鸣器驱动端口，低电平输出响

unsigned char cnt = 0;			//测量次数，每次加一
unsigned int Range = 0;
unsigned long Echo_time = 0;		//T0定时器合并数值

//定义PWM最大级数，也就是调节直流电机的速度等级
#define SPEED_MAX		20

//定义PWM级数，分为0～SPEED_MAX-1级
unsigned char Speed_L = 0;		//左电机正转调节（调节PWM的一个周期SPEED_MAX*1ms时间内，左电机正转时间：Speed_L*1ms）
unsigned char Speed_R = 0;		//右电机正转调节（调节PWM的一个周期SPEED_MAX*1ms时间内，右电机正转时间：Speed_R*1ms）
unsigned char Speed_L_R = 0;		//左电机反转调节（调节PWM的一个周期SPEED_MAX*1ms时间内，左电机反转时间：Speed_L_R*1ms）
unsigned char Speed_R_R = 0;		//右电机反转调节（调节PWM的一个周期SPEED_MAX*1ms时间内，右电机反转时间：Speed_R_R*1ms）

//定义显示缓冲区（由定时中断程序自动扫描）
unsigned char DispBuf[8];			//DispBuf[0]-DispBuf[7]对应8个数码管要显示的数据(内容)

code unsigned char Tab[] =			//共阴极数码管的段码（字形）表
	{//定义0123456789AbCdEF的数码管字型数据，其他显示字符需自行计算，如‘-’的字形数据为0x40
		0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F,0x77,0x7C,0x39,0x5E,0x79,0x71,
		//0			1		2		 3		4		 5		6		 7		8		 9		a		 b		c		 d		e		 f
		0x3F|0x80,0x06|0x80,0x5B|0x80,0x4F|0x80,0x66|0x80,0x6D|0x80,0x7D|0x80,0x07|0x80,0x7F|0x80,0x6F|0x80,0x77|0x80,0x7c|0x80,0x39|0x80,0x5e|0x80,0x79|0x80,0x71|0x80,
	  //  	0.    	  1.    	2.	      3.  	    4.    	  5.    	6.     	  7.    	8.    	  9.    	a.    	  b.    	c.    	  d.    	e.    	  f.    
		0x00,0xff,0x73,0x40,0x5c};
	  //blank  8.   P    -   o
		
unsigned int sec = 0;		//10ms计数
unsigned int stop = 125;
		
bit timer_start_flag = 0;	//定义标志位，控制定时中断跑表的功能是否工作
bit run_start_flag = 0;
bit run_stable_flag = 0;
bit warning_flag = 0;
bit shining_flag = 0;

#define  Addr8591_WR 0x90    //PCF8591地址(高4位固定为1001,低4位: A2 A1 A0 R/W_, 其中A2 A1 A0=000硬件上该3位地址线均已接地, R/W_=0:写; 1:读)
#define  Addr8591_RD 0x91
#define  Control8591 0x02		//PCF8591控制字节, b7,b3均固定为0, b6: analogue output enable(1 active), b5b4=00:单端, b2: 模拟输入通道自动增1(1 active), b1b0=10: 选择Channe2(SW1)
 
//函数原型的说明
void DispClear();
void DispInit();
void SysInit();
void  StartModule();
void Range_Display();
void Delay(unsigned int t);		
void Move(unsigned int length);
void Display(unsigned int dat1,unsigned int dat2);
unsigned int  Timer_Count();		
unsigned int  Timer_Filter();
unsigned char KeyScan();

void main()
{
	unsigned char buf[2],NADC;
	unsigned long light;
	unsigned char k;			//定义键值变量

	SysInit();
	I2C_Init();
	
	Speed_L = 0;		
	Speed_R = 0;
	Speed_L_R = 0;		
	Speed_R_R = 0;
	
	PWM_EN1 = 0; 
	PWM_EN2 = 0; 

	buf[0] = Control8591;				//8591控制字, 模拟输出无效(作ADC使用)
	buf[1] = 0x00;							//D/A转换的数字量
	I2C_Puts_NoSubAddr(Addr8591_WR, 1, 0x41);	//写控制字buf

	I2C_Gets_NoSubAddr(Addr8591_RD, 1, &NADC);//得到A/D转换结果的数字量(第一次启动A/D转换,其转换结果(0x80)丢弃不用)

	while(!run_start_flag)
	{
		I2C_Gets_NoSubAddr(Addr8591_RD, 1, &NADC);	//得到A/D转换结果的数字量, 同时启动一次新的A/D转换	
		light = NADC;
		
		buf[0] = Control8591 | 0x40;	//8591控制字, 模拟输出有效(作DAC使用)
		buf[1] = NADC;								//D/A转换的数字量 (将A/D转换结果直接作为D/A输出)
		I2C_Puts_NoSubAddr(Addr8591_WR, 1, 0x41);	//buf写控制字和DAC数字量
	
    Range = Timer_Filter();		//超声波高电平脉冲宽度计算函数
		Display(Range,stop);
		k = KeyScan();			//扫描按键

		if ( k != '\0')			//首次检测到按键按下
		{
			Delay(20);					//延时20ms，按键前沿消抖
			k = KeyScan();			//再次读取按键状态
			if ( k != '\0')			//确认按键按下后处理按键
			{
				while( KeyScan() != '\0');		//等待松开按键
				
				if ( k == '+') 
				{
					BUZZER = 0;
					LED1 = 0;
					if ( stop < 150 ) stop += 5;
					Delay(100);
					BUZZER = 1;
					LED1 = 1;
				}
				if ( k == '-')
				{
					BUZZER = 0;
					LED1 = 0;
					if ( stop > 100 ) stop -= 5;
					Delay(100);
					BUZZER = 1;
					LED1 = 1;
				}
			}
		}		
		if(light>200) 
		{
			run_start_flag = 1;
			timer_start_flag = 1;
			PWM_EN1 = 1; 
			PWM_EN2 = 1; 
		}
	}
	while(1)
	{
		I2C_Gets_NoSubAddr(Addr8591_RD, 1, &NADC);	//得到A/D转换结果的数字量, 同时启动一次新的A/D转换	
		light = NADC;
		
		buf[0] = Control8591 | 0x40;	//8591控制字, 模拟输出有效(作DAC使用)
		buf[1] = NADC;								//D/A转换的数字量 (将A/D转换结果直接作为D/A输出)
		I2C_Puts_NoSubAddr(Addr8591_WR, 1, 0x41);	//buf写控制字和DAC数字量
	
    Range = Timer_Filter();		//超声波高电平脉冲宽度计算函数
		if(Range < stop + 5)
			timer_start_flag = 0;
		Display(Range,sec);
		Move(Range);
	}
}
//============================//

/*
函数：EX0INTSVC()
功能：外部中断0中断服务程序
用途：为避免定时中断干扰测距的准确性，采用外部中断触发后立即停止计时
	    外部中断0优先级高于定时中断，程序尽量短，避免过多干扰定时中断
*/
void EX0INTSVC() interrupt 0
{
	TR0 = 0;					//停止计时
	Echo_time = TH0 * 256 + TL0; 	//读取定时器0计数值
	TH0 = 0; 					//清除定时器0计数寄存器，为下次计数做准备
	TL0 = 0;
	Echo_Over = 1; 		//表示本次超声波测距完成，可以启动下次的测量
	EX0 = 0;					//关闭外部中断，否则会马上引起下一次中断
}
//============================//

/*
函数：T0INTSVC()
功能：定时器T0的中断服务函数
用途：若超过测距范围，长时间无法收到回波，
	    已经启动的T0中断会计数溢出，利用定时器溢出标志来判断
*/
void T0INTSVC() interrupt 1 		 
{
	TR0 = 0;				//停止计时
	Counter_overflag = 1;			 //中断溢出标志，未收到回波
	Echo_Over = 1;	//表示本次超声波测距完成，可以启动下次的测量
	EX0 = 0;				//关闭外部中断
}
//============================//

/*
函数：T1INTSVC()
功能：定时器T1的中断服务函数
*/
void T1INTSVC() interrupt 3	//定时器1的中断号为：3
{
	code unsigned char com[] = {0x80,0x40,0x20,0x10,0x08,0x04,0x02,0x01};	//显示位的端口控制字节
	static unsigned char n = 0;	//n: 扫描显示位计数,0-7	
	static unsigned int counter_1ms = 0;	//1ms计数	
	static unsigned int counter_warning = 0;	//warning计数	
	static unsigned char t = 0;

	TR1 = 0;
	TH1 = 0xFC;							//设置定时器初值0xfc66，对应1ms定时中断时间
	TL1 = 0x66;							//
	TR1 = 1;

	LED_dig = 0xFF;					//消隐（通过控制8位数码管的位控制端，即COM端，让其全不亮）
	LED_dig_control = 1;		//位码输出的74HC573锁存器的锁存控制信号(LE_), LE_高电平时: 锁存器输出跟随输入变化;
	LED_dig_control = 0;		//											 LE_低电平时: 锁存器输出锁存(输出不随输入变化).

	LED_seg = Tab[DispBuf[n]];	//更新扫描显示数据（由DispBuf[n]取出对应的第n位数码管上显示的段码）
	LED_seg_control = 1;		//段码输出的74HC573锁存器的锁存控制信号(LE_), LE_高电平时: 锁存器输出跟随输入变化;
	LED_seg_control = 0;		//											 LE_低电平时: 锁存器输出锁存(输出不随输入变化).

	LED_dig = ~com[n];			//恢复显示. '~'为字节按位取反, 使当前显示位(n)的数码管COM端为0(共阴). 即com[n]字节中只有1bit位为0
	LED_dig_control = 1;
	LED_dig_control = 0;

//====================================================	
	n++;					 			//指向下一位扫描显示
	n &= 0x07;					//功能相当于if(n==8) n=0;但这样写更优
	if(timer_start_flag)
	{
		counter_1ms ++;	//1ms加1
		if(counter_1ms == 100)
		{
			counter_1ms = 0;			//0.1s到
			sec ++;				//0.1秒加1
		}
	}
	if(run_start_flag && !timer_start_flag)
	{
		counter_warning ++;	//1ms加1
		if(counter_warning == 400)
		{
			counter_warning = 0;			
		}
		if(counter_warning < 100)
		{
			shining_flag = 1;
			if(warning_flag)
			{
				LED1 = 0;
				BUZZER = 0;		//如果不用声报警，该语句屏蔽
			}
		}
		else
		{
			shining_flag = 0;
			LED1 = 1;
			BUZZER = 1;
		}
	}
	
	t++;
	if ( t >= SPEED_MAX ) 
		t = 0;				//PWM波的周期为：SPEED_MAX*1ms = 20ms
	//正转PWM
	if ( t < Speed_L )		//PWM波高电平时间：(Speed_L)*1ms
	{
		PWM_IN2 = 1; 		//左电机的正转
	}
	else					//PWM波低电平时间：（SPEED_MAX-Speed_L）*1ms
	{
		PWM_IN2 = 0; 		//左电机的停转
	}
	
	if ( t < Speed_R )		//PWM波高电平时间：Speed_R*1ms
	{
		PWM_IN3 = 1;	//右电机的正转		
	}
	else					//PWM波低电平时间：（SPEED_MAX-Speed_R）*1ms
	{
		PWM_IN3 = 0;	//右电机的停转	
	}
	//反转PWM
	if ( t < Speed_L_R )		//PWM波高电平时间：Speed_L_R*1ms
	{
		PWM_IN1 = 1;		//左电机的反转		
	}
	else					//PWM波低电平时间：（SPEED_MAX-Speed_L_R）*1ms
	{
		PWM_IN1 = 0;		//左电机的停转	
	}
	
	if ( t < Speed_R_R )		//PWM波高电平时间：Speed_R_R*1ms
	{
		PWM_IN4 = 1;		//右电机的反转		
	}
	else					//PWM波低电平时间：（SPEED_MAX-Speed_R_R）*1ms
	{
		PWM_IN4 = 0;		//右电机的停转	
	}
}
//============================//

/*
函数：StartModule()
功能：启动模块，采用 IO 触发测距，给至少10us 的高电平信号;
*/
void  StartModule()
{
	unsigned char i;
	Trig = 1;			                  //启动一次模块
	for(i = 0;i < 5;i ++);					//超声波启动延迟10us以上;
	Trig = 0;
}
//============================//

/*
函数：Move()
功能：移动判断函数;
*/
void Move(unsigned int length)
{
	static unsigned int Temp[3] = {0};
	Temp[2] = Temp[1];
	Temp[1] = Temp[0];
	Temp[0] = length;
	if(run_stable_flag)			//到达指定定位距离时，只有连续三次信号达到移动标准才开始移动
	{
		if(Temp[2]>stop+5&&Temp[1]>stop+5&&Temp[0]>stop+5)
		{
			run_stable_flag = 0;
			Speed_L = 4;		
			Speed_R = 4;
			Speed_L_R = 0;		
			Speed_R_R = 0;
		}
		else if(Temp[2]<stop-5&&Temp[1]<stop-5&&Temp[0]<stop-5)
		{
			warning_flag = 1;
			run_stable_flag = 0;
			Speed_L = 0;		
			Speed_R = 0;
			Speed_L_R = 4;		
			Speed_R_R = 4;
		}
	}
	else if((length >= 4000) || Counter_overflag == 1)
	{
		Speed_L = 0;		
		Speed_R = 0;
		Speed_L_R = 0;		
		Speed_R_R = 0;
	}
	else if(length>5*stop)			//距离定位距离较远，高速行驶
	{
		Speed_L = 18;		
		Speed_R = 18;
		Speed_L_R = 0;		
		Speed_R_R = 0;
	}
	else if(length>2*stop)		//距离定位距离适中，中速行驶
	{
		Speed_L = 10;		
		Speed_R = 10;
		Speed_L_R = 0;		
		Speed_R_R = 0;
	}
	else if(length>stop+5)			//距离定位距离较近，低速行驶
	{
		Speed_L = 4;		
		Speed_R = 4;
		Speed_L_R = 0;		
		Speed_R_R = 0;
	}
	else if(length<stop+5&&length>stop-5)
	{
		warning_flag = 0;
		run_stable_flag = 1;
		Speed_L = 0;		
		Speed_R = 0;
		Speed_L_R = 0;		
		Speed_R_R = 0;
	}
	else if(length<stop-5)				//距离定位距离过近，倒车并报警
	{
		warning_flag = 1;
		Speed_L = 0;		
		Speed_R = 0;
		Speed_L_R = 4;		
		Speed_R_R = 4;
	}
}
//============================//

/*
函数：Timer_Count()
功能：超声波高电平脉冲宽度计算函数
备注：采用查询模式
说明：超声波模块在等待回波的时候，经常被定时中断打断，导致回波到达时间测量不及时，干扰了超声波测量精度
改进的办法是分别加入下面两条语句（暂时屏蔽，取消屏蔽可以用来对照）
	TR1 = 0;		//暂停定时器T1计数，相当于关闭定时中断T1
  TR1 = 1;		//重启定时器T1计数，相当于打开定时中断T1
随之带来什么新的问题呢？分析产生的原因。
*/
unsigned int  Timer_Count()		
{
	unsigned int ret;
	TR0 = 1;		  //开启计数
	EX0 = 1;			//开启外部中断
	while(!Echo_Over);	//等待回波，当Echo_Over为1，表明收到回波或超出测距范围
	
	Echo_Over = 0;			//清除Echo_Over，准备下一次测距
	ret = Echo_time * 1.1 * 0.1821; 		//测距长度

	return (unsigned int)ret;
}
//============================//

/*
函数：Timer_Filter()
功能：超声波高电平脉冲宽度滤波函数
备注：滑动均值滤波
*/
unsigned int  Timer_Filter()
{
	static unsigned int Temp[5];
	static unsigned int last=0;
	static unsigned int temp1=0;
	unsigned long int ret = 0;
	unsigned int i=0;
	unsigned int j=0;
	unsigned int mao=0;
	unsigned int mao1=0;
	Echo = 1;			//IO口读入之前输出1
	TR1 = 0;			//关闭定时器T1，避免打断超声波启动和上升沿捕获
	ET1 = 0;			//关闭定时器T1中断，时间很短，影响较小
	StartModule();		//启动模块
	while(!Echo);
	ET1 = 1;			//使能定时器T1中断
	TR1 = 1;			//启动定时器T1
	Temp[2] = Temp[1];
	Temp[1] = Temp[0];
	Temp[0] = Timer_Count();
	Delay(10);
	temp1 = ( Temp[1] + Temp[2])/2;
	if(temp1<=last+3&&temp1>=last-3)
	{
		ret=last;
	}
	else
	{
		ret=temp1;
		last=temp1;
	}
	return (unsigned int)temp1;
}
//============================//

/*
函数：Display(dat1,dat2)
功能：数码管显示函数
*/
void Display(unsigned int dat1,unsigned int dat2)
{
	//超声波测距距离显示
	if((dat1 >= 4000) || Counter_overflag == 1)
	{	 
		Counter_overflag = 0;
		DispBuf[4] = 0x23;		  
		DispBuf[5] = 0x23;
		DispBuf[6] = 0x23;			  
		DispBuf[7] = 0x23;
	}
	//按照HC-SR04的指标，大致工作在2cm—450cm的范围内，与产品质量和反射面相关
	else		//显示数据单位：厘米
	{
		DispBuf[4] = dat1 % 10;		  
		DispBuf[5] = dat1 / 10 % 10 + 0x10;
		DispBuf[6] = dat1 / 100 % 10;			  
		DispBuf[7] = dat1 / 1000;
	}
	//定位距离及计时时间显示
	if(shining_flag)
	{
		DispBuf[0] = 0x20;		
		DispBuf[1] = 0x20;
		DispBuf[2] = 0x20; 	
	}
	else
	{
		DispBuf[0] = dat2 % 10;			//查表取出显示数字对应的段码，存入显示缓冲器数组
		DispBuf[1] = dat2 / 10 % 10 | 0x10;
		DispBuf[2] = dat2 / 100 %10; 	// 该位带小数点显示;	
	}
}
//============================//

/*
函数：DispClear()
功能：清除数码管的所有显示
*/
void DispClear()
{
	unsigned char i;

	for ( i=0; i<8; i++ )
	{
		DispBuf[i] = 0x20;		//i值代表数码管的位数，可以在后面的程序观察是左起还是右起，0x20对应的段码为0x00,可以清除数码管显示
	}
}
//============================//

/*
函数：DispInit()
功能：数码管扫描显示初始化
*/
void DispInit()
{
	DispClear();					//数码管显示初始为全灭
	
	EA = 0;
	TH1 = 0xFC;
	TL1 = 0x66;
	TR1 = 1;
	ET1 = 1;
	EA = 1;
}
//============================//

/*
函数：Delay()
功能：延时0.01～65536*10ms
参数：
	t>0时，延时(t*0.01)s
	t=0时，延时65536*10ms
*/
void Delay(unsigned int t)		//执行代码消耗CPU时间
{
	unsigned int us_ct;
	for (;t > 0;t --)		//执行代码消耗CPU时间
		for (us_ct = 113;us_ct > 0;us_ct --);	
}
//============================//

/*
函数：SysInit()
功能：系统初始化
*/
void SysInit()
{
	TMOD = 0x11;			//设置定时器T0和T1为16位定时器
	DispInit();				//数码管扫描显示初始化
}
//============================//

/*
函数：KeyScan()
功能：键盘扫描
返回：扫描到的键值
*/
unsigned char KeyScan()
{
	unsigned char k = '\0';

	if ( KEY1 == 0 ) k = '+';
	if ( KEY2 == 0 ) k = '-';

	return k;
}