#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "symbol_table.h"

#define MAX_SCOPE_DEPTH 100

Symbol* scope_stack[MAX_SCOPE_DEPTH];
int current_scope_level = -1;

void init_symbol_table() {
    current_scope_level = -1;
    enter_scope();
}

void insert_symbol(const char *name, Type *type, int kind) {

    if (current_scope_level < 0) return;

    for (Symbol *s = scope_stack[current_scope_level]; s != NULL; s = s->next) {
        if (strcasecmp(s->name, name) == 0) {

            fprintf(stderr, "Semantic Error: Redeclaration of identifier '%s'.\n", name);
            return;
        }
    }

    Symbol *new_symbol = (Symbol*) malloc(sizeof(Symbol));
    if (!new_symbol) {
        fprintf(stderr, "Fatal: Out of memory for new symbol\n");
        exit(1);
    }
    new_symbol->name = strdup(name);
    new_symbol->kind = kind;
    new_symbol->type = type;
    new_symbol->next = scope_stack[current_scope_level];
    scope_stack[current_scope_level] = new_symbol;
}

Symbol* lookup_symbol(const char *name) {

    for (int i = current_scope_level; i >= 0; i--) {
        for (Symbol *s = scope_stack[i]; s != NULL; s = s->next) {
            if (strcasecmp(s->name, name) == 0) {

                return s;
            }
        }
    }
    return NULL;
}

void enter_scope() {
    if (current_scope_level < MAX_SCOPE_DEPTH - 1) {
        current_scope_level++;
        scope_stack[current_scope_level] = NULL;
    } else {
        fprintf(stderr, "Fatal: Maximum scope depth exceeded.\n");
        exit(1);
    }
}

void leave_scope() {
     if (current_scope_level > 0) {

         Symbol *current = scope_stack[current_scope_level];
         while (current) {
             Symbol *temp = current;
             current = current->next;
             free(temp->name);

             free(temp);
         }
         scope_stack[current_scope_level] = NULL;
         current_scope_level--;
    }
}

void add_parameters_to_scope(Symbol* params) {
    Symbol* current = params;
    while (current) {

        insert_symbol(current->name, current->type, current->kind);
        current = current->next;
    }
}

void cleanup_symbol_table() {
    for (int i = 0; i <= current_scope_level; i++) {
        Symbol *current = scope_stack[i];
        while (current) {
            Symbol *temp = current;
            current = current->next;

            free_type(temp->type);
            free(temp->name);
            free(temp);
        }
        scope_stack[i] = NULL;
    }
    current_scope_level = -1;
}

void print_struct_members(Type* struct_type) {
    if (!struct_type || (struct_type->kind != TYPE_STRUCT)) {
        printf("Not a struct type.\n");
        return;
    }

    StructMember* member = struct_type->data.record_info.members;
    printf("\n\t\t\tMembers of %s:\n", struct_type->data.record_info.name ? struct_type->data.record_info.name : "(anonymous)");
    while (member) {
        printf("\t\t\t  Name: %s, Type: ", member->name);
        print_type(member->type);
        printf(", Offset: %d bytes\n", member->offset);
        member = member->next;
    }
}
void print_type(Type *type) {
    if (!type) {
        printf("(unknown type)");
        return;
    }
    switch (type->kind) {
        case TYPE_BASE:
            if (type->data.base_info.complex) printf("COMPLEX ");
            printf("%s", type->data.base_info.base_name);
            if (type->data.base_info.precision > 0) {
                printf("(%d", type->data.base_info.precision);
                if (type->data.base_info.scale != 0)
                    printf(",%d", type->data.base_info.scale);
                printf(")");
            }
            if (type->data.base_info.varying) printf(" VARYING");
            break;
        case TYPE_POINTER:
            printf("POINTER");
            break;
        case TYPE_FUNCTION:
            printf("function(");
            Symbol *param = type->data.function_info.params;
            if (param == NULL) {
                printf("void");
            } else {
                while (param) {
                    print_type(param->type);
                    if (param->name && strlen(param->name) > 0) {
                        printf(" %s", param->name);
                    }
                    param = param->next;
                    if (param) {
                        printf(", ");
                    }
                }
            }
            printf(") returning ");
            print_type(type->data.function_info.return_type);
            break;
        case TYPE_ARRAY:
            print_type(type->data.array_info.element_type);
            printf("[%d]", type->data.array_info.size);
            break;
        case TYPE_STRUCT:
            printf("struct");
            if (type->data.record_info.name) {
                printf(" %s", type->data.record_info.name);
            }else {
                printf(" (anonymous)");
            }
            printf(" with size [%d] bytes",type->size);
            print_struct_members(type);
            break;
        case TYPE_VOID:
            printf("void");
            break;
        default:
            printf("(complex type)");
    }
}
void print_symbol_table() {
    printf("\n--- Symbol Table Contents ---\n");
    for (int i = 0; i <= current_scope_level; i++) {
        printf("--- Scope Level %d ---\n", i);
        if (scope_stack[i] == NULL) {
            printf("  (empty)\n");
        } else {
            Symbol *s = scope_stack[i];
            while (s != NULL) {
                printf("  Name: %-15s, Kind: %s", s->name,
                       (s->kind == SYM_VARIABLE) ? "VARIABLE" :
                       (s->kind == SYM_FUNCTION) ? "FUNCTION" :
                       "UNKNOWN");
                printf(", Type: ");
                print_type(s->type);
                printf("\n");
                s = s->next;
            }
        }
    }
    printf("-----------------------------\n");
}

int get_type_size(Type* type) {
    if (!type) return 0;
    if (type->size > 0) return type->size;

    switch (type->kind) {
        case TYPE_BASE: {
            const char *name = type->data.base_info.base_name;
            int precision = type->data.base_info.precision;
            int size = 4;

            if (strcasecmp(name, "FIXED BINARY") == 0 || strcasecmp(name, "FIXED") == 0) {
                if (precision <= 0) precision = 15;
                size = precision <= 15 ? 2 : precision <= 31 ? 4 : 8;
            } else if (strcasecmp(name, "FIXED DECIMAL") == 0) {
                if (precision <= 0) precision = 5;
                size = precision / 2 + 1;
            } else if (strcasecmp(name, "FLOAT BINARY") == 0) {
                size = precision <= 24 ? 4 : 8;
            } else if (strcasecmp(name, "FLOAT DECIMAL") == 0 || strcasecmp(name, "FLOAT") == 0) {
                size = precision <= 6 ? 4 : 8;
            } else if (strcasecmp(name, "CHARACTER") == 0) {
                size = precision > 0 ? precision : 1;
                if (type->data.base_info.varying) size += 2;
            } else if (strcasecmp(name, "BIT") == 0) {
                if (precision <= 0) precision = 1;
                size = (precision - 1) / 8 + 1;
            }

            if (type->data.base_info.complex) size *= 2;
            return size;
        }
        case TYPE_POINTER:
            return 8;
        case TYPE_STRUCT:

            return type->size;
        case TYPE_ARRAY:
             return type->data.array_info.size * get_type_size(type->data.array_info.element_type);
        default:
            return 0;
    }
}

Type* create_base_type(const char *base_name) {
    Type *new_type = (Type*) malloc(sizeof(Type));
    new_type->kind = TYPE_BASE;
    new_type->size = 0;
    new_type->data.base_info.base_name = strdup(base_name);
    new_type->data.base_info.precision = 0;
    new_type->data.base_info.scale = 0;
    new_type->data.base_info.varying = 0;
    new_type->data.base_info.complex = 0;
    return new_type;
}

Type* create_array_type(Type *element_type, int size) {
    Type *new_type = (Type*) malloc(sizeof(Type));
    new_type->kind = TYPE_ARRAY;
    new_type->size = 0;
    new_type->data.array_info.element_type = element_type;
    new_type->data.array_info.size = size;
    return new_type;
}

Type* create_aggregate_type(int kind, const char *name) {
    Type *new_type = (Type*) malloc(sizeof(Type));
    new_type->kind = kind;
    new_type->data.record_info.name = name ? strdup(name) : NULL;
    new_type->data.record_info.members = NULL;
    new_type->size = 0;
    return new_type;
}

Type* create_pointer_type() {
    Type *new_type = (Type*) malloc(sizeof(Type));
    new_type->kind = TYPE_POINTER;
    new_type->size = 8;
    return new_type;
}

Type* create_function_type(Type *return_type, Symbol *params) {
    Type *new_type = (Type*) malloc(sizeof(Type));
    new_type->kind = TYPE_FUNCTION;
    new_type->size = 0;
    new_type->data.function_info.return_type = return_type;
    new_type->data.function_info.params = params;
    return new_type;
}

void free_type(Type *type) {
    if (!type) return;

    switch (type->kind) {
        case TYPE_BASE:
            free(type->data.base_info.base_name);
            break;
        case TYPE_ARRAY:

            free_type(type->data.array_info.element_type);
            break;
        case TYPE_POINTER:
        case TYPE_VOID:
            break;
        case TYPE_FUNCTION:
            free_type(type->data.function_info.return_type);
            Symbol *param = type->data.function_info.params;
            while (param) {
                Symbol *temp = param;
                param = param->next;
                free(temp->name);
                free_type(temp->type);
                free(temp);
            }
            break;
        case TYPE_STRUCT:
            if (type->data.record_info.name) free(type->data.record_info.name);
            StructMember *member = type->data.record_info.members;
            while (member) {
                StructMember *temp = member;
                member = member->next;
                free(temp->name);
                free_type(temp->type);
                free(temp);
            }
            break;
    }
    free(type);
}

StructMember* get_struct_member(Type* struct_type, const char* member_name) {
    if (!struct_type || (struct_type->kind != TYPE_STRUCT)) {
        return NULL;
    }

    StructMember* current_member = struct_type->data.record_info.members;
    while (current_member) {
        if (strcasecmp(current_member->name, member_name) == 0) {
            return current_member;
        }
        current_member = current_member->next;
    }

    return NULL;
}
