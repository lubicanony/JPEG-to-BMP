#include "JPEG.h"
#include "DHT.h"

/* 
    NOTE:
    1.Normally, there'll be only 4 Trees for maximum, enough for:
    DC luminance
    AC luminance
    DC chrominance
    AC chrominance
    That's enough for most of the situation.
    However, the trees can be overwrite before different scans, which means 
    a DHT block can take the lead before a SOS scan block to redefine the
    Huff Tree used. This often occurs in a progressive encoded JPEG.
    For this program,we create an array of 4 length to store the HuffmanTrees.
    0,1->DC(id=0,1) 2,3->AC(id=0,1)
    2.The DHT structure is:

    LENGTH + (16_bit_depth_symbol_sum + symbol_of_standard_HTable)*

    Which means that multiple Huff Lists can be defined in 1 DHT block.
    
    The [16_bit_depth_symbol_sum] is 16 data,which indicates how many symbols
    there are encoded in each of the bit depth of Huff Codes.
    The [symbol_of_standard_HTable] is the symbol defined in Huff List ,of 
    which length is the sum of 16 data ahead.
*/
HTable HTables[4];
int DHT_Handler(){
    int len=ReadRawBytes()<<8;
    len+=ReadRawBytes();    //Read two Bytes of Length of this block(including the two Bytes itself)
    if(debug)printf("Entering DHT Block.Block length:%x\n",len);
    len-=2;                 //Remove the 2 Bytes describing length
    while(len>0){
        unsigned char c=ReadRawBytes();
        len--;
        //Parsing id & precision
        unsigned id=c&0b1111;
        unsigned type=(unsigned)(c&0b11110000)>>4;  //AC(=1) or DC(=0)
        int id_type=type*2+id;
        if(id_type > 3){
            printf("ERROR:Sorry, too many Huffman Tables.\n");
            printf("This program can only handle 4 Huffman Tables for maximum.(at %x)\n",cur_pos);
            return 1;
        }
        len -=16;
        if(len<0){
            printf("ERROR:Questionable Huffman table length.(at %x)\n",cur_pos);
            return 1;
        }
        Create_HTable(id_type);
        len-=HTables[id_type][0].valnum;
        if(len<0){
            printf("ERROR:Questionable Huffman table length.(at %x)\n",cur_pos);
            return 1;
        }
        Fill_HTable(id_type);
        if(len==0)return 0; //Huff table received,normal exit
    }
    return 1;
}
void Create_HTable(int id_type){
    unsigned cur_index=0;
    int i;
    unsigned char n;

    //Reset sum value number
    HTables[id_type][0].valnum=0;

    for(i=1;i<=16;i++){
        //Clear previous table (if exists)
        if(HTables[id_type][i].first_strnode!=NULL){
            strnode *p=HTables[id_type][i].first_strnode,*pre;
            while(p!=NULL){
                pre=p;
                p=p->next;
                free(pre);
            }
            HTables[id_type][i].first_strnode=NULL;
        }
        n=ReadRawBytes();
        HTables[id_type][i].valnum=n;
        HTables[id_type][i].min_index=cur_index;
        cur_index+=(unsigned)n;
        if(n!=0)HTables[id_type][i].max_index=cur_index-1;
        else HTables[id_type][i].max_index=cur_index;   
        //maybe it's confusing, but cur_index-1 may be -1 and our type is unsigned
        //So we have to add a fix
        cur_index=cur_index<<1;
        HTables[id_type][0].valnum+=n;  //update value number
    }
    return;
}
void Fill_HTable(int id_type){
    unsigned char symbol;
    unsigned len=HTables[id_type][0].valnum,i=1,local_len;
    while(len>0){
        strnode *p,*pre=NULL;
        local_len=HTables[id_type][i].valnum;
        int index=HTables[id_type][i].min_index;
        while(local_len>0){
            
            symbol=ReadRawBytes();
            len--;
            local_len--;
            p=(strnode*)malloc(sizeof(strnode));
            p->next=NULL;
            if(pre==NULL){
                HTables[id_type][i].first_strnode=p;
            }else pre->next=p;
            pre=p;
            p->symbol=symbol;
            p->index=index;
            index++;
        }
        i++;
    }
}
unsigned char GetHuffValue(int id,int type){
    int id_type=type*2+id;
    //Get next Huffman Value from input stream
    if(id_type>3){
        printf("ERROR:WRONG huff_table visit in scan(wrong id:%d).\n",id_type);
        exit(0);
    }
    int bit_depth;
    unsigned index=0;
    for(bit_depth=1;bit_depth<=16;bit_depth++){
        //update index
        index+=get_bit(NOT_CLEAR);
        if (HTables[id_type][bit_depth].valnum==0){
            index=index<<1;
            continue;
        }
        if(index>HTables[id_type][bit_depth].max_index){
            index=index<<1;
            continue;
        }
        //Found suitable bit depth
        int seek=index-HTables[id_type][bit_depth].min_index;
        strnode *p=HTables[id_type][bit_depth].first_strnode;
        while(seek>0){
            p=p->next;
            seek--;
        }
        
        //fprintf(logs,"%d\n",p->symbol);
        return p->symbol;
    }
    //If the loop breaks,we didn't find this value
    //ERROR
    printf("ERROR:Huff value not found at %x,current index:%x,id_type=%x\n",cur_pos,index,id_type);
    {
        printf("---EMERGENCY OUTPUT---\n");
        Process_Data();
        Output_BMP();
    }
    exit(1);
    return 1;
}
