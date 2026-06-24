#ifndef INSTRUCTIONS_H
#define INSTRUCTIONS_H

#define WORD_SIZE 2
#define INSTRUCTION_SIZE 2
#define REGISTER_SIZE 1
#define NUMBER_OF_REGISTERS 16
#define MEMORY_SIZE 32

#define OPCODE_SHIFT 13
#define OPCODE_MASK 0b111 << OPCODE_SHIFT

#define REGISTER_MASK 0b1111
#define FIRST_REGISTER_SHIFT 9
#define FIRST_REGISTER_MASK REGISTER_MASK << FIRST_REGISTER_SHIFT

#define SECOND_REGISTER_SHIFT 5
#define SECOND_REGISTER_MASK REGISTER_MASK << SECOND_REGISTER_SHIFT

#define THIRD_REGISTER_SHIFT 1
#define THIRD_REGISTER_MASK REGISTER_MASK << THIRD_REGISTER_SHIFT

#define IMMEDIATE_SHIFT 1
#define IMMEDIATE_MASK 0b11111111 << IMMEDIATE_SHIFT

#define ADDRESS_SHIFT 0
#define ADDRESS_MASK 0b11111 << ADDRESS_SHIFT

/**
 * The opcodes of the microputer.
 */
typedef enum {
    LDI = 0,
    ADD = 1,
    AND = 2,
    OR = 3,
    XOR = 4,
    PRT = 5,
    RDD = 6,
    BLT = 7
} Opcode;

/**
 * A register and immediate value.
 * Operands of the LDI instruction.
 */
typedef struct {
    unsigned char reg;
    unsigned char immediate_data;
} LDI_Operands;

/**
 * A set of three registers.
 * Operands of the ADD, AND, OR, XOR and instructions.
 */
typedef struct {
    unsigned char reg1;
    unsigned char reg2;
    unsigned char destination_reg;
} ADD_Operands, AND_Operands, OR_Operands, XOR_Operands, ThreeRegisterNumberSet;

/**
 * A single register.
 * Operand of the PRT and RDD instructions.
 */
typedef struct {
    unsigned char reg;
} PRT_Operands, RDD_Operands;

/**
 * A set of three registers.
 * Operands of the BLT instruction.
 */
typedef struct {
    unsigned char reg_less_than;
    unsigned char reg_greater;
    unsigned char address;
} BLT_Operands;

/**
 * A microputer instruction.
 * Contains the opcode and the operands.
 */
typedef struct {
    Opcode opcode;
    union {
        LDI_Operands ldi_operands;
        ADD_Operands add_operands;
        AND_Operands and_operands;
        OR_Operands or_operands;
        XOR_Operands xor_operands;
        PRT_Operands prt_operands;
        RDD_Operands rdd_operands;
        BLT_Operands blt_operands;
        // Add more operands if needed
    };
} Instruction;

#endif //INSTRUCTIONS_H
