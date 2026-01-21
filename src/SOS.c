#include "JPEG.h"
#include "SCAN.h"
#include "DHT.h"
scan cur_scan;

//Central part of this program
//Before calling SOS we should init the Scan Info

int SOS_Handler(){
    int len=ReadRawBytes()<<8;
    len+=ReadRawBytes();    //Read two Bytes of Length of this block(including the two Bytes itself)
    if(debug)printf("Entering SOS Block.Block length:%x\n",len);
    len-=2;                 //Remove the 2 Bytes describing length
    cur_scan.color_num=(int)ReadRawBytes();
    int i,ids;
    for(i=0;i<cur_scan.color_num;i++){
        cur_scan.scan_data[i].col_id=(int)ReadRawBytes();
        ids=(int)ReadRawBytes();
        cur_scan.scan_data[i].DC_HuffTable_id=(short)((ids&0xF0)>>4);
        cur_scan.scan_data[i].AC_HuffTable_id=(short)(ids&0x0F);
    }
    cur_scan.specture_start=(int)ReadRawBytes();
    cur_scan.specture_end=(int)ReadRawBytes();
    ids=(int)ReadRawBytes();
    cur_scan.prev_suc_aprx=(short)((ids&0xF0)>>4);
    cur_scan.cur_suc_aprx=(short)(ids&0x0F);
    if(len!=4+cur_scan.color_num*2){
        printf("ERROR:Questionable SOS block length at %x.\n",cur_pos);
        return 1;
    }
    //Read end, fill the basic infos
    cur_scan.is_pro=target.SOF_types;
    cur_scan.is_inter=(cur_scan.color_num==1)?0:1;
    int maxh=0,maxv=0;
    for(i=0;i<cur_scan.color_num;i++){
        int cur_id=cur_scan.scan_data[i].col_id;
        //Still, id start from 1
        maxh=(maxh>target.compnents_data[cur_id-1].h_sampling)?maxh : 
            target.compnents_data[cur_id-1].h_sampling;
        maxv=(maxv>target.compnents_data[cur_id-1].v_sampling)?maxv : 
            target.compnents_data[cur_id-1].v_sampling;
        //Initialize MCU components' unit number
        if(cur_scan.is_inter){
            cur_scan.MCU_number_x[cur_id-1]=target.compnents_data[cur_id-1].h_sampling;
            cur_scan.MCU_number_y[cur_id-1]=target.compnents_data[cur_id-1].v_sampling;
        }else {cur_scan.MCU_number_x[cur_id-1]=1;cur_scan.MCU_number_y[cur_id-1]=1;}
        
    }
    cur_scan.max_h_sampling=maxh;
    cur_scan.max_v_sampling=maxv;
    if(cur_scan.is_inter){
        cur_scan.mcu_xn=(target.width+cur_scan.max_h_sampling*8-1)/(cur_scan.max_h_sampling*8);
        cur_scan.mcu_yn=(target.height+cur_scan.max_v_sampling*8-1)/(cur_scan.max_v_sampling*8);
    }else{
        cur_scan.mcu_xn=target.unit_xn[cur_scan.scan_data[0].col_id-1];
        cur_scan.mcu_yn=target.unit_yn[cur_scan.scan_data[0].col_id-1];
    }
    

    cur_scan.DRI_interval=target.DRI_interval;
    //Init spectrum type
    if(cur_scan.specture_start!=0)cur_scan.spectrum_type=AC;
    else if(cur_scan.specture_end==0)cur_scan.spectrum_type=DC;
    else cur_scan.spectrum_type=DC_AC;

    //Print basic Info
    if(debug){
        printf("---SCAN INFO: MCUX=%d,MCUY=%d,components_num=%d(at0x%x)\n",cur_scan.mcu_xn,cur_scan.mcu_yn,cur_scan.color_num,cur_pos);
        if(cur_scan.is_inter==0){
            printf("Non-interleaved scan,col-id=%d\n",cur_scan.scan_data[0].col_id);
        }
        if(cur_scan.is_pro==2){
            printf("Progressive Scan:spectrum %d-%d,suc_aprx:0x%x\n",cur_scan.specture_start,cur_scan.specture_end,ids);
            printf("Scan type=%d,Hufftable_id:",cur_scan.spectrum_type);
            if(cur_scan.spectrum_type==DC){
                printf("%d\n",cur_scan.scan_data[0].DC_HuffTable_id);
            }else{
                printf("%d\n",cur_scan.scan_data[0].AC_HuffTable_id);
            }
        }
        if(target.DRI_interval!=NO_DRI){
            printf("Current DRI intervals=%d\n",target.DRI_interval);
        }
    }
    
    /* SCAN START */
    if(cur_scan.is_pro==0)baseline_Scan();
    else progressive_Scan();

    get_bit(CLEAR);
    return 0;
}

int read_VLI_codes(int bit_depth){
    int ans=0,bit;
    if(bit_depth==0){
        return 0;
    }
    int sign=get_bit(NOT_CLEAR);
    bit_depth--;
    ans+=1;ans=ans<<1;
    while(bit_depth>0){
        bit=get_bit(NOT_CLEAR);
        if(sign==0)bit=(bit==1)?0:1;
        ans+=bit;
        ans=ans<<1;
        bit_depth--;
    }
    ans=ans>>1;
    if(sign==0)ans=-ans;
    return ans;
}


//So upsetting the scan_data sequence is, so i write this
col_scan_data search_col_scan_data(int col_id){
    int i;
    col_scan_data ans={-1,0,0};
    for(i=0;i<cur_scan.color_num;i++){
        if(cur_scan.scan_data[i].col_id==col_id){
            ans=cur_scan.scan_data[i];
            break;
        }
    }
    return ans;
}

int read_unsigned_VLI_codes(int bit_depth){
    int ans=0,bit;
    if(bit_depth==0){
        return 0;
    }
    while(bit_depth>0){
        bit=get_bit(NOT_CLEAR);
        ans+=bit;
        ans=ans<<1;
        bit_depth--;
    }
    ans=ans>>1;
    return ans;
}