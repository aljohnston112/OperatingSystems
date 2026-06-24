#ifndef MICROPUTER_H
#define MICROPUTER_H

#include "instructions.h"

/**
 * The "microputer"
 */
typedef struct {
    unsigned short PC;
    unsigned short IR;
    unsigned char registers[NUMBER_OF_REGISTERS];
    unsigned char memory[MEMORY_SIZE];
} Microputer;

/**
 * Copies an input file with a microputer program into the given buffer.
 * @param input_file The input file to copy.
 * @param program_length The number of instructions loaded into the instruction buffer.
 * @param instruction_buffer The instructions loaded from the input file.
 * @return 0 if the copy was successful, else non-zero.
 */
int copy_program_into_memory(
    const char* input_file,
    char* program_length,
    unsigned char* instruction_buffer
);

/**
 * Loads the next instructions into IR and increments PC.
 * @param microputer The microputer to fetch the instruction for.
 */
void fetch_next_instruction(Microputer* microputer);

/**
 * Decodes the instruction in given microputer's IR.
 * @param microputer The microputer to decode the instruction for.
 * @param instruction The decoded instruction.
 * @return 0 if the decode was successful, else non-zero.
 */
int decode_next_instruction(
    const Microputer* microputer,
    Instruction* instruction
);

/**
 * Executes the given instruction on the given microputer.
 * @param microputer The microputer to run the given instruction on.
 * @param instruction The instruction to run on the given microputer.
 * @return 0 if the execution of the instruction was successful, else non-zero.
 */
int execute_instruction(
    Microputer* microputer,
    const Instruction* instruction
);

/**
 * Checks if the given register number corresponds to a valid register in the microputer.
 * @param register_number The register number to check the validity of.
 * @return 0 if the register number was valid, else non-zero.
 */
int validate_reg(const unsigned char* register_number);

/**
 * Validates a set of three register numbers
 * @param register_number_set The set of three register numbers to validate.
 * @return 0 if the register numbers were valid, else non-zero.
 */
int validate_register_set(
    const ThreeRegisterNumberSet* register_number_set
);

/**
 * Checks if the given address is a valid address for the microputer.
 * @param address The address to check the validity of.
 * @return 0 if the address was valid, else non-zero.
 */
int validate_address(const unsigned char* address);

/**
 * Executes an LDI instruction on the microputer.
 * @param microputer The microputer to run the instruction on.
 * @param ldi_operands The operands of the instruction.
 * @return 0 if the instruction execution was successful, else non-zero.
 */
int perform_ldi(
    Microputer* microputer,
    const LDI_Operands* ldi_operands
);

/**
 * Executes an ADD instruction on the microputer.
 * @param microputer The microputer to run the instruction on.
 * @param add_operands The operands of the instruction.
 * @return 0 if the instruction execution was successful, else non-zero.
 */
int perform_add(
    Microputer* microputer,
    const ADD_Operands* add_operands
);

/**
 * Executes an AND instruction on the microputer.
 * @param microputer The microputer to run the instruction on.
 * @param and_operands The operands of the instruction.
 * @return 0 if the instruction execution was successful, else non-zero.
 */
int perform_and(
    Microputer* microputer,
    const AND_Operands* and_operands
);

/**
 * Executes an OR instruction on the microputer.
 * @param microputer The microputer to run the instruction on.
 * @param or_operands The operands of the instruction.
 * @return 0 if the instruction execution was successful, else non-zero.
 */
int perform_or(
    Microputer* microputer,
    const OR_Operands* or_operands
);

/**
 * Executes an XOR instruction on the microputer.
 * @param microputer The microputer to run the instruction on.
 * @param xor_operands The operands of the instruction.
 * @return 0 if the instruction execution was successful, else non-zero.
 */
int perform_xor(
    Microputer* microputer,
    const XOR_Operands* xor_operands
);

/**
 * Executes an PRT instruction on the microputer.
 * @param microputer The microputer to run the instruction on.
 * @param prt_operands The operands of the instruction.
 * @return 0 if the instruction execution was successful, else non-zero.
 */
int perform_prt(
    const Microputer* microputer,
    const PRT_Operands* prt_operands
);

/**
 * Executes an RDD instruction on the microputer.
 * @param microputer The microputer to run the instruction on.
 * @param rdd_operands The operands of the instruction.
 * @return 0 if the instruction execution was successful, else non-zero.
 */
int perform_rdd(
    Microputer* microputer,
    const RDD_Operands* rdd_operands
);

/**
 * Executes an BLT instruction on the microputer.
 * @param microputer The microputer to run the instruction on.
 * @param blt_operands The operands of the instruction.
 * @return 0 if the instruction execution was successful, else non-zero.
 */
int perform_blt(
    Microputer* microputer,
    const BLT_Operands* blt_operands
);

#endif //MICROPUTER_H