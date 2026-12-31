#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <strings.h>

#include "ir_generator.h"
#include "symbol_table.h" 

/* --- Global Variables for IR --- */
Instruction *main_ir_head = NULL;
Instruction *main_ir_tail = NULL;
Instruction *other_funcs_ir_head = NULL;
Instruction *other_funcs_ir_tail = NULL;
Instruction *global_declarations_head=NULL;
Instruction *global_declarations_tail=NULL;

ASTNode* current_parameters = NULL;
int temp_counter = 0;
int label_counter = 0;

Operand current_break_label;    
Operand current_continue_label; 

int is_in_main_function = 0; 
int is_global_declaration=1; 
/* --- Helper functions for IR generation --- */

Operand create_operand_none() {
    Operand op;
    op.type = OP_NONE;
    
    return op;
}

Operand create_operand_int(int val) {
    Operand op;
    op.type = OP_INT_CONST;
    op.val.int_val = val;
    return op;
}

Operand create_operand_float(double val) {
    
    Operand op;
    op.type = OP_FLOAT_CONST;
    op.val.float_val = val;
    return op;
}

Operand create_operand_char(char val) {
    Operand op;
    op.type = OP_CHAR_CONST;
    op.val.char_val = val;
    return op;
}

Operand create_operand_string(const char *val) {
    Operand op;
    op.type = OP_STRING_LITERAL;
    op.val.str_val = strdup(val);
    return op;
}

Operand create_operand_identifier(const char *name) {
    Operand op;
    op.type = OP_IDENTIFIER;
    op.val.name = strdup(name);
    return op;
}

Operand create_operand_temp() {
    Operand op;
    op.type = OP_TEMPORARY;
    char temp_name[32];
    sprintf(temp_name, "t%d", temp_counter++);
    op.val.name = strdup(temp_name);
    return op;
}

Operand create_operand_label() {
    Operand op;
    op.type = OP_LABEL;
    char label_name[32];
    sprintf(label_name, "L%d", label_counter++);
    op.val.name = strdup(label_name);
    return op;
}

Operand create_operand_argument(int index) {
    Operand op;
    op.type = OP_IDENTIFIER; 
    char arg_name[32];
    sprintf(arg_name, "ARG%d", index);
    op.val.name = strdup(arg_name);
    return op;
}

Operand create_operand_label_named(const char *name) {
    Operand op;
    op.type = OP_LABEL;
    op.val.name = strdup(name);
    return op;
}

void emit(OpCode opcode, Operand result, Operand arg1, Operand arg2) {
    Instruction *instr = (Instruction*) malloc(sizeof(Instruction));
    if (!instr) {
        fprintf(stderr, "Out of memory for IR instruction.\n");
        exit(1);
    }
    instr->opcode = opcode;
    instr->result = result;
    instr->arg1 = arg1;
    instr->arg2 = arg2;
    instr->next = NULL;
    
    
    
    
    
    
    
    if (is_global_declaration){
        if (global_declarations_head == NULL) {
            global_declarations_head = instr;
            global_declarations_tail = instr;
        } else {
            global_declarations_tail->next = instr;
            global_declarations_tail = instr;
        }
    }else{
        if (is_in_main_function) {
            if (main_ir_head == NULL) {
                main_ir_head = instr;
                main_ir_tail = instr;
            } else {
                main_ir_tail->next = instr;
                main_ir_tail = instr;
            }
        } else {
            if (other_funcs_ir_head == NULL) {
                other_funcs_ir_head = instr;
                other_funcs_ir_tail = instr;
            } else {
                other_funcs_ir_tail->next = instr;
                other_funcs_ir_tail = instr;
            }
        }
    }
}


void print_operand(FILE *fp, Operand op) {
    switch (op.type) {
        case OP_NONE: break;
        case OP_INT_CONST: fprintf(fp, "%d", op.val.int_val); break;
        case OP_FLOAT_CONST: fprintf(fp, "%f", op.val.float_val); break;
        case OP_CHAR_CONST: fprintf(fp, "%d", op.val.char_val); break;
        case OP_STRING_LITERAL: fprintf(fp, "\"%s\"", op.val.str_val); break;
        case OP_IDENTIFIER:
        case OP_TEMPORARY:
        case OP_LABEL: fprintf(fp, "%s", op.val.name); break;
    }
}


void print_ir_list(FILE *fp, Instruction *head) {
    Instruction *current = head;
    while (current) {
        switch (current->opcode) {
            case IR_HALT:
                fprintf(fp,"\tHALT\n");
                break;
            case IR_LABEL:
                fprintf(fp, "%s:\n", current->result.val.name);
                break;
            case IR_ASSIGN:
            case IR_CONST_ASSIGN:
                fprintf(fp, "\t%s ", current->opcode == IR_ASSIGN ? "ASSIGN" : "CONST_ASSIGN");
                print_operand(fp, current->result);
                fprintf(fp, ", ");
                print_operand(fp, current->arg1);
                fprintf(fp, "\n");
                break;
            case IR_CONCAT:
            case IR_ADD:
            case IR_SUB:
            case IR_MUL:
            case IR_DIV:
            case IR_MOD:
            case IR_SHL:
            case IR_SHR:
            case IR_EQ:
            case IR_NE:
            case IR_LT:
            case IR_GT:
            case IR_LE:
            case IR_GE:
            case IR_AND:
            case IR_OR:
            case IR_BIT_AND:
            case IR_BIT_OR:
            case IR_XOR:
                fprintf(fp, "\t%s ",
                        current->opcode == IR_CONCAT ? "CONCAT" :
                        current->opcode == IR_ADD ? "ADD" :
                        current->opcode == IR_SUB ? "SUB" :
                        current->opcode == IR_MUL ? "MUL" :
                        current->opcode == IR_DIV ? "DIV" :
                        current->opcode == IR_MOD ? "MOD" :
                        current->opcode == IR_SHL ? "SHL" :
                        current->opcode == IR_SHR ? "SHR" :
                        current->opcode == IR_EQ ? "EQ" :
                        current->opcode == IR_NE ? "NE" :
                        current->opcode == IR_LT ? "LT" :
                        current->opcode == IR_GT ? "GT" :
                        current->opcode == IR_LE ? "LE" :
                        current->opcode == IR_GE ? "GE" :
                        current->opcode == IR_AND ? "AND" :
                        current->opcode == IR_OR ? "OR" :
                        current->opcode == IR_BIT_AND ? "BIT_AND" :
                        current->opcode == IR_BIT_OR ? "BIT_OR" : "XOR");
                print_operand(fp, current->result);
                fprintf(fp, ", ");
                print_operand(fp, current->arg1);
                fprintf(fp, ", ");
                print_operand(fp, current->arg2);
                fprintf(fp, "\n");
                break;
            case IR_UNARY_MINUS:
            case IR_NOT:
            case IR_BIT_NOT:
            case IR_ADDR:
            case IR_DEREF:
                fprintf(fp, "\t%s ",
                        current->opcode == IR_UNARY_MINUS ? "UMINUS" :
                        current->opcode == IR_NOT ? "NOT" :
                        current->opcode == IR_BIT_NOT ? "BIT_NOT" :
                        current->opcode == IR_ADDR ? "ADDR" : "DEREF_LOAD");
                print_operand(fp, current->result);
                fprintf(fp, ", ");
                print_operand(fp, current->arg1);
                fprintf(fp, "\n");
                break;
            case IR_ALLOC_HEAP:
                fprintf(fp, "\tALLOC_HEAP ");
                print_operand(fp, current->result);
                fprintf(fp, ", ");
                print_operand(fp, current->arg1);
                fprintf(fp, "\n");
                break;
            case IR_FREE_HEAP:
                fprintf(fp, "\tFREE_HEAP ");
                print_operand(fp, current->arg1);
                fprintf(fp, "\n");
                break;
            case IR_ADDR_OF:
                fprintf(fp, "\tADDR_OF ");
                print_operand(fp, current->result);
                fprintf(fp, ", ");
                print_operand(fp, current->arg1);
                fprintf(fp, "\n");
                break;
            case IR_DEREF_LOAD:
                fprintf(fp, "\tDEREF_LOAD ");
                print_operand(fp, current->result);
                fprintf(fp, ", ");
                print_operand(fp, current->arg1);
                fprintf(fp, "\n");
                break;
            case IR_DEREF_STORE:
                fprintf(fp, "\tDEREF_STORE ");
                print_operand(fp, current->result);
                fprintf(fp, ", ");
                print_operand(fp, current->arg1);
                fprintf(fp, "\n");
                break;
            case IR_INDEX_LOAD:
            case IR_INDEX_STORE:
                fprintf(fp, "\t%s ", current->opcode == IR_INDEX_LOAD ? "INDEX_LOAD" : "INDEX_STORE");
                print_operand(fp, current->result);
                fprintf(fp, ", ");
                print_operand(fp, current->arg1);
                fprintf(fp, ", ");
                print_operand(fp, current->arg2);
                fprintf(fp, "\n");
                break;
            case IR_GOTO:
                fprintf(fp, "\tJUMP %s\n", current->result.val.name);
                break;
            case IR_IF_FALSE_GOTO:
                fprintf(fp, "\tJUMPF %s, ", current->result.val.name);
                print_operand(fp, current->arg1);
                fprintf(fp, "\n");
                break;
            case IR_IF_TRUE_GOTO:
                fprintf(fp, "\tJUMPT %s, ", current->result.val.name);
                print_operand(fp, current->arg1);
                fprintf(fp, "\n");
                break;
            case IR_CALL:
                fprintf(fp, "\tCALL ");
                fprintf(fp, "%s, %d,", current->arg1.val.name, current->arg2.val.int_val);
                print_operand(fp, current->result);
                fprintf(fp, "\n");
                break;
            case IR_PRINT:
                fprintf(fp, "\tPRINT ");
                print_operand(fp, current->arg1);
                fprintf(fp, "\n");
                break;
            case IR_PARAM:
                fprintf(fp, "\tPARAM ");
                print_operand(fp, current->arg1);
                fprintf(fp, "\n");
                break;
            case IR_RETURN:
                fprintf(fp, "\tRETURN ");
                print_operand(fp, current->arg1);
                fprintf(fp, "\n");
                break;
            case IR_NOP:
                fprintf(fp, "\tNOP\n");
                break;
            default:
                break;
        }
        current = current->next;
    }
}


void print_ir_to_file(const char *filename) {
    FILE *fp = fopen(filename, "w");
    if (!fp) {
        perror("Could not open 3AC output file");
        return;
    }
    
    fprintf(fp, "# --- Global DECLARATIONS ---\n");
    print_ir_list(fp, global_declarations_head);
    
    
    fprintf(fp, "# --- MAIN FUNCTION ---\n");
    print_ir_list(fp, main_ir_head);

    
    fprintf(fp, "\n# --- OTHER FUNCTIONS ---\n");
    print_ir_list(fp, other_funcs_ir_head);
    fclose(fp);
}

int is_parameter(const char *name) {
    if (!current_parameters) return 0;
    for (int i = 0; i < current_parameters->num_children; i++) {
        if (strcasecmp(current_parameters->children[i]->value, name) == 0) return 1;
    }
    return 0;
}

void generate_declaration(ASTNode *declarator, ASTNode *attrs, const char *name) {
    if (is_parameter(name)) return;
    Type* base_type = get_base_type_from_specifiers(attrs);
    Type* type = build_declarator_type(base_type, declarator);
    Operand var_op = create_operand_identifier(name);
    if (type->kind == TYPE_ARRAY) {
        emit(IR_ALLOC_HEAP, var_op, create_operand_int(get_type_size(type)), create_operand_none());
    } else if (type->kind == TYPE_BASE) {
        ASTNode* initializer = NULL;
        for (int i = 0; i < attrs->num_children; i++) {
            if (strcmp(attrs->children[i]->node_type, "Initial") == 0) {
                initializer = attrs->children[i]->children[0];
                break;
            }
        }
        if (initializer && initializer->num_children > 0) {
            emit(IR_ASSIGN, var_op, Generate_IR(initializer->children[0]), create_operand_none());
        } else if (strncmp(type->data.base_info.base_name, "FIXED", 5) == 0) {
            emit(IR_ASSIGN, var_op, create_operand_int(0), create_operand_none());
        } else if (strncmp(type->data.base_info.base_name, "FLOAT", 5) == 0) {
            emit(IR_ASSIGN, var_op, create_operand_float(0.0), create_operand_none());
        } else if (strcmp(type->data.base_info.base_name, "CHARACTER") == 0) {
            emit(IR_ASSIGN, var_op, create_operand_char(0), create_operand_none());
        } else if (strcmp(type->data.base_info.base_name, "BIT") == 0) {
            emit(IR_ASSIGN, var_op, create_operand_int(0), create_operand_none());
        }
    }
    free_type(type);
}

void generate_procedure(ASTNode *node) {
    char* func_name = get_declarator_name(node);
    ASTNode* procedure = node->children[1];
    ASTNode* options = procedure->children[1];
    int old_global_declaration = is_global_declaration;
    int old_main_function = is_in_main_function;
    ASTNode* old_parameters = current_parameters;
    is_global_declaration = 0;
    is_in_main_function = 0;
    current_parameters = NULL;
    for (int i = 0; i < options->num_children; i++) {
        ASTNode* option = options->children[i];
        if (strcmp(option->node_type, "Option") == 0 && strcmp(option->value, "MAIN") == 0)
            is_in_main_function = 1;
    }
    emit(IR_LABEL, create_operand_label_named(func_name), create_operand_none(), create_operand_none());
    if (procedure->children[0]) {
        current_parameters = procedure->children[0]->children[0];
        for (int i = 0; i < current_parameters->num_children; i++) {
            emit(IR_ASSIGN, create_operand_identifier(current_parameters->children[i]->value), create_operand_argument(i), create_operand_none());
        }
    }
    Generate_IR(procedure->children[2]);
    Symbol* function_entry = lookup_symbol(func_name);
    if (is_in_main_function) {
        emit(IR_HALT, create_operand_none(), create_operand_none(), create_operand_none());
    } else if (function_entry && function_entry->type->kind == TYPE_FUNCTION && function_entry->type->data.function_info.return_type->kind == TYPE_VOID) {
        emit(IR_RETURN, create_operand_none(), create_operand_none(), create_operand_none());
    }
    is_global_declaration = old_global_declaration;
    is_in_main_function = old_main_function;
    current_parameters = old_parameters;
    free(func_name);
}

void generate_labeled_statement(ASTNode *node) {
    ASTNode* label_list = node->children[0];
    ASTNode* stmt = node->children[1];
    if (strcmp(stmt->node_type, "Procedure") == 0) {
        generate_procedure(node);
        return;
    }
    for (int i = 0; i < label_list->num_children; i++) {
        emit(IR_LABEL, create_operand_label_named(label_list->children[i]->value), create_operand_none(), create_operand_none());
    }
    Generate_IR(stmt);
}

void generate_return(ASTNode *node) {
    if (is_in_main_function) {
        emit(IR_HALT, create_operand_none(), create_operand_none(), create_operand_none());
    } else {
        Operand arg1_op = node->num_children > 0 ? Generate_IR(node->children[0]) : create_operand_none();
        emit(IR_RETURN, create_operand_none(), arg1_op, create_operand_none());
    }
}

static void emit_params_for_call(ASTNode* arg_list_node, int* count) {
    if (!arg_list_node) return;
    *count = arg_list_node->num_children;
    Operand* params = malloc(*count * sizeof(Operand));
    for (int i = 0; i < *count; i++) {
        Operand param_op = Generate_IR(arg_list_node->children[i]);
        params[i] = create_operand_temp();
        emit(IR_ASSIGN, params[i], param_op, create_operand_none());
    }
    for (int i = 0; i < *count; i++) emit(IR_PARAM, create_operand_none(), params[i], create_operand_none());
    free(params);
}

Operand generate_call(ASTNode *node) {
    int num_args = 0;
    emit_params_for_call(node->num_children > 0 ? node->children[0] : NULL, &num_args);
    Operand result_op = create_operand_temp();
    emit(IR_CALL, result_op, create_operand_identifier(node->value), create_operand_int(num_args));
    return result_op;
}

void generate_call_statement(ASTNode *node) {
    ASTNode* ref = node->children[0];
    if (strcmp(ref->node_type, "Identifier") != 0 && strcmp(ref->node_type, "CallOrSubscript") != 0) {
        fprintf(stderr, "IR Generation Error: Unsupported procedure call.\n");
        return;
    }
    Symbol* sym = lookup_symbol(ref->value);
    if (!sym || sym->kind != SYM_FUNCTION) {
        fprintf(stderr, "IR Generation Error: '%s' is not a procedure.\n", ref->value);
        return;
    }
    generate_call(ref);
}

Operand generate_string_literal(ASTNode *node) {
    int len = strlen(node->value);
    char* str = malloc(len);
    int j = 0;
    for (int i = 1; i < len - 1; i++) {
        if (node->value[i] == '\'' && node->value[i + 1] == '\'') i++;
        str[j++] = node->value[i];
    }
    str[j] = '\0';
    Operand result_op = create_operand_temp();
    emit(IR_CONST_ASSIGN, result_op, create_operand_string(str), create_operand_none());
    free(str);
    return result_op;
}

void generate_put(ASTNode *node) {
    ASTNode* options = node->children[0];
    for (int i = 0; i < options->num_children; i++) {
        ASTNode* option = options->children[i];
        if (strcmp(option->node_type, "List") == 0) {
            ASTNode* expr_list = option->children[0];
            for (int j = 0; j < expr_list->num_children; j++) {
                emit(IR_PRINT, create_operand_none(), Generate_IR(expr_list->children[j]), create_operand_none());
            }
        } else if (strcmp(option->node_type, "Edit") == 0) {
            fprintf(stderr, "IR Generation Error: PUT EDIT is not supported.\n");
        }
    }
}

static Operand array_offset(ASTNode* node) {
    ASTNode* indices = node->children[0];
    if (!node->type || node->type->kind == TYPE_ARRAY || indices->num_children != 1) {
        fprintf(stderr, "IR Generation Error: Unsupported array access.\n");
        return create_operand_none();
    }
    Operand index_op = Generate_IR(indices->children[0]);
    Operand adjusted_index = create_operand_temp();
    emit(IR_SUB, adjusted_index, index_op, create_operand_int(1));
    Operand offset_op = create_operand_temp();
    emit(IR_MUL, offset_op, adjusted_index, create_operand_int(get_type_size(node->type)));
    return offset_op;
}

static Operand member_offset(ASTNode* node) {
    ASTNode* member = node->children[1];
    int offset = get_member_offset(node->children[0]->type, member->value);
    if (offset == -1) {
        fprintf(stderr, "IR Generation Error: Member '%s' not found in struct.\n", member->value);
        return create_operand_none();
    }
    if (strcmp(member->node_type, "CallOrSubscript") != 0) return create_operand_int(offset);
    Operand element_op = array_offset(member);
    if (element_op.type == OP_NONE) return element_op;
    Operand offset_op = create_operand_temp();
    emit(IR_ADD, offset_op, element_op, create_operand_int(offset));
    return offset_op;
}

Operand generate_call_or_subscript(ASTNode *node) {
    Symbol* sym = lookup_symbol(node->value);
    if (sym && sym->kind == SYM_FUNCTION) return generate_call(node);
    Operand offset_op = array_offset(node);
    if (offset_op.type == OP_NONE) return offset_op;
    Operand result_op = create_operand_temp();
    emit(IR_INDEX_LOAD, result_op, create_operand_identifier(node->value), offset_op);
    return result_op;
}

void generate_select(ASTNode *node) {
    Operand select_val = Generate_IR(node->children[0]);
    Operand end_label = create_operand_label();
    Operand default_label = create_operand_none();
    ASTNode* when_list = node->children[1];
    ASTNode* otherwise = node->children[2];
    int count = when_list->num_children;
    Operand* when_labels = malloc(count * sizeof(Operand));
    for (int i = 0; i < count; i++) when_labels[i] = create_operand_label();
    if (otherwise) default_label = create_operand_label();
    for (int i = 0; i < count; i++) {
        ASTNode* expr_list = when_list->children[i]->children[0];
        for (int j = 0; j < expr_list->num_children; j++) {
            Operand when_val = Generate_IR(expr_list->children[j]);
            Operand condition = when_val;
            if (select_val.type != OP_NONE) {
                condition = create_operand_temp();
                emit(IR_EQ, condition, select_val, when_val);
            }
            emit(IR_IF_TRUE_GOTO, when_labels[i], condition, create_operand_none());
        }
    }
    emit(IR_GOTO, otherwise ? default_label : end_label, create_operand_none(), create_operand_none());
    for (int i = 0; i < count; i++) {
        emit(IR_LABEL, when_labels[i], create_operand_none(), create_operand_none());
        Generate_IR(when_list->children[i]->children[1]);
        emit(IR_GOTO, end_label, create_operand_none(), create_operand_none());
    }
    if (otherwise) {
        emit(IR_LABEL, default_label, create_operand_none(), create_operand_none());
        Generate_IR(otherwise->children[0]);
    }
    emit(IR_LABEL, end_label, create_operand_none(), create_operand_none());
    free(when_labels);
}

/* There is no power instruction, so multiply in a loop.
   Only correct for whole-number exponents >= 0. */
static Operand generate_power(Operand base, Operand exponent) {
    Operand result_op = create_operand_temp();
    Operand count_op = create_operand_temp();
    Operand cond_op = create_operand_temp();
    Operand product_op = create_operand_temp();
    Operand next_op = create_operand_temp();
    Operand label_start = create_operand_label();
    Operand label_end = create_operand_label();
    emit(IR_ASSIGN, result_op, create_operand_int(1), create_operand_none());
    emit(IR_ASSIGN, count_op, exponent, create_operand_none());
    emit(IR_LABEL, label_start, create_operand_none(), create_operand_none());
    emit(IR_GT, cond_op, count_op, create_operand_int(0));
    emit(IR_IF_FALSE_GOTO, label_end, cond_op, create_operand_none());
    emit(IR_MUL, product_op, result_op, base);
    emit(IR_ASSIGN, result_op, product_op, create_operand_none());
    emit(IR_SUB, next_op, count_op, create_operand_int(1));
    emit(IR_ASSIGN, count_op, next_op, create_operand_none());
    emit(IR_GOTO, label_start, create_operand_none(), create_operand_none());
    emit(IR_LABEL, label_end, create_operand_none(), create_operand_none());
    return result_op;
}

Operand Generate_IR(ASTNode *node) {
    if (!node) return create_operand_none();
    Operand result_op = create_operand_none();
    Operand arg1_op, arg2_op;
    if (strcmp(node->node_type, "Program") == 0 || strcmp(node->node_type, "StatementList") == 0 || strcmp(node->node_type, "EmptyStatement") == 0 || strcmp(node->node_type, "ExpressionList") == 0 || strcmp(node->node_type, "DoStatement") == 0) {
        for (int i = 0; i < node->num_children; i++) Generate_IR(node->children[i]);
        return result_op;
    }
    if (strcmp(node->node_type, "Declaration") == 0) {
        ASTNode* declarator_list = node->children[0];
        for (int i = 0; i < declarator_list->num_children; i++) {
            ASTNode* current_decl = declarator_list->children[i];
            if (strcmp(current_decl->node_type, "Declarator") == 0 && current_decl->num_children == 2 && strcmp(current_decl->children[0]->node_type, "Level") == 0 && atoi(current_decl->children[0]->value) == 1) {
                char* name = get_declarator_name(current_decl);
                Type* struct_type = create_aggregate_type(TYPE_STRUCT, name);
                calculate_struct_layout(struct_type, declarator_list);
                emit(IR_ALLOC_HEAP, create_operand_identifier(name), create_operand_int(get_type_size(struct_type)), create_operand_none());
                free_type(struct_type);
                free(name);
            } else if (strcmp(current_decl->node_type, "Declarator") == 0 && current_decl->num_children == 1) {
                generate_declaration(current_decl, current_decl->children[0], current_decl->value);
            } else if (strcmp(current_decl->node_type, "DeclaratorGroup") == 0 && current_decl->num_children == 2) {
                ASTNode* id_list = current_decl->children[0];
                for (int j = 0; j < id_list->num_children; j++) generate_declaration(current_decl, current_decl->children[1], id_list->children[j]->value);
            }
        }
        return result_op;
    }
    if (strcmp(node->node_type, "Identifier") == 0) {
        result_op = create_operand_identifier(node->value);
    } else if (strcmp(node->node_type, "IntConstant") == 0) {
        result_op = create_operand_int(atoi(node->value));
    } else if (strcmp(node->node_type, "FloatConstant") == 0) {
        result_op = create_operand_float(atof(node->value));
    } else if (strcmp(node->node_type, "CharConstant") == 0) {
        result_op = create_operand_char(node->value[1]);
    } else if (strcmp(node->node_type, "StringLiteral") == 0) {
        result_op = generate_string_literal(node);
    } else if (strcmp(node->node_type, "BinaryConstant") == 0) {
        result_op = create_operand_int(strtol(node->value, NULL, 2));
    } else if (strcmp(node->node_type, "BitString") == 0) {
        result_op = create_operand_int(strtol(node->value + 1, NULL, 2));
    } else if (strcmp(node->node_type, "Assignment") == 0) {
        arg1_op = Generate_IR(node->children[1]);
        ASTNode* lhs = node->children[0];
        if (strcmp(lhs->node_type, "CallOrSubscript") == 0) {
            Operand offset_op = array_offset(lhs);
            if (offset_op.type != OP_NONE) emit(IR_INDEX_STORE, create_operand_identifier(lhs->value), offset_op, arg1_op);
            result_op = arg1_op;
        } else if (strcmp(lhs->node_type, "MemberAccess") == 0) {
            Operand struct_op = Generate_IR(lhs->children[0]);
            Operand offset_op = member_offset(lhs);
            if (offset_op.type != OP_NONE) emit(IR_INDEX_STORE, struct_op, offset_op, arg1_op);
            result_op = arg1_op;
        } else if (strcmp(lhs->node_type, "Identifier") == 0) {
            result_op = Generate_IR(lhs);
            emit(IR_ASSIGN, result_op, arg1_op, create_operand_none());
        } else fprintf(stderr, "IR Generation Error: Unsupported assignment target.\n");
    } else if (strcmp(node->node_type, "BinaryOp") == 0) {
        arg1_op = Generate_IR(node->children[0]);
        arg2_op = Generate_IR(node->children[1]);
        if (strcmp(node->value, "**") == 0) return generate_power(arg1_op, arg2_op);
        result_op = create_operand_temp();
        OpCode op_code;
        if (strcmp(node->value, "+") == 0) op_code = IR_ADD;
        else if (strcmp(node->value, "-") == 0) op_code = IR_SUB;
        else if (strcmp(node->value, "*") == 0) op_code = IR_MUL;
        else if (strcmp(node->value, "/") == 0) op_code = IR_DIV;
        else if (strcmp(node->value, "=") == 0) op_code = IR_EQ;
        else if (strcmp(node->value, "NE") == 0) op_code = IR_NE;
        else if (strcmp(node->value, "<") == 0) op_code = IR_LT;
        else if (strcmp(node->value, ">") == 0) op_code = IR_GT;
        else if (strcmp(node->value, "<=") == 0 || strcmp(node->value, "NGT") == 0) op_code = IR_LE;
        else if (strcmp(node->value, ">=") == 0 || strcmp(node->value, "NLT") == 0) op_code = IR_GE;
        else if (strcmp(node->value, "&") == 0) op_code = IR_AND;
        else if (strcmp(node->value, "|") == 0) op_code = IR_OR;
        else if (strcmp(node->value, "||") == 0) op_code = IR_CONCAT;
        else {
            fprintf(stderr, "IR Generation Error: Unknown binary operator '%s'\n", node->value);
            return create_operand_none();
        }
        emit(op_code, result_op, arg1_op, arg2_op);
    } else if (strcmp(node->node_type, "UnaryOp") == 0) {
        arg1_op = Generate_IR(node->children[0]);
        if (strcmp(node->value, "+") == 0) return arg1_op;
        result_op = create_operand_temp();
        if (strcmp(node->value, "-") == 0) emit(IR_UNARY_MINUS, result_op, arg1_op, create_operand_none());
        else if (strcmp(node->value, "NOT") == 0) emit(IR_EQ, result_op, arg1_op, create_operand_int(0));
        else {
            fprintf(stderr, "IR Generation Error: Unknown unary operator '%s'\n", node->value);
            return create_operand_none();
        }
    } else if (strcmp(node->node_type, "CallOrSubscript") == 0) {
        result_op = generate_call_or_subscript(node);
    } else if (strcmp(node->node_type, "CallStatement") == 0) {
        generate_call_statement(node);
    } else if (strcmp(node->node_type, "MemberAccess") == 0) {
        Operand struct_op = Generate_IR(node->children[0]);
        Operand offset_op = member_offset(node);
        if (offset_op.type != OP_NONE) {
            result_op = create_operand_temp();
            emit(IR_INDEX_LOAD, result_op, struct_op, offset_op);
        }
    } else if (strcmp(node->node_type, "IfStatement") == 0) {
        Operand cond_op = Generate_IR(node->children[0]);
        Operand label_end = create_operand_label();
        emit(IR_IF_FALSE_GOTO, label_end, cond_op, create_operand_none());
        Generate_IR(node->children[1]);
        emit(IR_LABEL, label_end, create_operand_none(), create_operand_none());
    } else if (strcmp(node->node_type, "IfElseStatement") == 0) {
        Operand cond_op = Generate_IR(node->children[0]);
        Operand label_else = create_operand_label();
        Operand label_end = create_operand_label();
        emit(IR_IF_FALSE_GOTO, label_else, cond_op, create_operand_none());
        Generate_IR(node->children[1]);
        emit(IR_GOTO, label_end, create_operand_none(), create_operand_none());
        emit(IR_LABEL, label_else, create_operand_none(), create_operand_none());
        Generate_IR(node->children[2]);
        emit(IR_LABEL, label_end, create_operand_none(), create_operand_none());
    } else if (strcmp(node->node_type, "DoWhileStatement") == 0) {
        Operand label_loop_cond = create_operand_label();
        Operand label_loop_body = create_operand_label();
        Operand label_loop_end = create_operand_label();
        Operand old_break_label = current_break_label;
        Operand old_continue_label = current_continue_label;
        current_break_label = label_loop_end;
        current_continue_label = label_loop_cond;
        emit(IR_GOTO, label_loop_cond, create_operand_none(), create_operand_none());
        emit(IR_LABEL, label_loop_body, create_operand_none(), create_operand_none());
        Generate_IR(node->children[1]);
        emit(IR_LABEL, label_loop_cond, create_operand_none(), create_operand_none());
        Operand cond_op = Generate_IR(node->children[0]);
        emit(IR_IF_FALSE_GOTO, label_loop_end, cond_op, create_operand_none());
        emit(IR_GOTO, label_loop_body, create_operand_none(), create_operand_none());
        emit(IR_LABEL, label_loop_end, create_operand_none(), create_operand_none());
        current_break_label = old_break_label;
        current_continue_label = old_continue_label;
    } else if (strcmp(node->node_type, "DoUntilStatement") == 0) {
        Operand label_loop_start = create_operand_label();
        Operand label_loop_cond = create_operand_label();
        Operand label_loop_end = create_operand_label();
        Operand old_break_label = current_break_label;
        Operand old_continue_label = current_continue_label;
        current_break_label = label_loop_end;
        current_continue_label = label_loop_cond;
        emit(IR_LABEL, label_loop_start, create_operand_none(), create_operand_none());
        Generate_IR(node->children[1]);
        emit(IR_LABEL, label_loop_cond, create_operand_none(), create_operand_none());
        Operand cond_op = Generate_IR(node->children[0]);
        emit(IR_IF_TRUE_GOTO, label_loop_end, cond_op, create_operand_none());
        emit(IR_GOTO, label_loop_start, create_operand_none(), create_operand_none());
        emit(IR_LABEL, label_loop_end, create_operand_none(), create_operand_none());
        current_break_label = old_break_label;
        current_continue_label = old_continue_label;
    } else if (strcmp(node->node_type, "DoToStatement") == 0) {
        Operand label_loop_cond = create_operand_label();
        Operand label_loop_incr = create_operand_label();
        Operand label_loop_body = create_operand_label();
        Operand label_loop_end = create_operand_label();
        if (strcmp(node->children[0]->node_type, "Identifier") != 0) {
            fprintf(stderr, "IR Generation Error: Unsupported loop control variable.\n");
            return create_operand_none();
        }
        Operand old_break_label = current_break_label;
        Operand old_continue_label = current_continue_label;
        current_break_label = label_loop_end;
        current_continue_label = label_loop_incr;
        Operand var_op = Generate_IR(node->children[0]);
        Operand start_op = Generate_IR(node->children[1]);
        emit(IR_ASSIGN, var_op, start_op, create_operand_none());
        Operand end_op = create_operand_temp();
        emit(IR_ASSIGN, end_op, Generate_IR(node->children[2]), create_operand_none());
        Operand step_op = create_operand_temp();
        emit(IR_ASSIGN, step_op, node->children[3] ? Generate_IR(node->children[3]->children[0]) : create_operand_int(1), create_operand_none());
        emit(IR_GOTO, label_loop_cond, create_operand_none(), create_operand_none());
        emit(IR_LABEL, label_loop_body, create_operand_none(), create_operand_none());
        Generate_IR(node->children[4]);
        emit(IR_LABEL, label_loop_incr, create_operand_none(), create_operand_none());
        Operand incr_op = create_operand_temp();
        emit(IR_ADD, incr_op, var_op, step_op);
        emit(IR_ASSIGN, var_op, incr_op, create_operand_none());
        emit(IR_LABEL, label_loop_cond, create_operand_none(), create_operand_none());
        Operand positive_step = create_operand_temp();
        Operand negative_step = create_operand_temp();
        Operand ascending_cond = create_operand_temp();
        Operand descending_cond = create_operand_temp();
        Operand ascending_op = create_operand_temp();
        Operand descending_op = create_operand_temp();
        Operand cond_op = create_operand_temp();
        emit(IR_GT, positive_step, step_op, create_operand_int(0));
        emit(IR_LT, negative_step, step_op, create_operand_int(0));
        emit(IR_LE, ascending_cond, var_op, end_op);
        emit(IR_GE, descending_cond, var_op, end_op);
        emit(IR_AND, ascending_op, positive_step, ascending_cond);
        emit(IR_AND, descending_op, negative_step, descending_cond);
        emit(IR_OR, cond_op, ascending_op, descending_op);
        emit(IR_IF_FALSE_GOTO, label_loop_end, cond_op, create_operand_none());
        emit(IR_GOTO, label_loop_body, create_operand_none(), create_operand_none());
        emit(IR_LABEL, label_loop_end, create_operand_none(), create_operand_none());
        current_break_label = old_break_label;
        current_continue_label = old_continue_label;
    } else if (strcmp(node->node_type, "LeaveStatement") == 0) {
        if (node->children[0]) fprintf(stderr, "Error: Labeled LEAVE is not supported.\n");
        else if (current_break_label.type == OP_NONE) fprintf(stderr, "Error: LEAVE statement outside of loop.\n");
        else emit(IR_GOTO, current_break_label, create_operand_none(), create_operand_none());
    } else if (strcmp(node->node_type, "IterateStatement") == 0) {
        if (node->children[0]) fprintf(stderr, "Error: Labeled ITERATE is not supported.\n");
        else if (current_continue_label.type == OP_NONE) fprintf(stderr, "Error: ITERATE statement outside of loop.\n");
        else emit(IR_GOTO, current_continue_label, create_operand_none(), create_operand_none());
    } else if (strcmp(node->node_type, "SelectStatement") == 0) {
        generate_select(node);
    } else if (strcmp(node->node_type, "LabeledStatement") == 0) {
        generate_labeled_statement(node);
    } else if (strcmp(node->node_type, "GotoStatement") == 0) {
        emit(IR_GOTO, create_operand_label_named(node->value), create_operand_none(), create_operand_none());
    } else if (strcmp(node->node_type, "Return") == 0) {
        generate_return(node);
    } else if (strcmp(node->node_type, "PutStatement") == 0) {
        generate_put(node);
    } else {
        fprintf(stderr, "IR Generation Error: Unsupported node '%s'.\n", node->node_type);
    }
    return result_op;
}
