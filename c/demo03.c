#include <stdio.h>


int main()
{
	int Range=0x04;
	int dis=0x05;
	int a[]={1,2};
	if(Range<=dis+5&Range>=dis-5)
		printf("%x\n",(Range<=dis+5&Range>=dis-5)==Range<=dis+5&&Range>=dis-5);
	else(printf("no,Range is not in the dis\n"));
	printf("%d",a[2]);
	return 0;
}