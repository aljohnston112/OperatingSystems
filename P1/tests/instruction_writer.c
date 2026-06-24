#include <stdio.h>

#include "instruction_writer.h"

#include "../file_util.h"
#include "../instructions.h"

/**
 * Writes a short in big endian format to the given file.
 * @param file The file to write the short to
 * @param number The number to write to the file.
 * @return 0 if the write was successful, else -1.
 */
int write_short_big_endian(
    FILE* file,
    const unsigned short number
) {
    const unsigned char first_byte = (number >> 8) & 0b11111111;
    const unsigned char second_byte = number & 0b11111111;

    unsigned char buffer[2];
    buffer[0] = first_byte;
    buffer[1] = second_byte;
    if (fwrite(buffer, 1, sizeof(buffer), file) != sizeof(buffer)) {
        print_error_with_errno_string("Failed to write short to given file");
        return -1;    }
    return 0;
}

int write_ldi(
    FILE* file,
    const unsigned char reg_number,
    const unsigned char immediate
) {
    const unsigned short binary_instruction = (0b000 << OPCODE_SHIFT) |
        ((reg_number & REGISTER_MASK) << FIRST_REGISTER_SHIFT) |
        (immediate << IMMEDIATE_SHIFT);
    return write_short_big_endian(file, binary_instruction);
}

unsigned short get_register_set_binary(
    const unsigned char reg1,
    const unsigned char reg2,
    const unsigned char reg3
) {
    return (((reg1 & REGISTER_MASK) << FIRST_REGISTER_SHIFT) |
        ((reg2 & REGISTER_MASK) << SECOND_REGISTER_SHIFT) |
        ((reg3 & REGISTER_MASK) << THIRD_REGISTER_SHIFT));
}

int write_add(
    FILE* file,
    const unsigned char reg1,
    const unsigned char reg2,
    const unsigned char reg3
) {
    const unsigned short binary_instruction = (0b001 << OPCODE_SHIFT) |
        get_register_set_binary(reg1, reg2, reg3);
    return write_short_big_endian(file, binary_instruction);
}

int write_and(
    FILE* file,
    const unsigned char reg1,
    const unsigned char reg2,
    const unsigned char reg3
) {
    const unsigned short binary_instruction = (0b010 << OPCODE_SHIFT) |
        get_register_set_binary(reg1, reg2, reg3);
    return write_short_big_endian(file, binary_instruction);
}


int write_or(
    FILE* file,
    const unsigned char reg1,
    const unsigned char reg2,
    const unsigned char reg3
) {
    const unsigned short binary_instruction = (0b011 << OPCODE_SHIFT) |
        get_register_set_binary(reg1, reg2, reg3);
    return write_short_big_endian(file, binary_instruction);
}

int write_xor(
    FILE* file,
    const unsigned char reg1,
    const unsigned char reg2,
    const unsigned char reg3
) {
    const unsigned short binary_instruction = (0b100 << OPCODE_SHIFT) |
        get_register_set_binary(reg1, reg2, reg3);
    return write_short_big_endian(file, binary_instruction);
}

int write_prt(
    FILE* file,
    const unsigned char reg_number
) {
    const unsigned short binary_instruction = (0b101 << OPCODE_SHIFT) |
        ((reg_number & REGISTER_MASK) << FIRST_REGISTER_SHIFT);
    return write_short_big_endian(file, binary_instruction);
}

int write_rdd(
    FILE* file,
    const unsigned char reg_number
) {
    const unsigned short binary_instruction = (0b110 << OPCODE_SHIFT) |
        ((reg_number & REGISTER_MASK) << FIRST_REGISTER_SHIFT);
    return write_short_big_endian(file, binary_instruction);
}

int write_blt(
    FILE* file,
    const unsigned char reg_less_than,
    const unsigned char reg_greater_than,
    const unsigned char address
) {
    const unsigned short binary_instruction = (0b111 << OPCODE_SHIFT) |
        ((reg_less_than & REGISTER_MASK) << FIRST_REGISTER_SHIFT) |
        ((reg_greater_than & REGISTER_MASK) << SECOND_REGISTER_SHIFT) |
        ((address & 0b11111) << ADDRESS_SHIFT);
    return write_short_big_endian(file, binary_instruction);
}
