//JPEG scan info
#define DC 0
#define AC 1
#define DC_AC 2

#define FIRST_DC 0
#define FIRST_AC 1
#define REFINED_DC 2
#define REFINED_AC 3

//Define component info for scanning in SOS block
struct color_scan_info{
    int col_id;
    short DC_HuffTable_id;
    short AC_HuffTable_id;
};
typedef struct color_scan_info col_scan_data;

struct SCAN{
    int color_num;  //number of color in this scan
    /*
        Note: If there are more than 1 color components in this scan, then the scan is 
        called interleaved scan. Various color components are scaned together in a data
        chunk consisting of a few data units(8 * 8 pixels),which is called Minimal Coded
        Unit(MCU).The MCU's size depends on maximum sampling index of horizental and ver-
        tical direction.The scan sequence is from left to right,top to bottom of each co-
        mponent's data unit,and by the sequence of color id(For example,Y(id=0) to Cb(id=1)
         to Cr(id=2)).  
    */
    col_scan_data scan_data[3]; //Scan data for each color
    //This program can only deal with maximum components of 3

    //The follows are for progressive JPEG scanning
    int specture_start; //Start of scan specture
    int specture_end;   //End of scan specture
    short prev_suc_aprx;//previous successive approximation index
    short cur_suc_aprx; //current successive approximation index

    //follows for better function:
    int is_pro;             //is progressive? 2:0
    int is_inter;           //is interleaved? 1:0 (that is, does this scan have multiple color to read)
    int spectrum_type;      //AC,DC? DC=0,AC=1,DC&AC=2
    int max_h_sampling;     //maximum horizental sampling (used for MCU size)
    int max_v_sampling;     //maximum vertical sampling (used for MCU size)
    int mcu_xn;             //Number of x-axis MCU
    int mcu_yn;             //Number of y-axis MCU
    int DRI_interval;       //DRI intervals of this scan
    int MCU_number_x[3];       //How many MCU each component in this scan have in x direction (sequence of color id)
    int MCU_number_y[3];       //How many MCU each component in this scan have in y direction (sequence of color id)
    //Note: there'll be less than 10 data units in one MCU (-- itu-t81)


};
typedef struct SCAN scan;

extern scan cur_scan;

void baseline_Scan();
void scan_one_base_MCU(int x_mcu,int y_mcu,int prev_dc[3]);
void scan_one_base_unit(int x_u,int y_u,int col_id,int prev_dc[3]);
int read_VLI_codes(int bit_depth);
col_scan_data search_col_scan_data(int col_id);


void progressive_Scan();
void first_DC_scan(int x_mcu,int y_mcu,int prev_dc[3]);
void fscan_one_DCunit(int x_u,int y_u,int col_id,int prev_dc[3]);
void refined_DC_scan(int x_mcu,int y_mcu);
void rscan_one_DCunit(int x_u,int y_u,int col_id);
void first_AC_scan(int x_mcu,int y_mcu,int* EOB_run);
int read_unsigned_VLI_codes(int bit_depth);
void refined_AC_scan(int x_mcu,int y_mcu,int* EOB_run);
void refineAC(int* coef,int suc_aprx);
