#include "JPEG.h"
#include "SCAN.h"
#include "DHT.h"


void progressive_Scan(){
    if(debug)printf("Starting progressive Scan...\n");
    int is_refined_scan=(cur_scan.prev_suc_aprx==0)?0:1;
    if(cur_scan.spectrum_type==2){
        printf("ERROR:progressive scan should not have both DC and AC coefficients(at %x)\n",cur_pos);
        exit(0);
    }
    if((is_refined_scan)&&(cur_scan.prev_suc_aprx-cur_scan.cur_suc_aprx!=1)){
        printf("ERROR: ABUSE of using successive approximation(at %x)\n",cur_pos);
        exit(0);
    }
    int type=is_refined_scan*2+cur_scan.spectrum_type;

    int mcu_xi=0,mcu_yi=0;

    int DRI_reset_count=0;
    int DRI_reset_val=0;

    int prev_dc_val[3]={0};
    int EOB_run=0;

    for(mcu_yi=0;mcu_yi<cur_scan.mcu_yn;mcu_yi++){
        for(mcu_xi=0;mcu_xi<cur_scan.mcu_xn;mcu_xi++){

            switch (type)
            {
            case FIRST_DC:
                first_DC_scan(mcu_xi,mcu_yi,prev_dc_val);
                break;

            case FIRST_AC:
                first_AC_scan(mcu_xi,mcu_yi,&EOB_run);
                break;

            case REFINED_DC:
                refined_DC_scan(mcu_xi,mcu_yi);
                break;

            case REFINED_AC:
                refined_AC_scan(mcu_xi,mcu_yi,&EOB_run);
                break;

            default:
                printf("ERROR:unexpected type.\n");
                exit(0);
                break;
            }
            DRI_reset_count++;
            if(target.DRI_interval!=NO_DRI&&DRI_reset_count==cur_scan.DRI_interval){
                DRI_reset_count=0;
                unsigned char c[2];
                get_bit(CLEAR);
                c[0]=ReadRawBytes();
                c[1]=ReadRawBytes();
                prev_dc_val[0]=0;prev_dc_val[1]=0;prev_dc_val[2]=0;
                EOB_run=0;
                if((int)c[0]!=0xFF||(int)c[1]!=0xD0+DRI_reset_val){
                    printf("ERROR:expect RST%d tag at %x, the file is broken.\n",DRI_reset_val,cur_pos);
                    printf("[0]=0x%x,[1]=0x%x\n",c[0],c[1]);
                    exit(0);
                }
                DRI_reset_val=(DRI_reset_val+1)%8;
            }
        }
        //printf("line %d scanned.\n",mcu_yi);
    }
    return;
}
void first_DC_scan(int x_mcu,int y_mcu,int prev_dc[3]){
    //The DC scan is interleaf-permitting
    int i,j;
    //printf("Scanning MCU (%d,%d) DC value(first scan)...\n",x_mcu,y_mcu);
    for(i=0;i<cur_scan.color_num;i++){
        for(j=0;j<cur_scan.MCU_number_x[i]*cur_scan.MCU_number_y[i];j++){
            //The current data_unit's x&y is: 
            int x_unit=x_mcu*cur_scan.MCU_number_x[i]+j%cur_scan.MCU_number_x[i];
            int y_unit=y_mcu*cur_scan.MCU_number_y[i]+j/cur_scan.MCU_number_x[i];

            fscan_one_DCunit(x_unit,y_unit,cur_scan.scan_data[i].col_id,prev_dc);
        }
    }
}
void fscan_one_DCunit(int x_u,int y_u,int col_id,int prev_dc[3]){
    //Nearly identical to the baseline, but now there's only one data
    int bit_depth=(int)GetHuffValue(search_col_scan_data(col_id).DC_HuffTable_id,DC);
    int dc_diff=read_VLI_codes(bit_depth);
    int xline=target.unit_xn[col_id-1];
    if(x_u<target.unit_xn[col_id-1]&&y_u<target.unit_yn[col_id-1]){
        //The only difference from baseline decoding is to leftshift current successive approximation value
        RGB_dec_data[col_id-1].data_array[y_u*xline+x_u][0]=(prev_dc[col_id-1]+dc_diff)<<cur_scan.cur_suc_aprx;
    }
    prev_dc[col_id-1]+=dc_diff;  //update prev_dc for next dc, even if this MCU is a fake one
}
void refined_DC_scan(int x_mcu,int y_mcu){
    int i,j;
    //printf("Scanning MCU (%d,%d) DC value(refined aprx=%d)...\n",x_mcu,y_mcu,cur_scan.cur_suc_aprx);
    for(i=0;i<cur_scan.color_num;i++){
        for(j=0;j<cur_scan.MCU_number_x[i]*cur_scan.MCU_number_y[i];j++){
            //The current data_unit's x&y is: 
            int x_unit=x_mcu*cur_scan.MCU_number_x[i]+j%cur_scan.MCU_number_x[i];
            int y_unit=y_mcu*cur_scan.MCU_number_y[i]+j/cur_scan.MCU_number_x[i];

            rscan_one_DCunit(x_unit,y_unit,i+1);
        }
    }
}
void rscan_one_DCunit(int x_u,int y_u,int col_id){
    //Refined DC scan just read 1 bit per data unit's DC coefficient
    //as the cur_suc_aprx bit's refined data
    unsigned int bit=get_bit(NOT_CLEAR);
    int xline=target.unit_xn[col_id-1];
    if(x_u<target.unit_xn[col_id-1]&&y_u<target.unit_yn[col_id-1])
        RGB_dec_data[col_id-1].data_array[y_u*xline+x_u][0]=
            RGB_dec_data[col_id-1].data_array[y_u*xline+x_u][0]|(bit<<cur_scan.cur_suc_aprx);
}


void first_AC_scan(int x_mcu,int y_mcu,int* EOB_run){
    if(cur_scan.is_inter==1){
        printf("ERROR: AC scan in progressives mode shouldn't be interleaved(at %x)\n",cur_pos);
        exit(0);
    }
    //The scan must be non-interleaved, so the x_mcu is x_u
    int col_id=cur_scan.scan_data[0].col_id,x_u=x_mcu,y_u=y_mcu;
    int xline=target.unit_xn[col_id-1];
    int i=cur_scan.specture_start;
    int isEOB=0;
    if(*EOB_run!=0){
        isEOB=1;
        (*EOB_run)--;
    }
    while(i<=cur_scan.specture_end){
        int ac_val;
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
        int bit_depth=(read_byte&0X0F);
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
                //EOB RUN detected
                
                isEOB=1;
                *EOB_run=(1<<omit_zero_num)+read_unsigned_VLI_codes(omit_zero_num)-1;   //minus 1 'cause running over this block
                //printf("NOTE:EOB run detected=%d\n",(*EOB_run)+1);
                continue;
            }
        }else {
            ac_val=read_VLI_codes(bit_depth);
            if(x_u<target.unit_xn[col_id-1]&&y_u<target.unit_yn[col_id-1]){
                RGB_dec_data[col_id-1].data_array[y_u*xline+x_u][i]=(ac_val<<cur_scan.cur_suc_aprx);
            }
        }
        i++;
    }
}



void refined_AC_scan(int x_mcu,int y_mcu,int* EOB_run){
    //Most sophisticated and confusing part of progressive decoding
    if(cur_scan.is_inter==1){
        printf("ERROR: AC scan in progressives mode shouldn't be interleaved(at %x)\n",cur_pos);
        exit(0);
    }
    //The scan must be non-interleaved, so the x_mcu is x_u, same to y either.
    int col_id=cur_scan.scan_data[0].col_id,x_u=x_mcu,y_u=y_mcu;
    int xline=target.unit_xn[col_id-1];
    int i=cur_scan.specture_start;
    while(i<=cur_scan.specture_end){
        if(*EOB_run>0){
            //EOB_RUN is not 0
            //Thus skip every 0 coefs, but still refine coefs that are not 0
            while(i<=cur_scan.specture_end){
                //if there is a fake data unit, nothing will be refined
                if(x_u<target.unit_xn[col_id-1]&&y_u<target.unit_yn[col_id-1]&&
                    RGB_dec_data[col_id-1].data_array[y_u*xline+x_u][i]!=0){
                    refineAC(&(RGB_dec_data[col_id-1].data_array[y_u*xline+x_u][i]),cur_scan.cur_suc_aprx);
                }
                i++;
            }
            *EOB_run=*EOB_run-1;
            return;
        }
        if(x_u>=target.unit_xn[col_id-1]||y_u>=target.unit_yn[col_id-1]){
            //Not EOB? This is ridiculous
            printf("ERROR:Refined AC Data on fake data units,WTF\n");
            exit(0);
        }
        //Use huffman table and start zero skip
        unsigned val=(unsigned)GetHuffValue(search_col_scan_data(col_id).AC_HuffTable_id,AC);
        int lobits=val & 0x0F;      //can only be 1 or 0
        int hibits=(val&0xF0)>>4;   //zero skip num
        //if lobits is 1, a 0 coef will be refined
        if(lobits == 1){
            int extra_bit = get_bit(NOT_CLEAR);  //The next bit is the sign bit
            while(hibits > 0 || RGB_dec_data[col_id-1].data_array[y_u*xline+x_u][i] != 0){
                if(RGB_dec_data[col_id-1].data_array[y_u*xline+x_u][i] != 0){
                    //During zero skip we refine every non-zero coefs
                    refineAC(&(RGB_dec_data[col_id-1].data_array[y_u*xline+x_u][i]),cur_scan.cur_suc_aprx);
                }else{
                    //Found one 0 coef, zero skip num decreases
                    hibits = hibits - 1;
                }
                i = i + 1;
            }
            //Now i should point to a zero coef to be refined:
            
            if (extra_bit != 0)
                RGB_dec_data[col_id-1].data_array[y_u*xline+x_u][i] = 1 << cur_scan.cur_suc_aprx;
            else
                RGB_dec_data[col_id-1].data_array[y_u*xline+x_u][i] = -(1 << cur_scan.cur_suc_aprx);
            i = i + 1;
            
            if(i>cur_scan.specture_end+1){
                printf("ERROR:Mistrustful zero run(with correction)!!! i=%d\n",i);
                exit(0);
            }
                
        }else if(lobits==0){
            if(hibits == 0xF){
                //val=0xF0,to skip 16 zeros
                while (hibits >= 0){
                    if (RGB_dec_data[col_id-1].data_array[y_u*xline+x_u][i] != 0) {
                        refineAC(&(RGB_dec_data[col_id-1].data_array[y_u*xline+x_u][i]),cur_scan.cur_suc_aprx);
                    }else{
                        hibits = hibits - 1;
                    }
                    i=i+1;
                }

            }else{
                //val=0x00~0xE0,which represents EOB run
                
                *EOB_run = (1 << hibits) + read_unsigned_VLI_codes(hibits);
                //printf("EOB Run Detected =%d\n",*EOB_run);
            }
            if(i>cur_scan.specture_end+1){
                printf("ERROR:Mistrustful zero run(non-correction))!!!\n");
                exit(0);
            }
        }else{
            printf("ERROR: refining bit can only be 0 or 1 (at %x)\n",cur_pos);
            exit(0);
        }
    }
}


void refineAC(int* coef,int suc_aprx){
    //only when refine coef that isn't 0
    if(*coef==0)return;
    int bits=get_bit(NOT_CLEAR);
    if(*coef>0){
        if(bits!=0){
            *coef=*coef+(1<<suc_aprx);
        }
    }else if(*coef<0){
        if(bits!=0){
            *coef=*coef+(-(1<<suc_aprx));
        }
    }
}