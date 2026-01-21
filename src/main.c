#include "JPEG.h"

extern int optind;
extern int optopt;


FILE* input;
FILE* output;
int debug = 0;

int cur_pos=0;  //Record position for Debugging
jpeg target;

int main(int argc,char *argv[]){
    int opt;
    char *input_path = NULL;
    char *output_path = NULL;

    while ((opt = getopt(argc, argv, "d")) != -1) {
        switch (opt) {
            case 'd':
                debug = 1;
                break;
            case '?':
                // Unknown opts
                fprintf(stderr, "ERROR: Unknown options used as %c\n", optopt);
                return 1;
            default:
                fprintf(stderr, "Usage: %s [-d] <INPUT_PATH> <OUTPUT_PATH>\n", argv[0]);
                return 1;
        }
    }
    
    if (optind + 2 != argc) {
        fprintf(stderr, "ERROR: I/O path required\n");
        fprintf(stderr, "Usage: %s [-d] <INPUT_PATH> <OUTPUT_PATH>\n", argv[0]);
        return 1;
    }
    
    input_path = argv[optind];
    output_path = argv[optind + 1];
    
    if (strlen(input_path) == 0 || strlen(output_path) == 0) {
        fprintf(stderr, "ERROR: I/O path both required\n");
        return 1;
    }

    input=fopen(input_path,"rb");
    if(input==NULL){
        printf("ERROR:Sorry, input file do not exist.\n");
        return 1;
    }
    output=fopen(output_path,"wb");
    if(output==NULL){
        printf("ERROR:Failed to create output file.\n");
    }

    Init_jpeg();

    jpeg_decoder();
    
    printf("Targeted jpeg file (at %s) has been successfully transformed to bmp file (at %s) \n",input_path,output_path);
    printf("Thank you...\n");
    return 0;
}