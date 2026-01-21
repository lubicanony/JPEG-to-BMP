#include "JPEG.h"
int DRI_Handler(){
    int len=ReadRawBytes()<<8;
    len+=ReadRawBytes();    //Read two Bytes of Length of this block(including the two Bytes itself)
    if(debug)printf("Entering DRI Block.Block length:%x\n",len);
    if(len!=4){
        printf("ERROR:DRI block length error(at %x).\n",cur_pos);
        return 1;
    }
    len=(int)ReadRawBytes()<<8;
    len+=(int)ReadRawBytes();
    target.DRI_interval=len;
    return 0;
}