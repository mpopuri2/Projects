#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>

#include "cpu.h"

int registers[64];
int stats[17];

unsigned char memory[MEM_SIZE]; // To read memory map file
int set_count = 0, add_count = 0, sub_count = 0,mul_count = 0, div_count = 0, load_count, store_count,bez_count, bgtz_count, bltz_count,ret_count = 0, threeB_count = 0, fourB_count = 0, fiveB_count = 0, sixB_count=0;
int universal_count_new = 0; // end point of an instruction
int PC = 0;                     // Program Counter
int instruction_count= 0;
int inst_count=0;

int branch_taken = 0;

int data_hazard_count = 0;
int control_hazard_count = 0;
int total_instruction_count = 0;
int total_cycle_count= 1;



void print_registers(int* registers);
void print_statistics(int stats[]);


void fetch(PipelineStage *pipeline_stage);
void decode(PipelineStage *pipeline_stage);
int register_read(PipelineStage *pipeline_stage);
void execute(PipelineStage *pipeline_stage);
int branch(PipelineStage *pipeline_stage);
void mem1(PipelineStage *pipeline_stage);
void mem2(PipelineStage *pipeline_stage);
void register_write( PipelineStage *pipeline_stage);


void set_statistics();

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
        fourB_count++;
       return 4;
    }
    if(result[0] == 0 && result[1] == 1){ // 5 Byte Instruction
       fiveB_count++;
        return 5;
    }
    if(result[0] == 1 && result[1] == 0){ // 6 Byte Instruction
        sixB_count++;
        return 6;
    }
    if(result[0] == 1 && result[1] == 1){   // 3 Byte Instruction
        threeB_count++;
        return 3;
    }
    return 0;
}

int * find_instruction_bits(int instruction_length, int * instruction_array){
    universal_count_new = PC+instruction_length;
    int i,j,count = 0;
    for(i =PC;i<universal_count_new;i++){
        int * inst = decimal_to_binary(memory[i]);
        for(j = 0;j<BYTE;j++){
            instruction_array[count] = inst[j];
            count+=1;
        }
    }
    PC = universal_count_new;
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

void init_pipeline(PipelineStage* pipeline_stage) {
    PipelineStage dummy;
    dummy.op_code = -1;
    for (int i = 0; i < 8; i++) {
        pipeline_stage[i].stage = i+1;
        pipeline_stage[i] = dummy;
    }
}

void fetch(PipelineStage *pipeline_stage) {
    inst_count+=1;
    for (int i = 0; i < 7; i++) {
        pipeline_stage[i] = pipeline_stage[i + 1];
    }

    Instruction instruction;

    int *result = decimal_to_binary(memory[PC]);

    instruction.instruction_type = find_instruction_type(result);
    int *instruction_array = (int *)malloc(instruction.instruction_type *BYTE*sizeof(int));
    instruction.instruction_bits = find_instruction_bits(instruction.instruction_type,instruction_array);
    
    pipeline_stage[7].inst = instruction;
    pipeline_stage[7].inst_number = inst_count;

}



void decode(PipelineStage *pipeline_stage){
    int op_code[BYTE];
    int operand_1[BYTE];
    int i = 0,count = 0;
    Instruction instruction = pipeline_stage[7].inst;
    if(instruction.instruction_type == 4){  // Instrunction type 4bytes
    
        total_instruction_count++;
        
        for(i = 0;i<BYTE;i++){
            op_code[i] = instruction.instruction_bits[count];
            count+=1;
        }
        int op_code_number = find_op_code(op_code);
        pipeline_stage[7].op_code = op_code_number;
        if(op_code_number == 1 || op_code_number == 4 || op_code_number == 5 || op_code_number == 6){
            
            for(i = 0;i<BYTE;i++){
                operand_1[i] = instruction.instruction_bits[count];
                count+=1;
            }
            int operand_1_value = binary_to_decimal(operand_1,BYTE);
            pipeline_stage[7].x = operand_1_value;
           
            int *operand_2 = (int *)malloc(2*BYTE *sizeof(int)); // 4B Instruction type - 2Byte Immediate number
            for(int i =0;i<2*BYTE;i++){
                operand_2[i] = instruction.instruction_bits[count];
                count+=1;
            }

            
            int operand_2_value = binary_to_decimal(operand_2,2*BYTE);
            pipeline_stage[7].y = operand_2_value;
            pipeline_stage[7].z = 0;
        }
        else{
            for(i = 0;i<BYTE;i++){
                operand_1[i] = instruction.instruction_bits[count];
                count+=1;
            }
            int operand_1_value = binary_to_decimal(operand_1,BYTE);
            
            int operand_2[BYTE],operand_3[BYTE];  
            for(i = 0 ;i < BYTE;i++){
                operand_2[i] = instruction.instruction_bits[count];
                count+=1;
            }
            int operand_2_value = binary_to_decimal(operand_2,BYTE);
            
            for(i = 0 ;i < BYTE;i++){
                operand_3[i] = instruction.instruction_bits[count];
                count+=1;
            }
            int operand_3_value = binary_to_decimal(operand_3,BYTE);

            pipeline_stage[7].x = operand_1_value;
            pipeline_stage[7].y = operand_2_value;
            pipeline_stage[7].z = operand_3_value;
        }
    }
    if(instruction.instruction_type == 5){ 
        total_instruction_count++;
        count = 0; // Instrunction type 5bytes
        for(i = 0;i<BYTE;i++){
            op_code[i] = instruction.instruction_bits[count];
            count+=1;
        }
        int op_code_number = find_op_code(op_code);
        
        for(i = 0;i<BYTE;i++){
            operand_1[i] = instruction.instruction_bits[count];
            count+=1;
        }
        int operand_1_value = binary_to_decimal(operand_1,BYTE);
        
        int operand_2[BYTE];
        for(i = 0;i<BYTE;i++){
            operand_2[i] = instruction.instruction_bits[count];
            count+=1;
        }
        int operand_2_value = binary_to_decimal(operand_2,BYTE);
        
        int *operand_3 = (int *)malloc(2*BYTE *sizeof(int)); // 5Byte instruction type - 2Byte Immediate number 
        for(i = 0 ;i < 2*BYTE;i++){
            operand_3[i] = instruction.instruction_bits[count];
            count+=1;
        }
        int operand_3_value = binary_to_decimal(operand_3,2*BYTE);

        pipeline_stage[7].op_code = op_code_number;
        pipeline_stage[7].x = operand_1_value;
        pipeline_stage[7].y = operand_2_value;
        pipeline_stage[7].z = operand_3_value;
    }
    if(instruction.instruction_type==6){ 
             total_instruction_count++;
        count = 0; // Instrunction type 6bytes
        for(i = 0;i<BYTE;i++){
            op_code[i] = instruction.instruction_bits[count];
            count+=1;
        }
        int op_code_number = find_op_code(op_code);
        
        for(i = 0;i<BYTE;i++){
            operand_1[i] = instruction.instruction_bits[count];
            count+=1;
        }
        int operand_1_value = binary_to_decimal(operand_1,BYTE);
        
        int *operand_2 = (int *)malloc(2*BYTE *sizeof(int));      //6Byte instruction type - 2Byte Immediate number 
        for(i = 0;i<2*BYTE;i++){    
            operand_2[i] = instruction.instruction_bits[count];
            count+=1;
        }
        int operand_2_value = binary_to_decimal(operand_2,2*BYTE);
       
        int *operand_3 = (int *)malloc(2*BYTE *sizeof(int));     //6Byte instruction type - 2Byte Immediate number 
        for(i = 0 ;i < 2*BYTE;i++){
            operand_3[i] = instruction.instruction_bits[count];
            count+=1;
        }
        int operand_3_value = binary_to_decimal(operand_3,2*BYTE);

        pipeline_stage[7].op_code = op_code_number;
        pipeline_stage[7].x = operand_1_value;
        pipeline_stage[7].y = operand_2_value;
        pipeline_stage[7].z = operand_3_value;

    }
    if(instruction.instruction_type == 3){
       
        total_instruction_count++;
        count = 0; // Instrunction type 3bytes
        for(i = 0;i<BYTE;i++){
            op_code[i] = instruction.instruction_bits[count];
            count+=1;
        }
        int op_code_number = find_op_code(op_code);
        
        for(i = 0;i<BYTE;i++){
            operand_1[i] = instruction.instruction_bits[count];
            count+=1;
        }
        int operand_1_value = binary_to_decimal(operand_1,BYTE);
        int operand_2[BYTE];      
        for(i = 0;i<BYTE;i++){    
            operand_2[i] = instruction.instruction_bits[count];
            count+=1;
        }
        int operand_2_value = binary_to_decimal(operand_2,BYTE);
        pipeline_stage[7].op_code = op_code_number;
        pipeline_stage[7].x = operand_1_value;
        pipeline_stage[7].y = operand_2_value;
        pipeline_stage[7].z = 0;

    }

}

int register_read(PipelineStage *pipeline_stage){
    int stall = 0;
    PipelineStage dummy;
    dummy.inst_number = -1;
    dummy.op_code = -1;
    dummy.stage = -1;
    int inst_flag;
    for (int i = 5; i > 0; i--) {
        PipelineStage* previous_pipeline_stage = &pipeline_stage[i];
         if((pipeline_stage[6].op_code == 10 || pipeline_stage[6].op_code == 14 || pipeline_stage[6].op_code == 18 || pipeline_stage[6].op_code == 22 ) && (previous_pipeline_stage->x == pipeline_stage[6].y || previous_pipeline_stage->x == pipeline_stage[6].z)){
            stall = 1;
            inst_flag = previous_pipeline_stage->inst_number;
            break;
        }
        else if((pipeline_stage[6].op_code == 50 || pipeline_stage[6].op_code == 54 || pipeline_stage[6].op_code == 58 || pipeline_stage[6].op_code == 62 )&&(previous_pipeline_stage->x == pipeline_stage[6].y)){
            stall = 1;
            inst_flag = previous_pipeline_stage->inst_number;
            break;
        }
        else if((pipeline_stage[6].op_code == 4 || pipeline_stage[6].op_code == 5 || pipeline_stage[6].op_code==6) &&(previous_pipeline_stage->x == pipeline_stage[6].x)){
            stall = 1;
            inst_flag = previous_pipeline_stage->inst_number;
            break;
        }
        else if(pipeline_stage[6].op_code == 128 && previous_pipeline_stage->y == pipeline_stage[6].y){
            stall = 1;
            inst_flag = previous_pipeline_stage->inst_number;
            break;
        }
        else if(pipeline_stage[6].op_code == 132 && (previous_pipeline_stage->x == pipeline_stage[6].x || previous_pipeline_stage->x == pipeline_stage[6].y)){
            stall = 1;
            inst_flag = previous_pipeline_stage->inst_number;
            break;
        }
        else{
            stall = 0;
        }
    }
    if(stall){
        PipelineStage *copy = &pipeline_stage[6];
        PipelineStage *flag = &pipeline_stage[5];
        int count =5;
        while(pipeline_stage[1].inst_number != inst_flag){
            total_cycle_count++;
            data_hazard_count+=1;
            execute(pipeline_stage);
            branch(pipeline_stage);
            mem1(pipeline_stage);
            mem2(pipeline_stage);
            register_write(pipeline_stage);
            for (int i = 0; i < count; i++) {
                pipeline_stage[i] = pipeline_stage[i + 1];
            }
            pipeline_stage[count] = dummy;      
            count--;
    
        }

        data_hazard_count+=1;
        total_cycle_count++;
        execute(pipeline_stage);
        branch(pipeline_stage);
        mem1(pipeline_stage);
        mem2(pipeline_stage);
        register_write(pipeline_stage);
        pipeline_stage[6] = *copy;


        
    }
        
        if((pipeline_stage[6].op_code == 10 || pipeline_stage[6].op_code == 14 || pipeline_stage[6].op_code == 18 || pipeline_stage[6].op_code == 22 )){
            pipeline_stage[6].y = registers[pipeline_stage[6].y];
            pipeline_stage[6].z = registers[pipeline_stage[6].z];
        }
        else if((pipeline_stage[6].op_code == 50 || pipeline_stage[6].op_code == 54 || pipeline_stage[6].op_code == 58 || pipeline_stage[6].op_code == 62 )){
            pipeline_stage[6].y = registers[pipeline_stage[6].y];
        }
        else if((pipeline_stage[6].op_code == 4 || pipeline_stage[6].op_code == 5 || pipeline_stage[6].op_code==6)){
            pipeline_stage[6].x = registers[pipeline_stage[6].x];
        }
        else if(pipeline_stage[6].op_code == 128){
            pipeline_stage[6].y = registers[pipeline_stage[6].y];
        }
        else if(pipeline_stage[6].op_code == 132 ){
            pipeline_stage[6].x = registers[pipeline_stage[6].x];
            pipeline_stage[6].y = registers[pipeline_stage[6].y];
        }
        return stall;

    
}

void execute(PipelineStage *pipeline_stage){
    int result = 0;
    if(pipeline_stage[5].op_code == 1){
        pipeline_stage[5].result = pipeline_stage[5].y;
    }
    else if(pipeline_stage[5].op_code == 10 || pipeline_stage[5].op_code == 50 || pipeline_stage[5].op_code == 90){
        pipeline_stage[5].result = pipeline_stage[5].y + pipeline_stage[5].z;
    }
    else if(pipeline_stage[5].op_code == 14 || pipeline_stage[5].op_code == 54 || pipeline_stage[5].op_code == 94){
        pipeline_stage[5].result = pipeline_stage[5].y - pipeline_stage[5].z;
    }
    else if(pipeline_stage[5].op_code == 18 || pipeline_stage[5].op_code == 58 || pipeline_stage[5].op_code == 98){
        pipeline_stage[5].result = pipeline_stage[5].y * pipeline_stage[5].z;
    }
    else if(pipeline_stage[5].op_code == 22 || pipeline_stage[5].op_code == 62 || pipeline_stage[5].op_code == 102){
        pipeline_stage[5].result = pipeline_stage[5].y / pipeline_stage[5].z;
    }
    else if(pipeline_stage[5].op_code == 4 || pipeline_stage[5].op_code == 5 || pipeline_stage[5].op_code == 6){
        pipeline_stage[5].result = pipeline_stage[5].y;
    }
    else if(pipeline_stage[5].op_code == 132){
        pipeline_stage[5].result = pipeline_stage[5].y;  
    }

}

int branch(PipelineStage *pipeline_stage){
    if(pipeline_stage[4].op_code == 4){
            bez_count++;
            if(pipeline_stage[4].x == 0){ 
                branch_taken = 1;
                PC = pipeline_stage[4].result; 
            }
    }
    else if(pipeline_stage[4].op_code == 5){
            bgtz_count++;
            if(pipeline_stage[4].x > 0){ 
                branch_taken = 1;
                PC = pipeline_stage[4].result; 
            }
    }
    else if(pipeline_stage[4].op_code == 6){
            bltz_count++;
            if(pipeline_stage[4].x < 0){ 
                branch_taken = 1;
                PC = pipeline_stage[4].result; 
            }
    }
    if(branch_taken){
        PipelineStage dummy;
        dummy.inst_number = -1;
        dummy.op_code = -1;
        dummy.stage = -1;
        for(int i = 5;i < 8;i++){
            if(pipeline_stage[i].inst.instruction_type == 4){
                fourB_count--;
                total_instruction_count--;
            }
            else if(pipeline_stage[i].inst.instruction_type == 5){
                fiveB_count--;
                total_instruction_count--;
            }
            else if(pipeline_stage[i].inst.instruction_type == 6){
                sixB_count--;
                total_instruction_count--;
            }
            else if(pipeline_stage[i].inst.instruction_type == 3){
                threeB_count--;
                total_instruction_count--;
            }
            
            pipeline_stage[i] = dummy;
        }
        control_hazard_count +=4;
        branch_taken =0;
        inst_count -= 1;
    }
    return branch_taken;
}

void mem1(PipelineStage *pipeline_stage){ // MEMORY LOAD
    if(pipeline_stage[3].op_code == 128){
        int y = pipeline_stage[3].y;
        pipeline_stage[3].result = memory[y]| (memory[y + 1] << 8) | (memory[y + 2] << 16) | (memory[y + 3] << 24);
    }

}

void mem2(PipelineStage *pipeline_stage){ // MEMORY STORE
    if(pipeline_stage[2].op_code == 132){
        int x = pipeline_stage[2].x;
        int y = pipeline_stage[2].y;


        memory[y + 3] = (x >> 24) & 0xFF;
        memory[y + 2] = (x >> 16) & 0xFF;
        memory[y + 1] = (x >> 8) & 0xFF;
        memory[y] = x & 0xFF; 
    }
}

void register_write(PipelineStage *pipeline_stage){
    if(pipeline_stage[1].op_code == 1){
        set_count++;
    }
    else if(pipeline_stage[1].op_code == 10 || pipeline_stage[1].op_code == 50 || pipeline_stage[1].op_code == 90){
        add_count++;
    }
    else if(pipeline_stage[1].op_code == 14|| pipeline_stage[1].op_code == 54|| pipeline_stage[1].op_code == 94){
        sub_count++;
    }
    else if(pipeline_stage[1].op_code == 18 || pipeline_stage[1].op_code == 58|| pipeline_stage[1].op_code == 98){
        mul_count++;
    }
    else if(pipeline_stage[1].op_code == 22|| pipeline_stage[1].op_code == 62|| pipeline_stage[1].op_code == 102){
        div_count++;
    }
    else if(pipeline_stage[1].op_code == 128){
        load_count++;
    }
    else if(pipeline_stage[1].op_code == 132){
        store_count++;
    }
    if(pipeline_stage[1].op_code == 1 
    || pipeline_stage[1].op_code == 10 
    || pipeline_stage[1].op_code == 50 
    || pipeline_stage[1].op_code == 90
    || pipeline_stage[1].op_code == 14
    || pipeline_stage[1].op_code == 54
    || pipeline_stage[1].op_code == 94
    || pipeline_stage[1].op_code == 18
    || pipeline_stage[1].op_code == 58
    || pipeline_stage[1].op_code == 98
    || pipeline_stage[1].op_code == 22
    || pipeline_stage[1].op_code == 62
    || pipeline_stage[1].op_code == 102
    || pipeline_stage[1].op_code == 128){
        
        registers[pipeline_stage[1].x] = pipeline_stage[1].result;
    }
}

void set_statistics(){
    stats[0] = set_count;
    stats[1] = add_count;
    stats[2] = sub_count;
    stats[3] = mul_count;
    stats[4] = div_count;
    stats[5] = load_count;
    stats[6] = store_count;
    stats[7] = bez_count;
    stats[8] = bgtz_count;
    stats[9]  = bltz_count;
    stats[10] = ret_count;
    stats[11] = threeB_count;
    stats[12] = fourB_count-6;
    stats[13] = fiveB_count;
    stats[14] = sixB_count;
    total_instruction_count-=6;
    stats[15] = total_instruction_count;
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

	//Step2: read bits from the text area of memory
    if(argc != 3){
        printf("Correct format to give input : %s <mem#.in> <mem#.out>\n",argv[0]);
        return 1;
    }
    const char *filename = argv[1];
    FILE *fp = fopen(filename,"rb");
    if(fp == NULL){
        printf("Error opening file......!\n");
        fclose(fp);
        return 1;
    }
    
    size_t bytes_read = fread(memory, sizeof(memory[0]),MEM_SIZE, fp);
    if (bytes_read != MEM_SIZE) {
        printf("Error reading file......!\n");
        fclose(fp);
        return 1;
    }
    PipelineStage pipline_stage[8];
    init_pipeline(pipline_stage);
    while(1){
        total_cycle_count+=1;
        fetch(pipline_stage);
        decode(pipline_stage);
        int flag = register_read(pipline_stage);
        if(!flag){
            execute(pipline_stage);
            int branch_flag = branch(pipline_stage);
            if(!branch_flag){
                mem1(pipline_stage);
                mem2(pipline_stage);
                register_write(pipline_stage);
                if(pipline_stage[1].op_code == 0){
                    ret_count++;
                    break;
                }
            }
        
        }

    }
    set_statistics();
	print_registers(registers);
	print_statistics(stats);

    FILE *file_pointer_out = fopen(argv[2],"wb");
    if (file_pointer_out == NULL) {
        printf("Error opening file!\n");
        return 1;
    }
    for(i = 0; i < MEM_SIZE; i++) {
        fwrite(&memory[i], sizeof(memory[i]), 1, file_pointer_out);
    }
    fclose(file_pointer_out);

}

/**
 * @brief print the statistics of the instructions and CPU cycle
 * @param stats 
 * Note : You CAN make changes to variable names, but MUST NOT change the print format
 */
void print_statistics(int stats[]) {
    printf("\n\n------ Results ------\n");
    printf("Number of Set instructions: %d\n", stats[0]);
    printf("Number of Add instructions: %d\n", stats[1]);
    printf("Number of Sub instructions: %d\n", stats[2]);
    printf("Number of Mul instructions: %d\n", stats[3]);
    printf("Number of Div instructions: %d\n", stats[4]);
    printf("Number of LD instructions: %d\n", stats[5]);
    printf("Number of SD instructions: %d\n", stats[6]);
    printf("Number of BEZ instructions: %d\n", stats[7]);
    printf("Number of BGTZ instructions: %d\n", stats[8]);
    printf("Number of BLTZ instructions: %d\n", stats[9]);
    printf("Number of RET instructions: %d\n", stats[10]);
    printf("Number of 3Bytes instructions: %d\n", stats[11]);
    printf("Number of 4Bytes instructions: %d\n", stats[12]);
    printf("Number of 5Bytes instructions: %d\n", stats[13]);
    printf("Number of 6Bytes instructions: %d\n", stats[14]);
    printf("Total Number of instructions: %d\n", stats[15]);

    printf("\n");
    total_cycle_count+=2;
    printf("Stalled cycles due to data hazard: %d \n", data_hazard_count);
    printf("Stalled cycles due to control hazard: %d \n", control_hazard_count);
    printf("Total execution cycles: %d\n", total_cycle_count);
    printf("IPC: %f\n", (total_instruction_count / (double)total_cycle_count));
}


/**
 * @brief print register vector
 * @param registers 
 *  Note : You are NOT supposed to edit this function
 */
void print_registers(int* registers) {
    printf("------ Registers ------\n");
    for (int i = 0; i < NUM_REGISTERS; ++i) {
        printf("[R%d]:%d ", i, registers[i]);
    }
    printf("\n");
}
