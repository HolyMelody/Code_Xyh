//2023/11/1 0:39
//test
#include <reg52.h>
//-----------模拟I2C总线的必备定义开始---------------

#define I2C_DELAY_VALUE		10
#define I2C_STOP_WAIT_VALUE	1
sbit I2C_SCL = P2^1;		//I2C  时钟
sbit I2C_SDA = P2^0;		//I2C  数据
sbit RST_DS = P2^4;   	//加上后可以关掉DS1302时钟芯片输出
#define  AddWr 0x90
//-----------模拟I2C总线的必备定义结束---------------
sbit LED1 = P1^0;			//定义LED由P1.0控制
sbit BUZZER = P2^3;		//定义BUZZER由P2.3控制
//定义驱动引脚
sbit Echo = P3^2;	//Echo
sbit Trig = P3^3;	//Trig
#define LED_seg	P0			//8位数码管的段码和位码驱动通过P0端口锁存 
#define LED_dig	P0

//定义显示缓冲区（由定时中断程序自动扫描）
unsigned char DispBuf[8];

//智能小车数码管显示电路管脚定义
sbit SS = P2^6;	   //数码管段选信号
sbit CS = P2^7;	   //数码管位选信号
sbit KEY1 = P3^4;		//????1,'+'??,??????K1
sbit KEY2 = P3^5;		//????2,'-'??,??????K2
bit timer_start_flag1 = 0;
bit timer_start_flag2 = 0;
bit flag_1s = 0;		//1秒标志位
bit Counter_overflag = 0;		//T0定时器溢出标志
bit Echo_Over = 0; 					//超声波测距完成标志，无论收到回波或没有收到，总要置位一次
unsigned char cnt = 0;			//测量次数，每次加一
unsigned int Range = 0;
unsigned int Range1 = 0;
unsigned long Echo_time = 0;		//T0定时器合并数值
unsigned int dis = 125;

//-----电机---------
sbit PWM_IN1 = P1^4; 	// 高电平1：左电机后退（反转）
sbit PWM_IN2 = P1^5; 	// 高电平1：左电机前进（正转）
sbit PWM_IN3 = P1^6; 	// 高电平1：右电机前进（正转）	
sbit PWM_IN4 = P1^7; 	// 高电平1：右电机后退（反转）
sbit PWM_EN1 = P1^2; 	// 高电平1：使能左电机 
sbit PWM_EN2 = P1^3; 	// 高电平1：使能右电机
//定义PWM最大级数，也就是调节直流电机的速度等级
#define SPEED_MAX		20
//定义PWM级数，分为0～SPEED_MAX-1级
unsigned char Speed_L = 0;		//左电机转速调节（调节PWM的一个周期SPEED_MAX*1ms时间内，左电机正转时间：Speed_L*1ms）
unsigned char Speed_R = 0;		//右电机转速调节（调节PWM的一个周期SPEED_MAX*1ms时间内，右电机正转时间：Speed_R*1ms）
unsigned char Speed_L_R = 0;		//左电机转速调节（调节PWM的一个周期SPEED_MAX*1ms时间内，左电机正转时间：Speed_L*1ms）
unsigned char Speed_R_R = 0;		//右电机转速调节（调节PWM的一个周期SPEED_MAX*1ms时间内，右电机正转时间：Speed_R*1ms）

code unsigned char Tab[] =			//共阴极数码管的段码（字形）表
	{//定义0123456789AbCdEF的数码管字型数据，其他显示字符需自行计算，如‘-’的字形数据为0x40
		0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F,0x77,0x7C,0x39,0x5E,0x79,0x71,
		//0			1		2		 3		4		 5		6		 7		8		 9		a		 b		c		 d		e		 f
		0x3F|0x80,0x06|0x80,0x5B|0x80,0x4F|0x80,0x66|0x80,0x6D|0x80,0x7D|0x80,0x07|0x80,0x7F|0x80,0x6F|0x80,0x77|0x80,0x7c|0x80,0x39|0x80,0x5e|0x80,0x79|0x80,0x71|0x80,
	  //  	0.    	  1.    	2.	      3.  	    4.    	  5.    	6.     	  7.    	8.    	  9.    	a.    	  b.    	c.    	  d.    	e.    	  f.    
		0x00,0xff,0x73,0x40,0x5c};
	  //blank  8.   P    -   o





//------自定义变量区----------------
unsigned	int j=0;
unsigned int sec = 0;
unsigned int didi = 0;
unsigned int didi0 = 0;
unsigned int start=0;
unsigned int start0=0;




//-----自定义函数区----------------	
void DispClear();
    //数码管显示
void SysInit();
    //按键扫描
unsigned char KeyScan();
    //延时
void Delay(unsigned int t);
    //超声波测距
void StartModule();
unsigned int Timer_Count();
void Range_Display();
    //光敏数据采样
void I2C_Delay();
void I2C_Init();
void I2C_Start();
void I2C_Stop();
void I2C_Write(unsigned char dat);
unsigned char I2C_Read();
bit I2C_GetAck();
void I2C_PutAck(bit ack);
bit Pcf8591_DaConversion(unsigned char addr,unsigned char channel,  unsigned char Val);
unsigned char PCF8591_RcvByte(unsigned char addr);
void PCF8591_SendByte(unsigned char addr,unsigned char dat);

void PWM();



void main()
{
	//按键扫描
	unsigned char k;

    //----AD-DA初始化----------------	
	unsigned char light=0,voltage;//定义中间变量
	unsigned char chl2,chl4;//定义中间变量
	unsigned char AD_CHANNEL = 0;
    RST_DS = 0;//关时钟DS1302
	SysInit();		//定时器初始化
	I2C_Init();

	DispBuf[2] = Tab[dis/100];
	DispBuf[1] = Tab[dis/10%10] + 0x80;
	DispBuf[0] = Tab[dis%10];

	Delay(2000);					
	DispClear();				//清除显示（数码管上的显示内容全部熄灭

	while(1)
	{
		Echo = 1;			//IO口读入之前输出1
		TR1 = 0;			//关闭定时器T1，避免打断超声波启动和上升沿捕获
		ET1 = 0;			//关闭定时器T1中断，时间很短，影响较小
		StartModule();		//启动模块
		while(!Echo);
		ET1 = 1;			//使能定时器T1中断
		TR1 = 1;			//启动定时器T1
        Range = Timer_Count();			//超声波高电平脉冲宽度计算函数
		//超声波距离显示
		//每隔0.2秒读取一次并显示一次测量数据，便于视觉观察
		if(flag_1s) {Range_Display();flag_1s=0;}
		if(!start)
		{
		Delay(20);				
		k = KeyScan();			
		if ( k != '\0')			
		{
			
			Delay(20);					
			k = KeyScan();			
			if ( k != '\0')			
			{
				didi0=1;
				if ( k == '+') 
				{
					if ( dis < 150 ) dis+=5;
				}
				if ( k == '-')
				{
					if ( dis > 100 ) dis-=5;
				}
				while( KeyScan() != '\0');		//??????
			}
		}
				DispBuf[2] = Tab[dis/100];
				DispBuf[1] = Tab[dis/10%10] + 0x80;
				DispBuf[0] = Tab[dis%10];
	}
//--------------------------------------------
		
		
			/********以下AD-DA处理*************/  
		switch(AD_CHANNEL)
		{
			case 0: 
				PCF8591_SendByte(AddWr,1);
			  light = PCF8591_RcvByte(AddWr);  //ADC0 模数转换1	 J8上可接任意电阻元件
			break;  
			
			case 1: 
				PCF8591_SendByte(AddWr,2);
			  chl2 =PCF8591_RcvByte(AddWr);  //ADC1  模数转换2
			break;  
			
			case 2: 
				PCF8591_SendByte(AddWr,3);
				voltage =PCF8591_RcvByte(AddWr);  //ADC2	模数转换3   可调电阻SW1
			break;  
			
			case 3: 
				PCF8591_SendByte(AddWr,0);
			  chl4 =PCF8591_RcvByte(AddWr);  //ADC3   模数转换4	 可调电阻SW2
			break;
			
			case 4: 
				Pcf8591_DaConversion(AddWr,0, voltage); //DAC	  数模转换
			break;			
		}		
		
		if(++AD_CHANNEL > 4) AD_CHANNEL = 0;
		Delay(50);	
		if(light>200){start=1,start0=1;}
		
//---------开始运行----------------
		if(start||start0)
		{
	
			PWM_EN1 = 1; 
			PWM_EN2 = 1;
			didi=0;
			if(Range<=dis+5&&Range>=dis-5)
			{                  
				Speed_L = 0;		
				Speed_R = 0;
				Speed_L_R = 0;		
				Speed_R_R = 0;
			}
			else if(Range<dis-5)
			{
				didi=1;
				Speed_L = 0;		
				Speed_R = 0;
				Speed_L_R = 4;		
				Speed_R_R = 4;
				
			}
			else if(Range>800)
			{
			Speed_L = 16;		
			Speed_R = 16;
			Speed_L_R = 0;		
			Speed_R_R = 0;			
			}
            else if(Range>400)
            {
			Speed_L = 12;		
			Speed_R = 12;
			Speed_L_R = 0;		
			Speed_R_R = 0;			
			}
			else if(Range>200)
			{
				Speed_L = 6;		
				Speed_R = 6;
				Speed_L_R = 0;		
				Speed_R_R = 0;
			}
            else
            {
                Speed_L = 4;		
				Speed_R = 4;
				Speed_L_R = 0;		
				Speed_R_R = 0;
            }
		}
		
	}

	}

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
/*
函数：T1INTSVC()
功能：定时器T1的中断服务函数
*/
void T1INTSVC() interrupt 3	//定时器1的中断号为：3
{
	code unsigned char com[] = {0x80,0x40,0x20,0x10,0x08,0x04,0x02,0x01};	//显示位的端口控制字节
	static unsigned char n = 0;						//n: 扫描显示位计数,0-7
	static unsigned int counter_1ms = 0;
	static unsigned int counter_1ms1 = 0;
	static unsigned int counter_1ms0 = 0;
	static unsigned int short_time = 0;
	static unsigned int short_time0 = 0;
	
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
    PWM();//电机转速控制

    //0.2s计数,
	counter_1ms ++;
	if(counter_1ms == 200)//
	{
		counter_1ms = 0;	
		flag_1s = 1;}
	
    if(start)
    {
        if(didi)
        {
            short_time++;
            if(short_time > 400)
            {
                short_time=0;
                LED1=1,BUZZER=1;
            }
            else
                {
                if(++short_time <= 100)
                    {
                    LED1 = 0,BUZZER=0;
                    }
                else
                    {
                    LED1 = 1,BUZZER=1;
                    }
                }
        }
        else
            {
            LED1=1,BUZZER=1;
            }

    }



	if(start0)
	{
        counter_1ms1 ++;	//1ms加1
		if(counter_1ms1 == 100)
		{
			counter_1ms1 = 0;			//0.1s到
			sec ++;				//0.1秒加1
			DispBuf[0] = Tab[sec % 10];			//查表取出显示数字对应的段码，存入显示缓冲器数组
			DispBuf[1] = Tab[sec / 10 % 10] | 0x80; 	// "| 0x80"可以使该位带小数点显示
			DispBuf[2] = Tab[sec / 100];
		}	
		
	}
	
	else if(!start)
	{	
        BUZZER=1;
		if(didi0)
		{
        BUZZER=0;
		counter_1ms0++;

		if(counter_1ms0 == 100)
            {
                BUZZER=1;
                counter_1ms0=0;
    //计时满后关闭蜂鸣器
                didi0=0;
            }
			
		}
    }
	else if(start)
		{
            short_time0++;
        if(short_time0 >= 400)
            short_time0=0;
        else
        {
            if(++short_time0 <= 100)
            {
                DispBuf[0] = Tab[sec % 10];
                DispBuf[1] = Tab[sec / 10 % 10] | 0x80;
                DispBuf[2] = Tab[sec / 100];
            }
            else
            {
                DispBuf[0] = 0x00;
                DispBuf[1] = 0x00;
                DispBuf[2] = 0x00; 
            }
        
        }
        }		
}

void PWM()
{   	
    static unsigned char t = 0;
    	t++;
	if ( t >= SPEED_MAX ) 
		t = 0;				//PWM波的周期为：SPEED_MAX*1ms = 20ms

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
	
	if ( t < Speed_L_R )		//PWM波高电平时间：Speed_R*1ms
	{
		PWM_IN1 = 1;		//左电机的反转		
	}
	else					//PWM波低电平时间：（SPEED_MAX-Speed_R）*1ms
	{
		PWM_IN1 = 0;		//左电机的停转	
	}
	
	if ( t < Speed_R_R )		//PWM波高电平时间：Speed_R*1ms
	{
		PWM_IN4 = 1;		//右电机的反转		
	}
	else					//PWM波低电平时间：（SPEED_MAX-Speed_R）*1ms
	{
		PWM_IN4 = 0;		//右电机的停转	
	}
}


void DispClear()
{
	unsigned char i;
	for ( i=0; i<8; i++ )
	{
		DispBuf[i] = 0x00;	//i值代表数码管的位数，可以在后面的程序观察是左起还是右起，0x00可以关闭数码管显示
	}
}

/*
函数：DispClear()
功能：清除数码管的所有显示
*/
unsigned char KeyScan()
{
	unsigned char k = '\0';

	if ( KEY1 == 0 ) k = '+';
	if ( KEY2 == 0 ) k = '-';

	return k;
}

/*
函数：Delay()
功能：延时
说明：
	晶振频率为11.0592MHz
	延时长度 = 1ms * t
*/
void Delay(unsigned int t)
{
	unsigned int us_ct;
	for (;t > 0;t --)		//执行代码消耗CPU时间
		for (us_ct = 113;us_ct > 0;us_ct --);	
}


/*
函数：SysInit()
功能：系统初始化
*/
void SysInit()
{

	DispClear();	//初始化显示缓存
	TMOD = 0x11;	//设置定时器T0为16位定时器，定时器T1为16位定时器
	EA = 0;				//关闭总中断，待初始化结束后再打开
//======定时计数器T0初始化，用于获取超声波作用时间，若定时溢出，则超出测距范围
	TH0 = 0;		
	TL0 = 0;
	ET0 = 1;
//======定时计数器T1初始化，用于获取1ms定时中断=====
	TH1 = 0xFC;		//设置定时器1的初值: 0xFC66，对应定时时间1ms
	TL1 = 0x66;
	ET1 = 1;			//使能定时器T1中断
	TR1 = 1;			//启动定时器T1
//======定时计数器T0和T1初始化完毕=================	
	EX0 = 0;			//关闭外部中断
	IT0 = 0;			//外部中断0采用电平触发模式，低电平出发
	EA = 1;				//使能总中断
}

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
/*
函数：Range_Display()
功能：超声波距离显示函数
说明：若超出距离则显示“- - - -”
*/
 void Range_Display()
{
	
	//超出测量范围或者障碍物太近反射角度太小导致无法收到回波，都显示“- - - -”
	
	if((Range >= 4000) || Counter_overflag == 1)
	{	 
		Counter_overflag = 0;
		DispBuf[7] = 0x40;		  
		DispBuf[6] = 0x40;
		DispBuf[5] = 0x40;			  
		DispBuf[4] = 0x40;	
	}
	//按照HC-SR04的指标，大致工作在2cm—450cm的范围内，与产品质量和反射面相关
	else		//显示数据单位：厘米
	{
		DispBuf[4] = Tab[Range % 10];		  
		DispBuf[5] = Tab[Range / 10 % 10] + 0x80;
		DispBuf[6] = Tab[Range / 100 % 10];			  
		DispBuf[7] = Tab[Range / 1000];
	}
}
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
	static unsigned	int a[5]={0};
	TR0 = 1;		  //开启计数
	EX0 = 1;			//开启外部中断
	while(!Echo_Over);

	Echo_Over = 0;			//清除Echo_Over，准备下一次测距

	Range1 = 174*Echo_time*11/10000;     //单位是毫米
	a[0]=a[1];
	a[1]=a[2];
    a[2]=a[3];
	a[3]=a[4];
	a[4]=Range1;


    //找出数组中的最大值
   int max = a[0];
    for(int i=0;i<5;i++)
    {
        if(a[i]>max)
        {
            max = a[i];
        }
    }
    //找出数组中的最小值
    int min = a[0];
    for(int i=0;i<5;i++)
    {
        if(a[i]<min)
        {
            min = a[i];
        }
    }
	if(a[0]>0)
	{Range=(a[0]+a[1]+a[2]+a[3]+a[4]-max-min)/5;}
	else Range=Range1;
	
	 
	return (unsigned int)Range;
}

	void I2C_Delay()
{
	unsigned char I2C_Delay_t;
	I2C_Delay_t = (I2C_DELAY_VALUE);
	while ( --I2C_Delay_t != 0 );
}
void I2C_Init()
{
	I2C_SCL = 1;
	I2C_Delay();
	I2C_SDA = 1;
	I2C_Delay();
}
/*
函数：I2C_Start()
功能：产生I2C总线的起始状态
说明：
	SCL处于高电平期间，当SDA出现下降沿时启动I2C总线
	不论SDA和SCL处于什么电平状态，本函数总能正确产生起始状态
	本函数也可以用来产生重复起始状态
	本函数执行后，I2C总线处于忙状态
*/
void I2C_Start()
{
	I2C_SDA = 1;
	I2C_Delay();
	I2C_SCL = 1;
	I2C_Delay();
	I2C_SDA = 0;
	I2C_Delay();
	I2C_SCL = 0;
	I2C_Delay();
}

/***********************************************************
函数：I2C_Stop()
功能：产生I2C总线的停止状态
说明：
	SCL处于高电平期间，当SDA出现上升沿时停止I2C总线
	不论SDA和SCL处于什么电平状态，本函数总能正确产生停止状态
	本函数执行后，I2C总线处于空闲状态
***********************************************************/
void I2C_Stop()
{
	unsigned int t = I2C_STOP_WAIT_VALUE;
	I2C_SDA = 0;
	I2C_Delay();
	I2C_SCL = 1;
	I2C_Delay();
	I2C_SDA = 1;
	I2C_Delay();
	while ( --t != 0 );		//在下一次产生Start之前，要加一定的延时
}

/*
函数：I2C_Write()
功能：向I2C总线写1个字节的数据
参数：
	dat：要写到总线上的数据
*/
void I2C_Write(unsigned char dat)
{
	unsigned char t = 8;
	do
	{
		I2C_SDA = (bit)(dat & 0x80);
		dat <<= 1;
		I2C_SCL = 1;
		I2C_Delay();
		I2C_SCL = 0;
		I2C_Delay();
	} while ( --t != 0 );
}
/*
函数：I2C_Read()
功能：从从机读取1个字节的数据
返回：读取的一个字节数据
*/
unsigned char I2C_Read()
{
	unsigned char dat;
	unsigned char t = 8;
	I2C_SDA = 1;	//在读取数据之前，要把SDA拉高
	do
	{
		I2C_SCL = 1;
		I2C_Delay();
		dat <<= 1;
		if ( I2C_SDA ) dat |= 0x01;
		I2C_SCL = 0;
		I2C_Delay();
	} while ( --t != 0 );
	return dat;
}

/*
函数：I2C_GetAck()
功能：读取从机应答位
返回：
	0：从机应答
	1：从机非应答
说明：
	从机在收到每个字节的数据后，要产生应答位
	从机在收到最后1个字节的数据后，一般要产生非应答位
*/
bit I2C_GetAck()
{
	bit ack;
	I2C_SDA = 1;
	I2C_Delay();
	I2C_SCL = 1;
	I2C_Delay();
	ack = I2C_SDA;
	I2C_SCL = 0;
	I2C_Delay();
	return ack;
}

/*
函数：I2C_PutAck()
功能：主机产生应答位或非应答位
参数：
	ack=0：主机产生应答位
	ack=1：主机产生非应答位
说明：
	主机在接收完每一个字节的数据后，都应当产生应答位
	主机在接收完最后一个字节的数据后，应当产生非应答位
*/
void I2C_PutAck(bit ack)
{
	I2C_SDA = ack;
	I2C_Delay();
	I2C_SCL = 1;
	I2C_Delay();
	I2C_SCL = 0;
	I2C_Delay();
}

/************************************************************
* 函数名				: Pcf8591_DaConversion
* 函数功能			: PCF8591的输出端输出模拟量
* 输入				: addr（器件地址），channel（转换通道），value（转换的数值）
* 输出				: 无
******************* *****************************************/
bit Pcf8591_DaConversion(unsigned char addr,unsigned char channel,  unsigned char Val)
{
	I2C_Start();              //启动总线
	I2C_Write(addr);            //发送器件地址
	if ( I2C_GetAck() )
	{
		I2C_Stop();
		return 1;
	}
   I2C_Write(0x40|channel);              //发送控制字节
	if ( I2C_GetAck() )
	{
		I2C_Stop();
		return 1;
	}
  I2C_Write(Val);            //发送DAC的数值  
	if ( I2C_GetAck() )
	{
		I2C_Stop();
		return 1;
	}
  I2C_Stop();               //结束总线
  return 0;
}

/************************************************************
* 函数名			: Pcf8591_SendByte
* 函数功能		: 写入一个控制命令
* 输入			: addr（器件地址），channel（转换通道）
* 输出			: 无
************************************************************/
bit PCF8591_SendByte(unsigned char addr,unsigned char channel)
{
  I2C_Start();              //启动总线
  I2C_Write(addr);            //发送器件地址
	if ( I2C_GetAck() )
	{
		I2C_Stop();
		return 1;
	}
  I2C_Write(0x40|channel);              //发送控制字节
	if ( I2C_GetAck() )
	{
		I2C_Stop();
		return 1;
	}
  I2C_Stop();               //结束总线
  return 0;
}

/************************************************************
* 函数名       	: PCF8591_RcvByte
* 函数功能   	: 读取一个转换值
* 输入          :
* 输出          : dat
************************************************************/
unsigned char PCF8591_RcvByte(unsigned char addr)
{  
  unsigned char dat;

  I2C_Start();          //启动总线
  I2C_Write(addr+1);      //发送器件地址
	if ( I2C_GetAck() )
	{
		I2C_Stop();
		return 1;
	}
	dat=I2C_Read();         //读取数据0

  I2C_PutAck(1);           //发送非应答信号
  I2C_Stop();           //结束总线
  return(dat);
}

	



