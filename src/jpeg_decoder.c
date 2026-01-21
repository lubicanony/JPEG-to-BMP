#include "JPEG.h" 
#include "DHT.h"

void jpeg_decoder(){
    int cur_state=0;
    unsigned char c;
    while(1){
        switch(cur_state){
            case 0://the state of start/one block finished
            c=ReadRawBytes();
            //printf("current c:0x%x\n",c);
            if((int)c!=0xFF){
                printf("WARNING:non-conformant data at %x, expect a tag.\n",cur_pos);
                while((int)(c=ReadRawBytes())!=0xFF);
                if(debug)printf("NOTE:Current tag at %x\n",cur_pos);
            }
            cur_state=(0xFF<<8)+(int)ReadRawBytes();
            break;

            case SOI:
            //Nothing to do with
            cur_state=0;
            break;

            case COM:
            //Just comments,skip
            Skip_Blocks();
            cur_state=0;
            break;

            case DQT:
            //Load in the quantization Table
            cur_state=DQT_Handler();
            break;

            case DHT:
            //Load in the Huff Table
            cur_state=DHT_Handler();
            break;

            case SOF0:
            //Basic Informations for baseline JPEG
            cur_state=SOF_Handler(0);
            break;

            case SOF2:
            //Basic Informations for progressive JPEG
            cur_state=SOF_Handler(2);
            break;

            case DRI:
            //Restart Intervals are defined, be aware!
            cur_state=DRI_Handler();
            break;

            case SOS:
            //Start scanning! This may be triggered for a few times
            cur_state=SOS_Handler();
            break;

            case EOI:
            //Finally Finished...
            cur_state=-1;
            break;

            default:
            //Tags we don't support,or an ERROR occurred...
            if(cur_state>=APP0&&cur_state<=APP0+15){
                //Thumbnails(APP0) or self-defined data by applications,skip
                if(debug)printf("Note:APP%x detected,skip.\n",cur_state-APP0);
                Skip_Blocks();
            }else{
                if((cur_state&0xFF)==0){  //Data 0xFF 0x00 shouldn't be here
                    printf("ERROR:non-conformant data at %x\n",cur_pos);    
                    return;
                }else{
                    //Unknown tags, we don't know what it means,skip with warns
                    printf("WARNING:Unknown tag %x detected,skip.\n",cur_state);
                    Skip_Blocks();
                }
            }
            cur_state=0;
            break;
        }
        if(cur_state==1){
            printf("Error detected, Program Terminate.\n");
            return;
        }else if(cur_state==-1){
            if(debug)printf("Reached end of the JPEG.Read Finished\n");
            break;
        }
    }
    //All scan complete, now process the data
    Process_Data();
    //Output the RGB bitmap
    Output_BMP();
}

unsigned char ReadRawBytes(){
    unsigned char c;
    int is_suc;
    is_suc=fread(&c,1,1,input);
    if(is_suc==0){
        printf("ERROR:Failed to fetch byte at %x.\n",cur_pos);
        exit(0);
    }
    cur_pos++;  //Update position for debugging
    return c;
}

unsigned int get_bit(int is_clear){
    static unsigned buf[8]={0};
    static int pos=8;  //Always point to unused buf bits(0~pos)
    unsigned char input,nextByte;
    if(is_clear){
        pos=8;
        return 0;
    }
    //printf("Get one bit.\n");
    if(pos==8){
        //buf empty,load byte
        input=ReadRawBytes();
        if(input==0xFF){
            nextByte=ReadRawBytes();
            if(nextByte!=0x00){
                printf("ERROR:Tag appears in wrong place at %x\n",cur_pos);
                exit(1);
            }
        }
        int i;
        for(i=7;i>=0;i--){
            buf[i]=(unsigned)input%2;
            input=input>>1;
        }
        pos=0;
    }
    pos++;
    
    return buf[pos-1];
}

void Skip_Blocks(){
    int len=ReadRawBytes()<<8;
    len+=ReadRawBytes();  //Read two Bytes of Length of this block(including the two Bytes itself)
    //Note: JPEG is big endian encoded
    while(len>2){
        ReadRawBytes();
        len--;
    }
    return;
}
void Init_jpeg(){
    target.height=0;
    target.width=0;
    target.components_num=0;
    target.DRI_interval=NO_DRI;
    target.SOF_types=-1;
    target.precision=0;
    target.max_h_sampling=0;
    target.max_v_sampling=0;
    //Init hufftables
    int i,j;
    for(i=0;i<3;i++){
        for(j=1;j<=16;j++){
            HTables[i][j].first_strnode=NULL;
            HTables[i][j].valnum=0;
        }
    }
}