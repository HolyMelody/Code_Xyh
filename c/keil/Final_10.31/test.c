#include <stdio.h>
#include <stdlib.h>
#include <time.h>
//	让Range1变成一个随机数，一直在变化，取值随机，引入一个随机头函数

unsigned int Range=0;
unsigned int  Timer_Count(unsigned int Range1);

int main()
{

    srand((unsigned)time(NULL));
    unsigned int Range1=0;
    unsigned int range1[10]={0};
    for (int i=0;i<10;i++)
    {
    Range1=rand()%100;
    range1[i]=Range1;
    //printf("%d\n", Range1);
    printf("%d\n", Timer_Count(Range1));
    }
    //输出Range1[]的值
    for (int i=0;i<10;i++)
    {
    printf("%d,", range1[i]);
    }
    return 0;
}

unsigned int  Timer_Count(unsigned int Range1)		
{
	static unsigned	int a[5]={0};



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
