#include "cpu.h"

unsigned char memory[MEM_SIZE]; // To store memory map file content
int cycle_count = 0;
int set_count = 0, add_count = 0, sub_count = 0,mul_count = 0, div_count = 0, ret_count = 0, fourB_count = 0, fiveB_count = 0, sixB_count=0;
int universal_count_old =0; // start point of an instruction
int universal_count_new=0; // end point of an instruction


void print_registers(int* registers);
void print_statistics(int stats[]);
CPU_t fetch(CPU_t cpu);
CPU_t decode(CPU_t cpu,int *instruction_bits, int instruction_length);
CPU_t execute(CPU_t cpu,int op_code,int x, int y, int z);
CPU_t set_statistics(CPU_t cpu);

int * decimal_to_binary(int n){
    int temp,i;
    int static result[BYTE];
    for(i = BYTE-1;i>=0;i--){
        result[i] = n%2;
        temp = n/2;
        n = temp;
    }
    return result;
}

double power(int base, int exponent){
    int i,result = 1;
    for(i =0;i<exponent;i++){
        result *= base;
    }
    return result;
}

int binary_to_decimal(int *bits_array, int size){
    int i,value = 0,count=0;
    for(i = size-1;i >=0;i--){
        value += (bits_array[i] * power(2,count));
        count+=1;
    }
    return value;
}

int find_instruction_type(int *result){

    if(result[0] == 0 && result[1] == 0){ // 4 Byte Instruction
       return 4;
    }
    if(result[0] == 0 && result[1] == 1){ // 5 Byte Instruction
        return 5;
    }
    if(result[0] == 1 && result[1] == 0){ // 6 Byte Instruction
        return 6;
    }
    return 0;
}

int * find_instruction_bits(int instruction_length, int * instruction_array){
    universal_count_new = universal_count_old+instruction_length;
    int i,j,count = 0;
    for(i =universal_count_old;i<universal_count_new;i++){
        int * inst = decimal_to_binary(memory[i]);
        for(j = 0;j<BYTE;j++){
            instruction_array[count] = inst[j];
            count+=1;
        }
    }
    universal_count_old = universal_count_new;
    return instruction_array;
}

int find_op_code(int * op_code){
    int i,a,b,count_1 = 0,count_2 = 4;
    int x[4];
    int y[4];
    for(i =0;i<4;i++){
        x[i] = op_code[count_1];
        y[i] = op_code[count_2];
        count_1++;count_2++;
    }
    a = binary_to_decimal(x,4);
    b = binary_to_decimal(y,4);
    return a*10 + b; 
}

CPU_t fetch(CPU_t cpu){
    int i,flag = 1,count = 0,check_point = 0;
    while(flag){
        cycle_count+=1;
        int *result = decimal_to_binary(memory[count]);
        int instruction_type = find_instruction_type(result);
        count+=instruction_type;
        int instruction_array[instruction_type*BYTE]; 
        int * instruction_bits = find_instruction_bits(instruction_type,instruction_array);
        cpu = decode(cpu,instruction_bits,instruction_type);
        for(i =0;i<instruction_type*BYTE;i++){
            if(instruction_bits[i] == 0){
                check_point++;
            }
        }
        if(check_point == instruction_type*BYTE){ //check point for Last Instruction
            return cpu;
        }
        check_point=0;
    }
    return cpu;
}

CPU_t decode(CPU_t cpu,int *instruction_bits, int instruction_length){
    int op_code[BYTE];
    int operand_1[BYTE];
    int i,count =0;
    if(instruction_length == 4){  // Instrunction type 4bytes
        fourB_count++;
        for(i = 0;i<BYTE;i++){
            op_code[i] = instruction_bits[count];
            count+=1;
        }
        int op_code_number = find_op_code(op_code);
        for(i = 0;i<BYTE;i++){
            operand_1[i] = instruction_bits[count];
            count+=1;
        }
        int operand_1_value = binary_to_decimal(operand_1,BYTE);
        if(cpu.registers[operand_1_value] == 0){
            int operand_2[2*BYTE]; // 4B Instruction type - 2Byte Immediate number 
            for(i = 0 ;i < 2*BYTE;i++){
                operand_2[i] = instruction_bits[count];
                count+=1;
            }
            int operand_2_value = binary_to_decimal(operand_2,2*BYTE);
            int operand_3_value = 0;
            cpu = execute(cpu,op_code_number,operand_1_value,operand_2_value,operand_3_value);
        }
        else{
            int operand_2[BYTE],operand_3[BYTE];  
            for(i = 0 ;i < BYTE;i++){
                operand_2[i] = instruction_bits[count];
                count+=1;
            }
            int operand_2_value = binary_to_decimal(operand_2,BYTE);
            for(i = 0 ;i < BYTE;i++){
                operand_3[i] = instruction_bits[count];
                count+=1;
            }
            int operand_3_value = binary_to_decimal(operand_3,BYTE);
            cpu = execute(cpu,op_code_number,operand_1_value,operand_2_value,operand_3_value);
        }
    }
    if(instruction_length==5){ 
        fiveB_count++;
        count = 0; // Instrunction type 5bytes
        for(i = 0;i<BYTE;i++){
            op_code[i] = instruction_bits[count];
            count+=1;
        }
        int op_code_number = find_op_code(op_code);
        for(i = 0;i<BYTE;i++){
            operand_1[i] = instruction_bits[count];
            count+=1;
        }
        int operand_1_value = binary_to_decimal(operand_1,BYTE);
        int operand_2[BYTE];
        for(i = 0;i<BYTE;i++){
            operand_2[i] = instruction_bits[count];
            count+=1;
        }
        int operand_2_value = binary_to_decimal(operand_2,BYTE);
        int operand_3[2*BYTE]; // 5Byte instruction type - 2Byte Immediate number 
        for(i = 0 ;i < 2*BYTE;i++){
            operand_3[i] = instruction_bits[count];
            count+=1;
        }
        int operand_3_value = binary_to_decimal(operand_3,2*BYTE);
        cpu = execute(cpu,op_code_number,operand_1_value,operand_2_value,operand_3_value);
    }
    if(instruction_length==6){ 
        sixB_count++;
        count = 0; // Instrunction type 5bytes
        for(i = 0;i<BYTE;i++){
            op_code[i] = instruction_bits[count];
            count+=1;
        }
        int op_code_number = find_op_code(op_code);
        for(i = 0;i<BYTE;i++){
            operand_1[i] = instruction_bits[count];
            count+=1;
        }
        int operand_1_value = binary_to_decimal(operand_1,BYTE);
        int operand_2[2*BYTE];      //6Byte instruction type - 2Byte Immediate number 
        for(i = 0;i<2*BYTE;i++){    
            operand_2[i] = instruction_bits[count];
            count+=1;
        }
        int operand_2_value = binary_to_decimal(operand_2,2*BYTE);
        int operand_3[2*BYTE];     //6Byte instruction type - 2Byte Immediate number 
        for(i = 0 ;i < 2*BYTE;i++){
            operand_3[i] = instruction_bits[count];
            count+=1;
        }
        int operand_3_value = binary_to_decimal(operand_3,2*BYTE);
        cpu = execute(cpu,op_code_number,operand_1_value,operand_2_value,operand_3_value);
    }
    return cpu;
}

CPU_t execute(CPU_t cpu,int op_code,int x, int y, int z){
    switch(op_code){
        case 1: // SET Instruction 0x01 -> 1
            cpu.registers[x] = y;
            set_count++;
            return cpu;
        case 10:    // ADD Instruction(4B) 0x10 -> 10
            cpu.registers[x] = cpu.registers[y] + cpu.registers[z];
            add_count++;
            return cpu;
        case 50:    //ADD Instruction(5B) 0x50 -> 50
            cpu.registers[x] = cpu.registers[y] + z;
            add_count++;
            return cpu;
        case 90:    //ADD Instruction(6B) 0x90 -> 90
            cpu.registers[x] = y + z;
            add_count++;
            return cpu;
        case 14:    //SUB Instruction(4B) 0x14 -> 14
            cpu.registers[x] = cpu.registers[y] - cpu.registers[z];
            sub_count++;
            return cpu;
        case 54:    //SUB Instruction(5B) 0x54 -> 54
            cpu.registers[x] = cpu.registers[y] - z;
            sub_count++;
            return cpu;
        case 94:    //SUB Instruction(6B) 0x94 -> 94
            cpu.registers[x] = y - z;
            sub_count++;
            return cpu;
        case 18:    //MUL Instruction(4B) 0x18 -> 18
            cpu.registers[x] = cpu.registers[y] * cpu.registers[z];
            mul_count++;
            return cpu;
        case 58:    //MUL Instruction(5B) 0x58 -> 58
            cpu.registers[x] = cpu.registers[y] * z;
            mul_count++;
            return cpu;
        case 98:    //MUL Instruction(6B) 0x98 -> 98
            cpu.registers[x] = y * z;
            mul_count++;
            return cpu;
        case 22:    //DIV Instruction(4B) 0x1C -> 1*10 + 12 (C) = 22
            cpu.registers[x] = cpu.registers[y] / cpu.registers[z];
            div_count++;
            return cpu;
        case 62:    //DIV Instruction(5B) 0x5C -> 5*10 + 12 (C) = 62
            cpu.registers[x] = cpu.registers[y] / z;
            div_count++;
            return cpu;
        case 102:   //DIV Instruction(6B) 0x9C -> 9*10 + 12 (C) = 102
            cpu.registers[x] = y / z;
            div_count++;
            return cpu;
        case 0: //RET Instruction 0x00 -> 0
            ret_count++;
            return set_statistics(cpu);
    }
    return cpu;
}

CPU_t set_statistics(CPU_t cpu){
    cpu.stats[0] = set_count;
    cpu.stats[1] = add_count;
    cpu.stats[2] = sub_count;
    cpu.stats[3] = mul_count;
    cpu.stats[4] = div_count;
    cpu.stats[5] = ret_count;
    cpu.stats[6] = fourB_count;
    cpu.stats[7] = fiveB_count;
    cpu.stats[8] = sixB_count;
    cpu.stats[9] = cycle_count;
    return cpu;
}

int main(int argc, char const *argv[])
{
	CPU_t cpu;
	// Step1: initialization registers in the CPU, as well as other essential variables
	// initialize registers
    int i;
    for (i = 0; i < NUM_REGISTERS; ++i) {
        cpu.registers[i] = 0;
    }

	// initialize stats
    for (i = 0; i < CPU_COUNTERS; ++i) {
        cpu.stats[i] = 0;
    }

	// Step2: read bits from the text area of memory
    if(argc != 2){
        printf("Correct format to give input : %s <memory_map_file(mem1.in)>\n",argv[0]);
        return 1;
    }
    const char *filename = argv[1];
    FILE *fp = fopen(filename,"r");
    
    if(fp == NULL){
        printf("Error opening file......!\n");
        fclose(fp);
        return 1;
    }
    
    size_t bytes_read = fread(memory, sizeof(unsigned char), sizeof(memory), fp);
    if (bytes_read != MEM_SIZE) {
        printf("Error reading file......!\n");
        fclose(fp);
        return 1;
    }

    cpu = fetch(cpu); 
    printf("\n------ Registers ------\n");
	print_registers(cpu.registers);
	print_statistics(cpu.stats);

    // Step3: decode bits into instruction

    // Step4: execute the instruction

    // continue until the last instruction is executed or a Ret instruction is met, print the output, register info and the statistics required
    
    
    fclose(fp);

}

/**
 * @brief print the statistics of the instructions and CPU cycle
 * @param stats 
 * Note : You are NOT supposed to edit this function
 */
void print_statistics(int stats[]) {
    printf("\n------ CPU Stats ------\n");

    printf("Number of Set instructions: %d\n", stats[0]);
    printf("Number of Add instructions: %d\n", stats[1]);
    printf("Number of Sub instructions: %d\n", stats[2]);
    printf("Number of Mul instructions: %d\n", stats[3]);
    printf("Number of Div instructions: %d\n", stats[4]);
    printf("Number of Ret instructions: %d\n", stats[5]);
    
    printf("Number of 4Bytes instructions: %d\n", stats[6]);
    printf("Number of 5Bytes instructions: %d\n", stats[7]);
    printf("Number of 6Bytes instructions: %d\n", stats[8]);
    
    printf("Total execution time (Total number of cycles): %d\n", stats[9]);
}


/**
 * @brief print register vector
 * @param registers 
 *  Note : You are NOT supposed to edit this function
 */
void print_registers(int* registers) {
    int i;
    for (i = 0; i < NUM_REGISTERS; ++i) {
        printf("[R%d]:%d ", i, registers[i]);
    }
    printf("\n");
}
