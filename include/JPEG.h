#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include<math.h>
#include <string.h>
/*
#include "DHT.h"
#include "DQT.h"
#include "output.h"
#include "process.h"
#include "SCAN.h"
*/
/* Tags definition */

#define SOI 0xFFD8
#define APP0 0xFFE0
#define DQT 0xFFDB
#define DHT 0xFFC4
#define SOF0 0xFFC0
#define SOF2 0xFFC2
#define SOS 0xFFDA
#define DRI 0xFFDD
#define RST0 0xFFD0
#define COM 0xFFFE
#define EOI 0xFFD9

#define PI 3.14159265358979323846

#define NOT_CLEAR 0
#define CLEAR 1

#define NO_DRI -1
/* Basic JPEG data */

//Define component info types in SOF block
struct color_Components{
    //Color id (Y=1,Cr=2,Cb=3 .etc)
    int h_sampling; //Horizental sampling for this component
    int v_sampling; //Vertical sampling
    int q_id;       //Quantization table id
};
typedef struct color_Components col_data;



//JPEG basic info
struct JPEG{
    int height; //pixels
    int width;  //pixels
    //int size;   //pixels

    unsigned precision;  //bits of each data sample
    //This program can only deal with precision of 8
    int components_num; //How many color components this image have (1~3)
    col_data compnents_data[3]; //Color components data (NOTE: it may not be the col_id sequence, so when using it, confirm the col_id)
    //This program can only deal with maximum components of 3

    //The follows are just good for decoding ,rather than defined in SOF
    int SOF_types;  //baseline(SOF0)=0 or progressive(SOF2)=2
    int DRI_interval;   //After this number will there be a RST tag in the scan bitstream.
                        //If DRI not_defined,it'll be -1
    int max_h_sampling; //Max horizental sampling value
    int max_v_sampling; //Max vertical sampling value
    int unit_xn[3];     //How many data unit there are in x direction, in the sequence of col_id(-1)
    int unit_yn[3];     //same as above in y direction

};
typedef struct JPEG jpeg;

struct decode_data{
    int** data_array;
};
typedef struct decode_data dec_data;
extern dec_data RGB_dec_data[3];




unsigned char ReadRawBytes();
unsigned int get_bit(int is_clear);

void jpeg_decoder();

void Init_jpeg();

int DQT_Handler();
int DHT_Handler();
int SOF_Handler(int type);
int SOS_Handler();
int DRI_Handler();
void Skip_Blocks();

void Process_Data();

void Output_BMP();

extern FILE* input;
extern FILE* output;
extern int debug;

extern int cur_pos;

extern jpeg target;