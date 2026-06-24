#ifndef INSTRUCTION_WRITER_H
#define INSTRUCTION_WRITER_H
#include <stdio.h>

int write_short_big_endian(
    FILE* file,
    unsigned short number
);

int write_ldi(
    FILE* file,
    unsigned char reg_number,
    unsigned char immediate
);

unsigned short get_register_set_binary(
    unsigned char reg1,
    unsigned char reg2,
    unsigned char reg3
);

int write_add(
    FILE* file,
    unsigned char reg1,
    unsigned char reg2,
    unsigned char reg3
);

int write_and(
    FILE* file,
    unsigned char reg1,
    unsigned char reg2,
    unsigned char reg3
);


int write_or(
    FILE* file,
    unsigned char reg1,
    unsigned char reg2,
    unsigned char reg3
);

int write_xor(
    FILE* file,
    unsigned char reg1,
    unsigned char reg2,
    unsigned char reg3
);

int write_prt(
    FILE* file,
    unsigned char reg_number
);

int write_rdd(
    FILE* file,
    unsigned char reg_number
);

int write_blt(
    FILE* file,
    unsigned char reg_less_than,
    unsigned char reg_greater_than,
    unsigned char address
);

#endif //INSTRUCTION_WRITER_H
