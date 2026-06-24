#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "microputer.h"

#include "file_util.h"

void fetch_next_instruction(Microputer* microputer) {
    microputer->IR = ((microputer->memory[microputer->PC] << 8) | microputer->memory[microputer->PC + 1]);
    microputer->PC += INSTRUCTION_SIZE;
}

int validate_reg(const unsigned char* register_number) {
    if (*register_number > NUMBER_OF_REGISTERS) {
        fprintf(
            stderr,
            "Invalid register number '%hhu'\nRegister number must be between 0 and %hhu\n",
            *register_number,
            NUMBER_OF_REGISTERS
        );
        return -1;
    }
    return 0;
}

int validate_register_set(
    const ThreeRegisterNumberSet* register_number_set
) {
    int status = validate_reg(&register_number_set->reg1);
    if (status) {
        return -1;
    }
    status = validate_reg(&register_number_set->reg2);
    if (status) {
        return -1;
    }
    status = validate_reg(&register_number_set->destination_reg);
    if (status) {
        return -1;
    }
    return 0;
}

int validate_address(const unsigned char* address) {
    if (*address % WORD_SIZE != 0) {
        fprintf(
            stderr,
            "Invalid address '%hhu'\nRegister number must be on word boundary '%hhu'\n",
            *address,
            WORD_SIZE
        );
        return -1;
    }
    return 0;
}

int copy_program_into_memory(
    const char* input_file,
    char* program_length,
    unsigned char* instruction_buffer
) {
    // Open the input file
    FILE* file = fopen(input_file, "rb");
    if (!file) {
        fprintf(
            stderr,
            "Failed to open input file '%s': %s\n",
            input_file,
            strerror(errno)
        );
        goto cleanup;
    }

    // Get the size of the file
    if (fseek(file, 0, SEEK_END) == -1) {
        fprintf(
            stderr,
            "Error reading input file '%s' size : %s\n",
            input_file,
            strerror(errno)
        );
        goto cleanup;
    }
    const long input_size = ftell(file);
    if (input_size < 0) {
        fprintf(
            stderr,
            "Error reading input file '%s' size\n",
            input_file
        );
        goto cleanup;
    }

    // Make sure the file fits into the microputer
    if (input_size > MEMORY_SIZE) {
        fprintf(
            stderr,
            "Input file '%s' is greater than %i bytes\n",
            input_file,
            MEMORY_SIZE
        );
        goto cleanup;
    }

    // Make sure the instructions are word aligned
    if (input_size % INSTRUCTION_SIZE != 0) {
        fprintf(
            stderr,
            "Input file '%s' has an invalid program : Unaligned instruction; "
            "all instructions must be 2 bytes on a 2 byte boundary.\n",
            input_file
        );
        goto cleanup;
    }

    // Read the file into the buffer
    if (fseek(file, 0, SEEK_SET) == -1) {
        fprintf(
            stderr,
            "Error seeking to front of file '%s': %s\n",
            input_file,
            strerror(errno)
        );
        goto cleanup;
    }
    const size_t bytes_read = fread(
        instruction_buffer,
        1,
        input_size,
        file
    );
    if (bytes_read < input_size) {
        fprintf(
            stderr,
            "Error reading file '%s': %s\n",
            input_file,
            strerror(errno)
        );
        goto cleanup;
    }

    *program_length = (char)(input_size / INSTRUCTION_SIZE);

    fclose(file);
    file = NULL;
    return 0;

cleanup:
    if (file) {
        fclose(file);
    }
    file = NULL;
    return -1;
}

int decode_next_instruction(
    const Microputer* microputer,
    Instruction* instruction
) {
    // Extract the opcode and its operands
    const unsigned short current_instruction = microputer->IR;
    const unsigned short opcode = (current_instruction & OPCODE_MASK) >> OPCODE_SHIFT;
    switch (opcode) {
    case LDI:
        *instruction = (Instruction){
            .opcode = opcode,
            .ldi_operands = (LDI_Operands){
                .reg = (char)((current_instruction & FIRST_REGISTER_MASK) >> FIRST_REGISTER_SHIFT),
                .immediate_data = (char)((current_instruction & IMMEDIATE_MASK) >> IMMEDIATE_SHIFT)
            }
        };
        break;
    case ADD:
        *instruction = (Instruction){
            .opcode = opcode,
            .add_operands = (ADD_Operands){
                .reg1 = (char)((current_instruction & FIRST_REGISTER_MASK) >> FIRST_REGISTER_SHIFT),
                .reg2 = (char)((current_instruction & SECOND_REGISTER_MASK) >> SECOND_REGISTER_SHIFT),
                .destination_reg = (char)((current_instruction & THIRD_REGISTER_MASK) >> THIRD_REGISTER_SHIFT)
            }
        };
        break;
    case AND:
        *instruction = (Instruction){
            .opcode = opcode,
            .and_operands = (AND_Operands){
                .reg1 = (char)((current_instruction & FIRST_REGISTER_MASK) >> FIRST_REGISTER_SHIFT),
                .reg2 = (char)((current_instruction & SECOND_REGISTER_MASK) >> SECOND_REGISTER_SHIFT),
                .destination_reg = (char)((current_instruction & THIRD_REGISTER_MASK) >> THIRD_REGISTER_SHIFT)
            }
        };
        break;
    case OR:
        *instruction = (Instruction){
            .opcode = opcode,
            .or_operands = (OR_Operands){
                .reg1 = (char)((current_instruction & FIRST_REGISTER_MASK) >> FIRST_REGISTER_SHIFT),
                .reg2 = (char)((current_instruction & SECOND_REGISTER_MASK) >> SECOND_REGISTER_SHIFT),
                .destination_reg = (char)((current_instruction & THIRD_REGISTER_MASK) >> THIRD_REGISTER_SHIFT)
            }
        };
        break;
    case XOR:
        *instruction = (Instruction){
            .opcode = opcode,
            .xor_operands = (XOR_Operands){
                .reg1 = (char)((current_instruction & FIRST_REGISTER_MASK) >> FIRST_REGISTER_SHIFT),
                .reg2 = (char)((current_instruction & SECOND_REGISTER_MASK) >> SECOND_REGISTER_SHIFT),
                .destination_reg = (char)((current_instruction & THIRD_REGISTER_MASK) >> THIRD_REGISTER_SHIFT)
            }
        };
        break;
    case PRT:
        *instruction = (Instruction){
            .opcode = opcode,
            .prt_operands = (PRT_Operands){
                .reg = (char)((current_instruction & FIRST_REGISTER_MASK) >> FIRST_REGISTER_SHIFT)
            }
        };
        break;
    case RDD:
        *instruction = (Instruction){
            .opcode = opcode,
            .rdd_operands = (RDD_Operands){
                .reg = (char)((current_instruction & FIRST_REGISTER_MASK) >> FIRST_REGISTER_SHIFT)
            }
        };
        break;
    case BLT:
        *instruction = (Instruction){
            .opcode = opcode,
            .blt_operands = (BLT_Operands){
                .reg_less_than = (char)((current_instruction & FIRST_REGISTER_MASK) >> FIRST_REGISTER_SHIFT),
                .reg_greater = (char)((current_instruction & SECOND_REGISTER_MASK) >> SECOND_REGISTER_SHIFT),
                .address = (char)((current_instruction & ADDRESS_MASK) >> ADDRESS_SHIFT)
            }
        };
        break;
    default:
        fprintf(
            stderr,
            "Invalid instruction '%d'\n",
            opcode
        );
        return -1;
    }

    return 0;
}

int execute_instruction(
    Microputer* microputer,
    const Instruction* instruction
) {
    switch (instruction->opcode) {
    case LDI:
        int status = perform_ldi(
            microputer,
            &instruction->ldi_operands
        );
        if (status) {
            return -1;
        }
        break;
    case ADD:
        status = perform_add(
            microputer,
            &instruction->add_operands
        );
        if (status) {
            return -1;
        }
        break;
    case AND:
        status = perform_and(
            microputer,
            &instruction->and_operands
        );
        if (status) {
            return -1;
        }
        break;
    case OR:
        status = perform_or(
            microputer,
            &instruction->or_operands
        );
        if (status) {
            return -1;
        }
        break;
    case XOR:
        status = perform_xor(
            microputer,
            &instruction->xor_operands
        );
        if (status) {
            return -1;
        }
        break;
    case PRT:
        status = perform_prt(
            microputer,
            &instruction->prt_operands
        );
        if (status) {
            return -1;
        }
        break;
    case RDD:
        status = perform_rdd(
            microputer,
            &instruction->rdd_operands
        );
        if (status) {
            return -1;
        }
        break;
    case BLT:
        status = perform_blt(
            microputer,
            &instruction->blt_operands
        );
        if (status) {
            return -1;
        }
        break;
    default:
        fprintf(
            stderr,
            "Invalid opcode: %hhu",
            instruction->opcode
        );
        return -1;
    }
    return 0;
}

int perform_ldi(
    Microputer* microputer,
    const LDI_Operands* ldi_operands
) {
    const unsigned char reg = ldi_operands->reg;
    const int status = validate_reg(&reg);
    if (status) {
        return -1;
    }
    microputer->registers[reg] = ldi_operands->immediate_data;
    return 0;
}

int perform_add(
    Microputer* microputer,
    const ADD_Operands* add_operands
) {
    const int status = validate_register_set(add_operands);
    if (status) {
        return -1;
    }
    const unsigned char reg1 = add_operands->reg1;
    const unsigned char reg2 = add_operands->reg2;
    const unsigned char destination_register = add_operands->destination_reg;
    microputer->registers[destination_register] =
        microputer->registers[reg1] + microputer->registers[reg2];
    return 0;
}

int perform_and(
    Microputer* microputer,
    const AND_Operands* and_operands
) {
    const int status = validate_register_set(and_operands);
    if (status) {
        return -1;
    }
    const unsigned char reg1 = and_operands->reg1;
    const unsigned char reg2 = and_operands->reg2;
    const unsigned char destination_register = and_operands->destination_reg;
    microputer->registers[destination_register] =
        microputer->registers[reg1] & microputer->registers[reg2];
    return 0;
}

int perform_or(
    Microputer* microputer,
    const OR_Operands* or_operands
) {
    const int status = validate_register_set(or_operands);
    if (status) {
        return -1;
    }
    const unsigned char reg1 = or_operands->reg1;
    const unsigned char reg2 = or_operands->reg2;
    const unsigned char destination_register = or_operands->destination_reg;
    microputer->registers[destination_register] =
        microputer->registers[reg1] | microputer->registers[reg2];
    return 0;
}

int perform_xor(
    Microputer* microputer,
    const XOR_Operands* xor_operands
) {
    const int status = validate_register_set(xor_operands);
    if (status) {
        return -1;
    }
    const unsigned char reg1 = xor_operands->reg1;
    const unsigned char reg2 = xor_operands->reg2;
    const unsigned char destination_register = xor_operands->destination_reg;
    microputer->registers[destination_register] =
        microputer->registers[reg1] ^ microputer->registers[reg2];
    return 0;
}

int perform_prt(
    const Microputer* microputer,
    const PRT_Operands* prt_operands
) {
    const unsigned char reg = prt_operands->reg;
    int status = validate_reg(&reg);
    if (status) {
        return -1;
    }
    status = printf(
        "%hhu\n",
        microputer->registers[reg]
    );
    if (status < 0) {
        print_error_with_errno_string(
            "Error printing to stdout"
        );
        return -1;
    }
    return 0;
}

int perform_rdd(
    Microputer* microputer,
    const RDD_Operands* rdd_operands
) {
    const unsigned char reg = rdd_operands->reg;
    const int status = validate_reg(&reg);
    if (status) {
        return -1;
    }

    const char* input_format = "%hhu";
    unsigned char input;
    if (scanf(
            input_format,
            &input) != 1
    ) {
        print_to_stderr("Invalid input");
        return -1;
    }
    microputer->registers[reg] = input;
    return 0;
}

int perform_blt(
    Microputer* microputer,
    const BLT_Operands* blt_operands
) {
    const unsigned char reg_less_than = blt_operands->reg_less_than;
    int status = validate_reg(&reg_less_than);
    if (status) {
        return -1;
    }
    const unsigned char reg_greater = blt_operands->reg_greater;
    status = validate_reg(&reg_greater);
    if (status) {
        return -1;
    }
    const unsigned char address = blt_operands->address;
    status = validate_address(&address);
    if (status) {
        return -1;
    }
    const unsigned char less_than_char = microputer->registers[reg_less_than];
    const unsigned char greater_char = microputer->registers[reg_greater];
    if (less_than_char < greater_char) {
        microputer->PC = address;
    }
    return 0;
}
