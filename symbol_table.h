#ifndef SYMBOL_TABLE_H
#define SYMBOL_TABLE_H

typedef struct StructMember {
    char* name;
    struct Type* type;
    int offset;
    struct StructMember* next;
} StructMember;

typedef struct Type {
    enum {
        TYPE_BASE,
        TYPE_ARRAY,
        TYPE_POINTER,
        TYPE_FUNCTION,
        TYPE_STRUCT,
        TYPE_VOID
    } kind;
    int size;
    union {
        struct {
            char *base_name;
            int precision;
            int scale;
            int varying;
            int complex;
        } base_info;
        struct { struct Type *element_type; int size; } array_info;
        struct {
            char *name;
            struct StructMember *members;
        } record_info;
        struct {
            struct Type *return_type;
            struct Symbol *params;
        } function_info;
    } data;
} Type;

typedef struct Symbol {
    enum {
        SYM_VARIABLE,
        SYM_FUNCTION
    } kind;
    char *name;
    Type *type;
    struct Symbol *next;
} Symbol;

void init_symbol_table();

void insert_symbol(const char *name, Type *type, int kind);

Symbol* lookup_symbol(const char *name);

void print_symbol_table();

void enter_scope();
void leave_scope();
void add_parameters_to_scope(Symbol* params);

void cleanup_symbol_table();

Type* create_base_type(const char *base_name);
Type* create_array_type(Type *element_type, int size);
Type* create_pointer_type();
Type* create_function_type(Type *return_type, Symbol *params);
Type* create_aggregate_type(int kind, const char *name);
void free_type(Type *type);
int get_type_size(Type* type);
void print_type(Type *type);
StructMember* get_struct_member(Type* struct_type, const char* member_name);

#endif
