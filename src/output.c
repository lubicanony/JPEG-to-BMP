#include "JPEG.h"
#include "output.h"
void Output_BMP(){
    if(debug)printf("Calculation finished.Starting output...\n");
    write_bmp_head();
    int i;
    for(i=target.height-1;i>=0;i--)
        output_line(i);
}
void write_bmp_head(){
    unsigned char str[54]={0};
    str[0x0]=0x42;
    str[0x1]=0x4d;
    unsigned size=(unsigned)(((target.width+3)/4)*4*target.height)*3+54;
    str[0x2]=(unsigned char)(size&0xFF);
    str[0x3]=(unsigned char)((size&0xFF00)>>8);
    str[0x4]=(unsigned char)((size&0xFF0000)>>16);
    str[0x5]=(unsigned char)((size&0xFF000000)>>24);
    str[0xa]=0x36;
    str[0xe]=0x28;

    str[0x12]=(unsigned char)((unsigned)target.width&0xFF);
    str[0x13]=(unsigned char)(((unsigned)target.width&0xFF00)>>8);
    str[0x14]=(unsigned char)(((unsigned)target.width&0xFF0000)>>16);
    str[0x15]=(unsigned char)(((unsigned)target.width&0xFF000000)>>24);

    str[0x16]=(unsigned char)((unsigned)target.height&0xFF);
    str[0x17]=(unsigned char)(((unsigned)target.height&0xFF00)>>8);
    str[0x18]=(unsigned char)(((unsigned)target.height&0xFF0000)>>16);
    str[0x19]=(unsigned char)(((unsigned)target.height&0xFF000000)>>24);

    str[0x1a]=1;
    str[0x1c]=0x18;
    fwrite(str,54,1,output);
}
void output_line(int row){
    //printf("Outputing line %d\n",row);
    int count=0;
    int col,pixel[3];
    unsigned char pix[3];
    for(col=0;col<target.width;col++){
        get_pixel_YUW(col,row,pixel);
        YUW2RGB(pixel);
        pix[0]=(unsigned char)pixel[2];
        pix[1]=(unsigned char)pixel[1];
        pix[2]=(unsigned char)pixel[0];
        fwrite(pix,3,1,output);
        count+=3;
    }
    int i;
    if(count%4==0)return;
    //4-byte align
    for(i=0;i<4-(count%4);i++){
        //printf("!\n");
        fwrite("\0",1,1,output);
    }
}

void get_pixel_YUW(int x,int y,int pixel[3]){
    int i,x_sample,y_sample;
    pixel[0]=0;pixel[1]=0;pixel[2]=0;
    for(i=0;i<target.components_num;i++){
        x_sample=((x*target.compnents_data[i].h_sampling)/target.max_h_sampling);
        y_sample=((y*target.compnents_data[i].v_sampling)/target.max_v_sampling);
        int x_u=(x_sample)/8;
        int y_u=(y_sample)/8;
        int xline=target.unit_xn[i];
        pixel[i]=RGB_dec_data[i].data_array[y_u*xline+x_u][(x_sample%8)+(y_sample%8)*8];
        //printf("t\n");
    }
}

void YUW2RGB(int pixel[3]){
    int a[3]={0},i;
    for(i=0;i<3;i++)a[i]=pixel[i];
    pixel[0]=(int)round(a[0]+1.402*(a[2]-128));
    pixel[1]=(int)round(a[0]-0.34414*(a[1]-128)-0.71414*(a[2]-128));
    pixel[2]=(int)round(a[0]+1.772*(a[1]-128));
    for(i=0;i<3;i++){
        if(pixel[i]>255)pixel[i]=255;
        if(pixel[i]<0)pixel[i]=0;
    }
}
void inverse_zigzag(int a[64]){
    int i,c[64];
    for(i=0;i<64;i++)c[i]=a[i];
    a[0]=c[0];
    a[1]=c[1];
    a[2]=c[5];
    a[3]=c[6];
    a[4]=c[14];
    a[5]=c[15];
    a[6]=c[27];
    a[7]=c[28];
    a[8]=c[2];
    a[9]=c[4];
    a[10]=c[7];
    a[11]=c[13];
    a[12]=c[16];
    a[13]=c[26];
    a[14]=c[29];
    a[15]=c[42];
    a[16]=c[3];
    a[17]=c[8];
    a[18]=c[12];
    a[19]=c[17];
    a[20]=c[25];
    a[21]=c[30];
    a[22]=c[41];
    a[23]=c[43];
    a[24]=c[9];
    a[25]=c[11];
    a[26]=c[18];
    a[27]=c[24];
    a[28]=c[31];
    a[29]=c[40];
    a[30]=c[44];
    a[31]=c[53];
    a[32]=c[10];
    a[33]=c[19];
    a[34]=c[23];
    a[35]=c[32];
    a[36]=c[39];
    a[37]=c[45];
    a[38]=c[52];
    a[39]=c[54];
    a[40]=c[20];
    a[41]=c[22];
    a[42]=c[33];
    a[43]=c[38];
    a[44]=c[46];
    a[45]=c[51];
    a[46]=c[55];
    a[47]=c[60];
    a[48]=c[21];
    a[49]=c[34];
    a[50]=c[37];
    a[51]=c[47];
    a[52]=c[50];
    a[53]=c[56];
    a[54]=c[59];
    a[55]=c[61];
    a[56]=c[35];
    a[57]=c[36];
    a[58]=c[48];
    a[59]=c[49];
    a[60]=c[57];
    a[61]=c[58];
    a[62]=c[62];
    a[63]=c[63];
}