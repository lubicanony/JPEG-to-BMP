#include "JPEG.h"
#include "DQT.h"

QTable* QThead=NULL;    //Quantization Table chains

int DQT_Handler(){
    int len=ReadRawBytes()<<8;
    len+=ReadRawBytes();    //Read two Bytes of Length of this block(including the two Bytes itself)
    if(debug)printf("Entering DQT Block.Block length:%x\n",len);
    len-=2;                 //Remove the 2 Bytes describing length
    
    //NOTE: The JPEG standard itu-181 allows multiple Quantization Table defined in this scope
    //Thus the length tell whether you reach the end or not
    //Though in most of the time there'll be only one Table in one DQT blocks
    while(len > 0){
        unsigned char c=ReadRawBytes();
        len--;
        //Parsing id & precision
        unsigned id=c&0b1111;
        unsigned prec=8*(((unsigned)(c&0b11110000)>>4)+1);  //0 - prec=8;1 - prec=16
        if(prec!=8){
            printf("Error:Sorry, this program can only deal with data precision of 8, \n");
            printf("or an error occurred when parsing length data(at %x).\n",cur_pos);
            return 1;
        }
        len-=64;
        if(len<0){
            printf("ERROR:Questionable quantization table length(at %x).\n",cur_pos);
            return 1;
        }
        QTable* cur_table=touch_QTable(id,prec);
        write_QTable(cur_table);
        if(len==0)return 0; //quantization table received,normal exit
    }
    return 1;
}

QTable* touch_QTable(unsigned id,unsigned prec){
    QTable *p=QThead,*pre;
    
    while(p!=NULL){
        if(p->id==id)return p;
        pre=p;
        p=p->next;
    }
    //id not found,create new QTable
    p=(QTable*)malloc(sizeof(QTable));
    p->id=id;
    p->precision=prec;
    p->next=NULL;
    if(QThead==NULL)QThead=p;   //initiallize QThead
    else pre->next=p;
    return p;
}
void write_QTable(QTable *p){
    int i;
    for(i=0;i<64;i++){
        p->qtable[i]=(int)ReadRawBytes();
    }
}