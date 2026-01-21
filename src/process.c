
#include "JPEG.h"
#include "process.h"
#include "SCAN.h"
#include "DQT.h"

//process sequence: dequantization-IDCT... (-de_zigzag-up_sampling-YCrCb_RGB in output)
//process sequence: dequantization-IDCT... (-de_zigzag-up_sampling-YCrCb_RGB in output)
void Process_Data(){
    if(debug)printf("Processing Data...\n");
    deQ_IDCT();
}

void deQ_IDCT(){
    int i,j;
    for(i=0;i<target.components_num;i++){
        for(j=0;j<target.unit_xn[i]*target.unit_yn[i];j++){
            int qid=target.compnents_data[i].q_id;
            //printf("Processing component:%d seq:%d\n",i,j);
            
            straight_mul_array(RGB_dec_data[i].data_array[j],touch_QTable(qid,8)->qtable);
            
            inverse_zigzag(RGB_dec_data[i].data_array[j]);
            
            //IDCT
            IDCT(RGB_dec_data[i].data_array[j]);
        }
    }
}
void straight_mul_array(int array1[64],int array2[64]){
    int i;
    for(i=0;i<64;i++){
        array1[i]*=array2[i];
    }
    
}   
void IDCT(int array[64]){
    //Make IDCT transform matrix
    //n->x,y: x=n%8,y=n/8
    //x,y->n:n=y*8+x
    int x,y;
    double M[64],A[64],T[64];
    for(y=0;y<8;y++){
        for(x=0;x<8;x++){
            if(y!=0)M[y*8+x]=(0.5*cos(y*(2*x+1.)*PI/16.));
            else M[x]=1/(sqrt(8));
        }
    }
    for(y=0;y<8;y++)
        for(x=0;x<8;x++)
            A[y*8+x]=(double)array[y*8+x];
    //calculate T=A*M
    int k;
    for(y=0;y<8;y++)
        for(x=0;x<8;x++){ 
            T[y*8+x]=0;
            for(k=0;k<8;k++)T[y*8+x]+=A[y*8+k]*M[k*8+x];
        }
    //calculate A=M^t*T
    for(y=0;y<8;y++)
        for(x=0;x<8;x++){
            A[y*8+x]=0;
            for(k=0;k<8;k++)A[y*8+x]+=M[k*8+y]*T[k*8+x];
        }
    //send value back to array
    for(y=0;y<8;y++){
        for(x=0;x<8;x++){
            array[y*8+x]=(int)round(A[y*8+x])+128;  //Note: alter the range from [-128,127] to [0,255]
        }
    }
}