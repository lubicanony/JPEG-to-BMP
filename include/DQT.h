

struct quantization_table{
    unsigned id;
    unsigned precision;
    //This program can only deal with precision of 8
    int qtable[64];
    struct quantization_table* next;
};
typedef struct quantization_table QTable;

extern QTable* QThead;


QTable* touch_QTable(unsigned id,unsigned prec);
void write_QTable(QTable *p);
