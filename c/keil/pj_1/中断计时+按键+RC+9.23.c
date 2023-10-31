/*
	main.c
	使用独立按键k1、k2加减计数，初始值=16，在8位数码管的最后2位显示0~31
*/

#include <reg51.h>

//智能小车
sbit KEY1 =P3^1 ;// P3^4;				//定义按键1，'+'按键，对应核心板上K1
sbit KEY2 =P3^0  ;    //P3^5;				//定义按键2，'-'按键，对应核心板上K2
sbit KEY3 =P3^2  ;
sbit KEY4 =P3^3 ;			//P3^6;
//sbit BUZZER = P2^3;			
sbit LED1 = P2^0 ; //P1^0;	

unsigned char cnt = 10;			//定义按键计数值变量的初始值

#define LED_seg	P0				//8位数码管的段码和位码驱动通过P0端口作为74HC573锁存器的数据输入
//#define LED_dig	P0
sbit LED_dig1=P2^2;
sbit LED_dig2=P2^3;
sbit LED_dig3=P2^4;

//sbit LED_seg_control = P2^6;	//数码管段选信号(74HC573锁存器的LE)，高电平时, 锁存器的输出跟随输入变化; 低电平时, 输出锁存
//sbit LED_dig_control = P2^7;	//数码管位选信号(74HC573锁存器的LE)，高电平时, 锁存器的输出跟随输入变化; 低电平时, 输出锁存




code unsigned char Tab[] =
	{//定义0123456789AbCdEF的数码管字型数据，其他显示字符需自行计算，如‘-’的字形数据为0x40
		0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F,0x77,0x7C,0x39,0x5E,0x79,0x71,
	  //0	   1		2	 	 3	  4	   5	  6	   7	  8	   9	  A	   b	  C	   d	  E	   F
		0x3F|0x80,0x06|0x80,0x5B|0x80,0x4F|0x80,0x66|0x80,0x6D|0x80,0x7D|0x80,0x07|0x80,0x7F|0x80,0x6F|0x80,0x77|0x80,0x7c|0x80,0x39|0x80,0x5e|0x80,0x79|0x80,0x71|0x80,
	  //  0.    	  1.    	  2.	      3.  	    4.    	  5.    	  6.     	  7.    	  8.    	  9.    	  a.    	  b.    	  c.    	  d.    	  e.    	  f.    
		0x00,0xff,0x40,0x73,0x76,0x5c};
	  //blank 8.  -    P    H    o	

//定义显示缓冲区（由定时中断程序自动扫描）
unsigned char DispBuf[8];
unsigned char flag=1;

		
		
//函数原型的说明
void DispClear();					//清除8个数码管显示
void DispInit();					//显示初始化
void Delay(unsigned char t);		//由定时器0查询方式实现 t*10ms 延时
void SysInit();						//系统初始化
unsigned char KeyScan();	//按键扫描
void NumTube1919(unsigned int sec);
void tube();
void Key_Detection();
void control();	
		
void main()
{
	

		SysInit();									//系统初始化

	
	

	DispBuf[0] = cnt / 10;
	DispBuf[1] = cnt % 10;
	
	while(1)
	{
		Key_Detection();
	}
	
}



/*
函数：T1INTSVC()
功能：定时器T1的中断服务函数
*/



void T1INTSVC() interrupt 3
{
	TR1 = 0;
	TH1 = 0xFC;						//设置定时器初值0xfc66，对应1ms定时中断时间
	TL1 = 0x66;						//
	TR1 = 1;

	tube();
	control();


	
	
	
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
		DispBuf[i] = 0x20;		//i值代表数码管的位数，可以在后面的程序观察是左起还是右起，0x20对应的段码为0x00,可以清除数码管显示
	}
}

/*
函数：DispInit()
功能：数码管扫描显示初始化
*/
void DispInit()
{
	DispClear();				//初始为全灭
	TH1 = 0xFC;
	TL1 = 0x66;
	TR1 = 1;
	ET1 = 1;
	EA = 1;
}

void SysInit()
{
	TMOD = 0x11;			//设置定时器T0、T1为16位定时器
	DispInit();				//数码管扫描显示初始化
}

/*
函数：Delay()
功能：延时0.01～65536*10ms
参数：
	t>0时，延时(t*0.01)s
	t=0时，延时65536*10ms
说明：
	晶振用18MHz或11.0592MHz
*/
void Delay(unsigned char t)		//由定时器0查询方式实现 t*10ms 延时
{
	do
	{
		TH0 = 0xDC;
		TL0 = 0x00;
		TR0 = 1;
		while ( !TF0 );
		TR0 = 0;
		TF0 = 0;
	} while ( --t != 0 );
}

/*
函数：SysInit()
功能：系统初始化
*/

//思考：(1)为什么要等待按键释放, 如果没有while( KeyScan() != '\0');该语句会出现什么情况? 
//  (2)为提高按键响应的实时性, 可以将按键检测放在1ms定时中断函数中(即数码管动态扫描显示和按键扫描同时进行), 请试着编写相应的程序.
 void NumTube1919(unsigned int sec)
 {
		DispBuf[4]=sec/1000;//LED_seg = Tab[DispBuf[n]];
		DispBuf[5]=(sec/100%10)+16;
		DispBuf[6]=sec%100/10;
		DispBuf[7]=sec%10;
 }
 
 
 
 void tube()
 {
	 	static unsigned char n = 0;
	 	//消隐（通过控制8位数码管的位控制端，即COM端，让其全不亮）
	 LED_seg=0x00;
	 switch(n)//位扫描：恢复显示. '~'为字节按位取反, 使当前显示位(n)的数码管COM端为0(共阴). 即com[n]字节中只有1bit位为0
	 {
	 
		 case 0:LED_dig3 =1,LED_dig2 = 1,LED_dig1 = 1;break;
		 case 1:LED_dig3 =1,LED_dig2 = 1,LED_dig1 = 0;break;
		 case 2:LED_dig3 =1,LED_dig2 = 0,LED_dig1 = 1;break;
		 case 3:LED_dig3 =1,LED_dig2 = 0,LED_dig1 = 0;break;
		 case 4:LED_dig3 =0,LED_dig2 = 1,LED_dig1 = 1;break;
		 case 5:LED_dig3 =0,LED_dig2 = 1,LED_dig1 = 0;break;
		 case 6:LED_dig3 =0,LED_dig2 = 0,LED_dig1 = 1;break;
		 case 7:LED_dig3 =0,LED_dig2 = 0,LED_dig1 = 0;break;
	 
	 }
	 
	LED_seg = Tab[DispBuf[n]];	//段显示：更新扫描显示数据（由DispBuf[n]取出对应的第n位数码管上显示的段码）
	n++	;									//指向下一位扫描显示
	n &= 0x07;						//功能相当于if(n==8) n=0;但这样写更优
	 
 }
 
 /*
函数：KeyScan()
功能：键盘扫描
返回：扫描到的键值
*/
unsigned char KeyScan()
{
	unsigned char k = '\0';				//k用于记录键值. 若没有按键按下, 则函数返回值为'\0'.

	if ( KEY1 == 0 ) k = '+';			//当K1按下时, 相应端口线P3^4(程序开头已定义为KEY1)为低电平. 用键值'+'表示
	if ( KEY2 == 0 ) k = '-';			//当K2按下时, 相应端口线P3^5(程序开头已定义为KEY2)为低电平. 用键值'-'表示
	if(	 KEY4 == 0 ) k = 'S';
	//if ( KEY4 == 0 ) k = 'R';	
	return k;
}

 
 
 void Key_Detection()
 {
	 
	 		unsigned char key_value;		//定义键值变量
	 
	for (;;)
	{
		key_value = KeyScan();				//扫描按键(检测)
		if(key_value != '\0')					//有键按下
		{	Delay(2);										//延时20ms消抖
			key_value = KeyScan();			//消抖后，再次扫描按键

			if(key_value != '\0')				//确认按键按下后,根据键值处理按键程序
			{
			
				if( key_value == '+') 		//K1键按下
				{
					if ( cnt < 12 ) cnt++;
				}
				if ( key_value == '-')		//K2键按下
				{
					if ( cnt > 8 ) cnt--;
				}
					if(key_value == 'S')	//K3键按下
				{
					flag=!flag;
				}
//					if(key_value == 'R')	//K4键按下
//				{
//					DispClear();
//				}	
//				
				
			
				DispBuf[0] = cnt / 10;
				DispBuf[1] = cnt % 10;
				tube();

				while( KeyScan() != '\0');	//等待松开(释放)按键
			}
		}
	}
}
 //数码管、蜂鸣器
void control()
{
	static unsigned int counter_1ms = 0;
	static unsigned int sec = 0;
	static unsigned int short_time = 0;
		 if(flag&&++counter_1ms ==10)
		{
			counter_1ms=0;
			
			sec = (sec >= 1999) ? 0 : sec + 1;
			NumTube1919(sec);
		
			if(sec>=cnt*100)
			(short_time > 40) ? short_time=0 : ((++short_time <= 10) ? (LED1 = 0) : (LED1 = 1));
		
			else 
				{
					LED1=1;
					//BUZZER=1;
				}
		}
	
	}