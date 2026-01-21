#include "JPEG.h"
dec_data RGB_dec_data[3];
int SOF_Handler(int type){
    int len=(int)(ReadRawBytes()<<8);
    len+=(int)ReadRawBytes();    //Read two Bytes of Length of this block(including the two Bytes itself)
    if(debug)printf("Entering SOF Block.Block length:%x\n",len);
    len-=2;                 //Remove the 2 Bytes describing length
    int prec=(int)ReadRawBytes();
    target.precision=prec;
    if(prec!=8){
        printf("ERROR:Sorry, this program can only deal with data precision of 8.(at %x)\n",cur_pos);
        return 1;
    }
    int height,width,comp_num;
    height=(int)(ReadRawBytes()<<8);
    height+=(int)ReadRawBytes();
    width=(int)(ReadRawBytes()<<8);
    width+=(int)ReadRawBytes();
    comp_num=(int)ReadRawBytes();
    target.height=height;target.width=width;target.components_num=comp_num;
    if(comp_num>3){
        printf("ERROR:Sorry, this program do not support CMYK (Too many color components: %d)(at %x)\n",comp_num,cur_pos);
        return 1;
    }
    len-=6;
    if(len!=comp_num*3){
        printf("ERROR:Questionable SOF block length.(at %x)",cur_pos);
        return 1;
    }
    int i,id,s;
    for(i=1;i<=comp_num;i++){
        id=(int)ReadRawBytes();
        s=(int)ReadRawBytes();
        //Note: id always start from 1
        target.compnents_data[id-1].h_sampling=(s&0xF0)>>4;
        target.compnents_data[id-1].v_sampling=(s&0x0F);
        target.compnents_data[id-1].q_id=(int)ReadRawBytes();
        target.max_h_sampling=(target.max_h_sampling<target.compnents_data[id-1].h_sampling)?
            target.compnents_data[id-1].h_sampling:target.max_h_sampling;
        target.max_v_sampling=(target.max_v_sampling<target.compnents_data[id-1].v_sampling)?
            target.compnents_data[id-1].v_sampling:target.max_v_sampling;
    }
    //For better decoding:
    target.SOF_types=type;
    for(i=0;i<comp_num;i++){
        target.unit_xn[i]=
            (((target.width*target.compnents_data[i].h_sampling+target.max_h_sampling-1)/target.max_h_sampling)+7)/8;
        target.unit_yn[i]=
            (((target.height*target.compnents_data[i].v_sampling+target.max_v_sampling-1)/target.max_v_sampling)+7)/8;
        //RGB_dec_data[i].id=i+1;
        RGB_dec_data[i].data_array=(int**)malloc(sizeof(int*)*target.unit_xn[i]*target.unit_yn[i]);
        //RGB_dec_data[i].dc_data_array=(int*)malloc(sizeof(int*)*target.unit_xn[i]*target.unit_yn[i]);
        int j;
        for(j=0;j<target.unit_xn[i]*target.unit_yn[i];j++){
            RGB_dec_data[i].data_array[j]=(int*)malloc(sizeof(int)*64);  
        }
    }
    if(debug)printf("Current pic_size:width=%dpix,height=%dpix\n",target.width,target.height);


    return 0;
}