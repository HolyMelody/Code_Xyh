 /*
	功能：人机交互实验
*/


#include <reg52.h>

//定义显示缓冲区（由定时中断程序自动扫描）
unsigned char DispBuf[8];

//智能小车数码管显示电路管脚定义
sbit SS = P2^6;	   //数码管段选信号
sbit CS = P2^7;	   //数码管位选信号
//智能小车数码管按键电路管脚定义
sbit KEY1 = P3^4;		//定义按键1，'+'按键，对应核心板上K1
sbit KEY2 = P3^5;		//定义按键2，'-'按键，对应核心板上K2
sbit KEY3 = P3^6;		//定义按键2，'s'按键，对应核心板上K3
sbit LED1 = P1^0;		//LED
sbit BUZZER = P2^3;	//有源蜂鸣器驱动端口，低电平输出响

code unsigned char Tab[] =
	{//定义0123456789AbCdEF的数码管字型数据，其他显示字符需自行计算，如‘-’的字形数据为0x40
		0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,
		0x7F,0x6F,0x77,0x7C,0x39,0x5E,0x79,0x71
	};
	
unsigned int sec = 0;		//10ms计数
unsigned char cnt = 10;		//定义计数值变量的初始值
bit timer_start_flag = 0;	//定义标志位，控制定时中断跑表的功能是否工作

/*
函数：T0INTSVC()
功能：定时器T0的中断服务函数
*/
	void T0INTSVC() interrupt 1	//定时器1的中断号为3；若为定时器0，其中断号为1
{
	static unsigned int counter_1ms = 0;	//为什么变量定义为static类型呢？

	TR0 = 0;			//暂时停止定时器（在重新设置初值之前必须暂停）
	TH0 = 0xFC;		//重装初值		
	TL0 = 0x66;
	TR0 = 1;			//重新启动定时器

//=============以下程序可用于声光报警=================
	if(timer_start_flag)
	{
		counter_1ms ++;
		if(counter_1ms == 400)//输出的信号周期为1秒
		{
			counter_1ms = 0;	
		}
		if(counter_1ms < 100)
		{
			LED1 = 0;
			BUZZER = 0;		//如果不用声报警，该语句屏蔽
		}
		else
		{
			LED1 = 1;
			BUZZER = 1;
		}
	}
}
void T1INTSVC() interrupt 3	//定时器1的中断号为：3
{
	code unsigned char com[] = {0x80,0x40,0x20,0x10,0x08,0x04,0x02,0x01};	//显示位的端口控制字节
	static unsigned char n = 0;						//n: 扫描显示位计数,0-7
	static unsigned int counter_1ms = 0;	//1ms计数
//================数码管定时扫描驱动显示===============	
	TR1 = 0;
	TH1 = 0xFC;
	TL1 = 0x66;						//可以将FC66换成0000，降低扫描速度，观察和理解动态扫描
	TR1 = 1;
	P0 = 0xFF;		//消隐
	CS = 1;
	CS = 0;
	P0 = DispBuf[n];	//更新扫描显示数据
	SS = 1;
	SS = 0;
	P0 = ~com[n];	//重新显示
	CS = 1;
	CS = 0;
	n++;					 	//指向下一位扫描显示
	n &= 0x07;
//====================================================
//==================精度0.1秒的正计时跑表==============
	if(timer_start_flag)
	{
		counter_1ms ++;	//1ms加1
		if(counter_1ms == 10)
		{
			counter_1ms = 0;			//0.01s到
			sec ++;				//0.01秒加1
			
			DispBuf[0] = Tab[sec % 10];			//查表取出显示数字对应的段码，存入显示缓冲器数组
			DispBuf[1] = Tab[sec / 10 % 10];
			DispBuf[2] = Tab[sec / 100 %10] | 0x80; 	// 该位带小数点显示;			
			DispBuf[3] = Tab[sec / 1000];	
			DispBuf[7] = Tab[cnt / 10];
			DispBuf[6] = Tab[cnt % 10];
			if(sec >= 100*cnt)
			{
				ET0 = 1;		//使能定时器T0中断
				TR0 = 1;		//启动定时器T0
			}
			if(sec == 2000)
			{
					sec = 0;		//到12.0s，又从0开始
					ET0 = 0;		//使能定时器T0中断
					TR0 = 0;		//启动定时器T0
			}
		}
	}
//思考：如果要做一个倒计时秒表，如何修改程序呢？	
//====================================================
}


/*
函数：DispClear()
功能：清除数码管的所有显示
*/
void DispClear()
{
	unsigned char i;
	for ( i=0; i<8; i++ )
	{
		DispBuf[i] = 0x00;	//i值代表数码管的位数，可以在后面的程序观察是左起还是右起，0x00可以关闭数码管显示
	}
}


/*
函数：Delay()
功能：延时
说明：
	晶振频率为11.0592MHz
	延时长度 = 1ms * t
*/
void Delayms(unsigned int t)
{
	unsigned int us_ct;
	for (;t > 0;t --)		//执行代码消耗CPU时间
		for (us_ct = 113;us_ct > 0;us_ct --);	
}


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
	if ( KEY3 == 0 ) k = 's';

	return k;
}


/*
函数：SysInit()
功能：系统初始化
*/
void SysInit()
{

	DispClear();	//初始为全灭

	TMOD = 0x11;	//设置定时器T0为16位定时器，定时器T1为16位定时器
	EA = 0;
	TH1 = 0xFC;		//设置定时器1的初值: 0xFC66，对应定时时间1ms
	TL1 = 0x66;
	TH0 = 0xFC;		//设置定时器0的初值: 0xFC66，对应定时时间1ms
	TL0 = 0x66;
	ET1 = 1;		//使能定时器T1中断
	EA = 1;			//使能总中断
	TR1 = 1;		//启动定时器T1
}


void main()
{
	unsigned char k;			//定义键值变量

	SysInit();
	
	DispBuf[7] = Tab[1];   		//在8位数码管上显示“12345678”字样
	DispBuf[6] = Tab[2];
	DispBuf[5] = Tab[3];
	DispBuf[4] = Tab[4];
	DispBuf[3] = Tab[5];
	DispBuf[2] = Tab[6];
	DispBuf[1] = Tab[7];
	DispBuf[0] = Tab[8];
	Delayms(2000);					//保留2s
	
	timer_start_flag = 1;	
	DispClear();				//清除显示（数码管上的显示内容全部熄灭）

	while(1)
	{
		Delayms(20);				//扫描延时20ms，也做按键后延消抖
		k = KeyScan();			//扫描按键

		if ( k != '\0')			//首次检测到按键按下
		{
			Delayms(20);					//延时20ms，按键前沿消抖
			k = KeyScan();			//再次读取按键状态
			if ( k != '\0')			//确认按键按下后处理按键
			{
				while( KeyScan() != '\0');		//等待松开按键
				
				if ( k == '+') 
				{
		            			if ( cnt < 12 ) cnt++;
				}
				if ( k == '-')
				{
					if ( cnt > 8 ) cnt--;
				}
				if ( k == 's')
				{
					timer_start_flag = !timer_start_flag;		
					ET0 = 0;		//使能定时器T0中断
					TR0 = 0;		//启动定时器T0
					LED1 = 1;
					BUZZER = 1;
				}
				
			}
		}
	}
}
