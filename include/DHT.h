
struct string_node{
    unsigned index;                  //Standard-Huffman-encoded 01 string for maximum length of 16
    unsigned char symbol;       //real symbol (1 Byte) for the string above
    struct string_node* next;
};
typedef struct string_node strnode;
struct Huffmandatanode{
    unsigned max_index;
    unsigned min_index;
    unsigned valnum;
    strnode* first_strnode;
};
typedef struct Huffmandatanode HData;
typedef HData  HTable [17]; //zero-index value for sum
extern HTable HTables[4];

void Create_HTable(int id_type);
void Fill_HTable(int id_type);
unsigned char GetHuffValue(int id,int type);
