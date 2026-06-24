#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "file_util.h"
#include "microputer.h"

/**
 * Writes the instructions to file in the format:
 * @param output_file_name The name of the output file.
 * @param instructions An array of instructions to be written to the output file.
 * @param number_of_instructions The number of instructions in the instruction array.
 * @return 0 if the instructions were successfully written, else non-zero.
 */
int write_instructions_to_file(
    const char* output_file_name,
    const Instruction* instructions,
    const char* number_of_instructions

) {
    if (!instructions) {
        return -1;
    }

    FILE* file = fopen(output_file_name, "w");
    if (!file) {
        print_formatted_string_with_errno_string(
            "Failed to create or open output file '%s'",
            output_file_name
        );
        return -1;
    }

    // Write the instructions to the output file
    char current_address = 0;
    for (int i = 0; i < *number_of_instructions; i++) {
        const Instruction current_instruction = instructions[i];

        if (fprintf(file, "%hhu", current_address) < 0) {
            goto write_error;
        }
        switch (current_instruction.opcode) {
        case LDI:
            const LDI_Operands ldi_operands = current_instruction.ldi_operands;
            if (fprintf(file,
                        ": LDI R%hhu %hhu",
                        ldi_operands.reg,
                        ldi_operands.immediate_data) < 0
            ) {
                goto write_error;
            }
            break;
        case ADD:
            const ADD_Operands add_operands = current_instruction.add_operands;
            if (fprintf(file,
                        ": ADD R%hhu R%hhu R%hhu",
                        add_operands.reg1,
                        add_operands.reg2,
                        add_operands.destination_reg) < 0
            ) {
                goto write_error;
            }
            break;
        case AND:
            const AND_Operands and_operands = current_instruction.and_operands;
            if (fprintf(file,
                        ": AND R%hhu R%hhu R%hhu",
                        and_operands.reg1,
                        and_operands.reg2,
                        and_operands.destination_reg) < 0
            ) {
                goto write_error;
            }
            break;
        case OR:
            const OR_Operands or_operands = current_instruction.or_operands;
            if (fprintf(file,
                        ": OR R%hhu R%hhu R%hhu",
                        or_operands.reg1,
                        or_operands.reg2,
                        or_operands.destination_reg) < 0
            ) {
                goto write_error;
            }
            break;
        case XOR:
            const XOR_Operands xor_operands = current_instruction.xor_operands;
            if (fprintf(file,
                        ": XOR R%hhu R%hhu R%hhu",
                        xor_operands.reg1,
                        xor_operands.reg2,
                        xor_operands.destination_reg) < 0
            ) {
                goto write_error;
            }
            break;
        case PRT:
            const PRT_Operands prt_operands = current_instruction.prt_operands;
            if (fprintf(file,
                        ": PRT R%hhu",
                        prt_operands.reg) < 0
            ) {
                goto write_error;
            }
            break;
        case RDD:
            const RDD_Operands rdd_operands = current_instruction.rdd_operands;
            if (fprintf(file,
                        ": RDD R%hhu",
                        rdd_operands.reg) < 0
            ) {
                goto write_error;
            }
            break;
        case BLT:
            const BLT_Operands blt_operands = current_instruction.blt_operands;
            if (fprintf(file,
                        ": BLT R%hhu R%hhu %hhu",
                        blt_operands.reg_less_than,
                        blt_operands.reg_greater,
                        blt_operands.address) < 0
            ) {
                goto write_error;
            }
            break;
        default:
            print_formatted_string_with_errno_string(
                "Invalid opcode: '%d'",
                current_instruction.opcode
            );

            return -1;
        }
        if (fputs("\n", file) < 0) {
            goto write_error;
        }
        current_address += 2;
    }

    fclose(file);
    return 0;

write_error:
    fclose(file);
    print_formatted_string_with_errno_string(
        "Failed to write to output file '%s'",
        output_file_name
    );
    return -1;
}

/**
 * Usage:
 *     program [input_file] [output_file]
 *
 * Loads the input file as binary and reads the instructions in it.
 * The instructions must conform to the following format:
 *    Instruction Opcode Format                             Explanation
 *    LDI         000    000(3)|Ri(4)|Imm(8)|UNUSED(1)      Loads immediate data into register
 *    ADD         001    001(3)|Ri(4)|Rj(4)|Rk(4)|UNUSED(1) Adds Ri and Rj with result in Rk
 *    AND         010    010(3)|Ri(4)|Rj(4)|Rk(4)|UNUSED(1) ANDs Ri and Rj with result in Rk
 *    OR          011    011(3)|Ri(4)|Rj(4)|Rk(4)|UNUSED(1) ORs Ri and Rj with result in Rk
 *    XOR         100    100(3)|Ri(4)|Rj(4)|Rk(4)|UNUSED(1) XORs Ri and Rj with result in Rk
 *    PRT         101    101(3)|Ri(4)|UNUSED(9)             Prints Ri to standard output
 *    RDD         110    110(3)|Ri(4)|UNUSED(9)             Reads lower 8 bits from standard input into Ri,
 *                                                          clearing standard input in the process
 *    BLT         111    111(3)|Ri(4)|Rj(4)|Address(5)      Jumps to address if Ri is less than Rj.
 *                                                          Exception results if Address is not on word boundary
 *    The instructions must stored in the input file in big-endian format.
 *
 * Once read, the instructions will be run on a "microputer".
 *
 * Then the instructions will be written to the output file in the following format:
 *     [address]: [pneumonic] [arguments...]
 *     Each instruction will be on a new line.
 *     Arguments will be separated by spaces.
 *     Registers in the arguments will be in the form R# where # is the register number.
 *
 * @param argc Number of args
 * @param argv The args
 * @return 0 on success, or non-zero on error.
 */
int main(const int argc, const char* argv[]) {
    if (argc < 3) {
        printf("Usage: \nprogram [input_file] [output_file]\n");
    }

    // Set up the microputer and copy the program into memory
    const char* input_file = argv[1];
    Microputer microputer = (Microputer){
        .PC = 0,
        .registers = {0},
        .memory = {0}
    };
    char program_length = 0;
    int status = copy_program_into_memory(
        input_file,
        &program_length,
        microputer.memory
    );
    if (status) {
        goto cleanup;
    }

    // Fetch, decode and execute instructions
    while (microputer.PC < program_length * 2) {
        fetch_next_instruction(&microputer);
        Instruction instruction;
        status = decode_next_instruction(
            &microputer,
            &instruction
        );
        if (status) {
            goto cleanup;
        }
        status = execute_instruction(
            &microputer,
            &instruction
        );
        if (status) {
            goto cleanup;
        }
    }

    // Reset microputer and extract the instructions
    microputer.PC = 0;
    for (int i = 0; i < NUMBER_OF_REGISTERS; i++) {
        microputer.registers[i] = 0;
    }
    Instruction* instructions = malloc(sizeof(Instruction) * program_length);
    for (int i = 0; i < program_length; i++) {
        fetch_next_instruction(&microputer);

        Instruction instruction;
        status = decode_next_instruction(
            &microputer,
            &instruction
        );
        if (status) {
            goto cleanup;
        }
        instructions[i] = instruction;
    }

    // Write the instructions to the output file
    const char* output_file = argv[2];
    status = write_instructions_to_file(
        output_file,
        instructions,
        &program_length
    );
    if (status) {
        goto cleanup;
    }

    free(instructions);
    instructions = NULL;
    return 0;
cleanup:
    if (instructions) {
        free(instructions);
    }
    instructions = NULL;
    return -1;
}
