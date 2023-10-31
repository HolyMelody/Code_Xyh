
int main()
{
    unsigned char  P2=0;
    unsigned char  P3=0;
    unsigned char  P4=0;  
    unsigned char LED_dig[]={P2,P3,P4};
    unsigned char com[]={111,101,100,110,011,001,000,010};
    LED_dig[1]=com[0];
}