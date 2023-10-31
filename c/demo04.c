/* 
功能：超声波测距实验。
功能模块：HC-SR04，测距范围：2cm to 450cm
数码管显示：xxx.x，单位：cm
计算公式如下：
s = v*t/2 = (340m/s)*t(s)/2 = (340um/us)*t(us)/2 = (0.34mm/us)*t(us)/2 = (0.034cm/us)*t(us)/2;;
s(cm) = t(us)*0.017(cm/us).
t is the received Echo high level time from the UltracsonicModule HC-SR04,
it messured by T0 timer, t=(12/11.0592)us*(TH0,TL0), initial (TH0,TL0)=0x00 00
s(cm) =0.0184*(TH0,TL0), (TH0,TL0)max = 24456 for s =450cm
UltracsonicModule HC-SR04 VCC(+5V) connect to VCC;
Gnd connct to GND;
Trig connect to P3.3;
Echo connect to P3.2.
超声波测距范例
数码管显示测距次数（小于255次，超出从0继续计数）和测距结果（单位：cm）
编制：电子科技大学实验中心2022年6月
*/
#include <reg52.h>

unsigned int start=0;
unsigned int end=0;
sbit LED1 = P1^0;
sbit BUZZER = P2^3;
sbit Echo = P3^2;
sbit Trig = P3^3;
#define LED_seg P0
#define LED_dig P0
unsigned char DispBuf[8];
unsigned int a[3]={0,0,0};
unsigned int j=0;
unsigned int sec = 0;
unsigned int didi = 0;
unsigned int didi0 = 0;
sbit SS = P2^6;
sbit CS = P2^7;
sbit KEY1 = P3^4;
sbit KEY2 = P3^5;
bit timer_start_flag1 = 0;
bit timer_start_flag2 = 0;
bit flag_1s = 0;
bit Counter_overflag = 0;
bit Echo_Over = 0;
unsigned char cnt = 0;
unsigned int Range = 0;
unsigned int Range1 = 0;
unsigned long Echo_time = 0;
unsigned int dis = 125;
sbit PWM_IN1 = P1^4;
sbit PWM_IN2 = P1^5;
sbit PWM_IN3 = P1^6;
sbit PWM_IN4 = P1^7;
sbit PWM_EN1 = P1^2;
sbit PWM_EN2 = P1^3;
#define SPEED_MAX 20
unsigned char Speed_L = 0;
unsigned char Speed_R = 0;
unsigned char Speed_L_R = 0;
unsigned char Speed_R_R = 0;
code unsigned char Tab[] = {
    0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,
    0x7F,0x6F,0x77,0x7C,0x39,0x5E,0x79,0x71
};

void EX0INTSVC() interrupt 0 {
    TR0 = 0;
    Echo_time = TH0 * 256 + TL0;
    TH0 = 0;
    TL0 = 0;
    Echo_Over = 1;
    EX0 = 0;
}

void T0INTSVC() interrupt 1 {
    TR0 = 0;
    Counter_overflag = 1;
    Echo_Over = 1;
    EX0 = 0;
}

void T1INTSVC() interrupt 3 {
    code unsigned char com[] = {0x80,0x40,0x20,0x10,0x08,0x04,0x02,0x01};
    static unsigned char n = 0;
    static unsigned int counter_1ms = 0;
    static unsigned int counter_1ms1 = 0;
    static unsigned int counter_1ms0 = 0;
    static unsigned char t = 0;
    static unsigned int short_time = 0;
    static unsigned int short_time0 = 0;

    TR1 = 0;
    TH1 = 0xFC;
    TL1 = 0x66;
    TR1 = 1;
    P0 = 0xFF;
    CS = 1;
    CS = 0;
    P0 = DispBuf[n];
    SS = 1;
    SS = 0;
    P0 = ~com[n];
    CS = 1;
    CS = 0;
    n++;
    n &= 0x07;

    counter_1ms ++;
    if(counter_1ms == 200) {
        counter_1ms = 0;
        flag_1s = 1;
    }
    if(start&!end) {
        counter_1ms1 ++;
        if(counter_1ms1 == 100) {
            counter_1ms1 = 0;
            sec ++;
            if(didi) {
                (short_time > 4) ? (short_time=0,LED1=1,BUZZER=1) : ((++short_time <= 10) ? (LED1 = 0,BUZZER=0) : (LED1 = 1,BUZZER=1));
            } else {
                LED1=1,BUZZER=1;
            }
            DispBuf[0] = Tab[sec % 10];
            DispBuf[1] = Tab[sec / 10 % 10] | 0x80;
            DispBuf[2] = Tab[sec / 100];
        }
        t++;
        if ( t >= SPEED_MAX ) {
            t = 0;
        }
        if ( t < Speed_L ) {
            PWM_IN2 = 1;
        } else {
            PWM_IN2 = 0;
        }
        if ( t < Speed_R ) {
            PWM_IN3 = 1;
        } else {
            PWM_IN3 = 0;
        }
        if ( t < Speed_L_R ) {
            PWM_IN1 = 1;
        } else {
            PWM_IN1 = 0;
        }
        if ( t < Speed_R_R ) {
            PWM_IN4 = 1;
        } else {
            PWM_IN4 = 0;
        }
    } else {
        if(didi0) {
            BUZZER=1;
            counter_1ms0++;
            if(counter_1ms0 == 100)
                BUZZER=0;
        }
        if(end) {
            (short_time0 >= 4) ? (short_time0=0) : ((++short_time <= 10) ? (DispBuf[0] = Tab[sec % 10], DispBuf[1] = Tab[sec / 10 % 10] | 0x80, DispBuf[2] = Tab[sec / 100]) : (DispClear()));
        } else {
            DispClear();
        }
    }
}

void DispClear() {
    unsigned char i;
    for ( i=0; i<8; i++ ) {
        DispBuf[i] = 0x00;
    }
}

unsigned char KeyScan() {
    unsigned char k = '\0';
    if ( KEY1 == 0 ) k = '+';
