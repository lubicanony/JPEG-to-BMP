#include "JPEG.h"
#include "SCAN.h"
#include "DHT.h"

void baseline_Scan(){
    //NOTE:
    //If the scan is baseline, its spectrum type must be DC_AC mixed
    //The only thing disturbing is whether the scan is interleaved or not
    if(debug)printf("Starting baseline scan...\n");
    int mcu_xi=0,mcu_yi=0;
    int prev_dc_val[3]={0};
    int DRI_reset_count=0;
    int DRI_reset_val=0;
    for(mcu_yi=0;mcu_yi<cur_scan.mcu_yn;mcu_yi++){
        for(mcu_xi=0;mcu_xi<cur_scan.mcu_xn;mcu_xi++){
            scan_one_base_MCU(mcu_xi,mcu_yi,prev_dc_val);
            DRI_reset_count++;
            if(target.DRI_interval!=NO_DRI&&DRI_reset_count==cur_scan.DRI_interval){
                DRI_reset_count=0;
                DRI_reset_val=(DRI_reset_val+1)%8;
                unsigned char c[2];
                get_bit(CLEAR);
                c[0]=ReadRawBytes();
                c[1]=ReadRawBytes();
                if(c[0]!=0xFF||c[1]!=RST0+DRI_reset_val){
                    printf("ERROR:expect RST%d tag at %x, the file is broken.\n",DRI_reset_val,cur_pos);
                    exit(0);
                }
            }
        }
        //printf("line %d scanned.\n",mcu_yi);
    }
        
    //Data scan complete
}
void scan_one_base_MCU(int x_mcu,int y_mcu,int prev_dc[3]){
    //static int prev_dc_val=0;
    int i,j;
    //printf("Scanning MCU (%d,%d)...\n",x_mcu,y_mcu);
    for(i=0;i<cur_scan.color_num;i++){
        for(j=0;j<cur_scan.MCU_number_x[i]*cur_scan.MCU_number_y[i];j++){
            //The current data_unit's x&y is: 
            int x_unit=x_mcu*cur_scan.MCU_number_x[i]+j%cur_scan.MCU_number_x[i];
            int y_unit=y_mcu*cur_scan.MCU_number_y[i]+j/cur_scan.MCU_number_x[i];

            scan_one_base_unit(x_unit,y_unit,cur_scan.scan_data[i].col_id,prev_dc);
        }
    }
}
void scan_one_base_unit(int x_u,int y_u,int col_id,int prev_dc[3]){
    //First,Read DC value
    //printf("Scaning data unit:id=%d,x_u=%d,y_u=%d\n",col_id,x_u,y_u);
    int bit_depth=(int)GetHuffValue(search_col_scan_data(col_id).DC_HuffTable_id,DC);
    int dc_diff=read_VLI_codes(bit_depth);
    int xline=target.unit_xn[col_id-1];
    if(x_u<target.unit_xn[col_id-1]&&y_u<target.unit_yn[col_id-1]){
        RGB_dec_data[col_id-1].data_array[y_u*xline+x_u][0]=prev_dc[col_id-1]+dc_diff;
    }
    prev_dc[col_id-1]+=dc_diff;  //update prev_dc for next dc, even if this is a fake one
    int i=1,isEOB=0,ac_val;
    while(i<64){
        
        if(isEOB){
            if(x_u<target.unit_xn[col_id-1]&&y_u<target.unit_yn[col_id-1]){
                RGB_dec_data[col_id-1].data_array[y_u*xline+x_u][i]=0;
            }
            i++; 
            continue;
        }
        //fprintf(logs,"x_u=%d,y_u=%d,col=%d,at i=%d:huff=",x_u,y_u,col_id,i);
        unsigned read_byte=GetHuffValue(search_col_scan_data(col_id).AC_HuffTable_id,AC);

        

        int omit_zero_num=(read_byte&0XF0)>>4;
        //Omit zeros
        if(omit_zero_num!=0){
            int j;
            //printf("NOTE:omit zeros here:%d\n",omit_zero_num);
            for(j=0;j<omit_zero_num;j++){
                if(x_u<target.unit_xn[col_id-1]&&y_u<target.unit_yn[col_id-1]){
                    RGB_dec_data[col_id-1].data_array[y_u*xline+x_u][i]=0;
                }
                i++;
            }
        }
        bit_depth=(read_byte&0X0F);
        if(bit_depth==0){
            if(omit_zero_num==0xF){//0XF0(ZRL) detected
                RGB_dec_data[col_id-1].data_array[y_u*xline+x_u][i]=0;
                i++;
                continue;
            } 
            else if(omit_zero_num==0x0){    //0x00(EOB) detected
                isEOB=1;
                //printf("NOTE:EOB found\n");
                continue;
            }else{
                printf("ERROR:EOB run not supported in baseline mode at %x.\n",cur_pos);
                exit(0);
            }
        }else {
            ac_val=read_VLI_codes(bit_depth);
            if(x_u<target.unit_xn[col_id-1]&&y_u<target.unit_yn[col_id-1]){
                RGB_dec_data[col_id-1].data_array[y_u*xline+x_u][i]=ac_val;
            }
        }
        i++;
    }
    //print_array(RGB_dec_data[col_id-1].data_array[y_u*xline+x_u]);
}

