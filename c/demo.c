#include <stdio.h>

int main()
{
int short_time=0;
while(1)
{
if(++short_time>=10)
break;
}
printf("short_time=%d\n",short_time);
return 0;
}