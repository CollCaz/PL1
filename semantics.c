#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "semantics.h"
#include <strings.h>

Type* get_base_type_from_specifiers(ASTNode* specifiers_node) {
    const char *base_name = "FIXED";
    const char *radix = NULL;
    int precision = 0;
    int scale = 0;
    int varying = 0;
    int complex = 0;
    int type_found = 0;

    if (!specifiers_node) {
        return create_base_type("FIXED BINARY");
    }

    for (int i = 0; i < specifiers_node->num_children; i++) {
        ASTNode *current = specifiers_node->children[i];

        if (strcmp(current->node_type, "Attribute") == 0) {
            if (strcmp(current->value, "FIXED") == 0 ||
                strcmp(current->value, "FLOAT") == 0 ||
                strcmp(current->value, "CHARACTER") == 0 ||
                strcmp(current->value, "BIT") == 0) {
                base_name = current->value;
                type_found = 1;
            } else if (strcmp(current->value, "BINARY") == 0 ||
                       strcmp(current->value, "DECIMAL") == 0) {
                radix = current->value;
                type_found = 1;
            } else if (strcmp(current->value, "POINTER") == 0) {
                return create_pointer_type();
            } else if (strcmp(current->value, "VARYING") == 0) {
                varying = 1;
            } else if (strcmp(current->value, "COMPLEX") == 0) {
                complex = 1;
            }
        } else if (strcmp(current->node_type, "SizeOrDimensions") == 0 &&
                   type_found) {
            ASTNode *expr_list = current->children[0];

            if (expr_list->num_children > 0) {
                precision = evaluate_constant_expression(
                    expr_list->children[0]);
            }

            if (expr_list->num_children > 1) {
                scale = evaluate_constant_expression(
                    expr_list->children[1]);
            }
        }
    }

    char type_name[32];

    if (strcmp(base_name, "FIXED") == 0 ||
        strcmp(base_name, "FLOAT") == 0) {
        snprintf(type_name, sizeof(type_name), "%s %s",
                 base_name, radix ? radix : "DECIMAL");
    } else {
        snprintf(type_name, sizeof(type_name), "%s", base_name);
    }

    Type *type = create_base_type(type_name);
    type->data.base_info.precision = precision;
    type->data.base_info.scale = scale;
    type->data.base_info.varying = varying;
    type->data.base_info.complex = complex;

    return type;
}

int evaluate_constant_expression(ASTNode* expr_node) {
    if (!expr_node) return 0;

    if (strcmp(expr_node->node_type, "IntConstant") == 0) {
        return atoi(expr_node->value);
    }

    fprintf(stderr, "Warning: Unsupported constant expression. Only integer literals are supported.\n");
    return 0;
}

Type* build_declarator_type(Type* base_type, ASTNode* declarator_node) {
    if (!declarator_node) return base_type;

    for (int i = 0; i < declarator_node->num_children; i++) {
        ASTNode *current = declarator_node->children[i];

        if (strcmp(current->node_type, "AttributeList") == 0) {
            if (current->num_children > 0 &&
                strcmp(current->children[0]->node_type, "SizeOrDimensions") == 0) {

                ASTNode *expr_list = current->children[0]->children[0];

                for (int j = expr_list->num_children - 1; j >= 0; j--) {
                    int size = evaluate_constant_expression(expr_list->children[j]);
                    base_type = create_array_type(base_type, size);
                }
            }
        }
    }

    return base_type;
}

int is_function_declarator(ASTNode* declarator_node) {
    if (!declarator_node) return 0;

    if (strcmp(declarator_node->node_type, "Procedure") == 0) {
        return 1;
    }

    if (strcmp(declarator_node->node_type, "LabeledStatement") == 0 &&
        declarator_node->num_children > 1) {
        return is_function_declarator(declarator_node->children[1]);
    }

    return 0;
}

char* get_declarator_name(ASTNode* declarator_node) {
    if (!declarator_node) return NULL;

    if (strcmp(declarator_node->node_type, "Identifier") == 0 ||
        strcmp(declarator_node->node_type, "Declarator") == 0 ||
        strcmp(declarator_node->node_type, "Label") == 0) {
        return strdup(declarator_node->value);
    }

    if (strcmp(declarator_node->node_type, "LabeledStatement") == 0 &&
        declarator_node->num_children > 0) {
        return get_declarator_name(declarator_node->children[0]);
    }

    if (strcmp(declarator_node->node_type, "LabelList") == 0 &&
        declarator_node->num_children > 0) {
        return get_declarator_name(declarator_node->children[0]);
    }

    return NULL;
}

ASTNode* get_function_parameters_node(ASTNode* declarator_node) {
    if (!declarator_node) return NULL;

    if (strcmp(declarator_node->node_type, "Procedure") == 0) {
        if (declarator_node->num_children > 0) {
            return declarator_node->children[0];
        }
    }

    if (strcmp(declarator_node->node_type, "LabeledStatement") == 0 &&
        declarator_node->num_children > 1) {
        return get_function_parameters_node(declarator_node->children[1]);
    }

    return NULL;
}

Symbol* build_parameter_list_from_ast(ASTNode* param_list_node,
                                     ASTNode* body_node) {
    if (!param_list_node) return NULL;

    ASTNode* id_list = param_list_node->children[0];
    Symbol* head = NULL;

    for (int i = 0; i < id_list->num_children; i++) {
        char* param_name = get_declarator_name(id_list->children[i]);
        Type* param_type = NULL;

        if (body_node) {
            for (int j = 0; j < body_node->num_children && !param_type; j++) {
                ASTNode* stmt = body_node->children[j];

                if (strcmp(stmt->node_type, "Declaration") != 0)
                    continue;

                ASTNode* decl_list = stmt->children[0];

                for (int k = 0; k < decl_list->num_children && !param_type; k++) {
                    ASTNode* decl = decl_list->children[k];

                    if (strcmp(decl->node_type, "Declarator") == 0) {
                        if (decl->num_children == 1 &&
                            strcasecmp(decl->value, param_name) == 0) {
                            param_type = get_base_type_from_specifiers(
                                decl->children[0]);
                            param_type = build_declarator_type(param_type, decl);
                        }
                    } else if (strcmp(decl->node_type, "DeclaratorGroup") == 0 &&
                               decl->num_children == 2) {
                        ASTNode* ids = decl->children[0];

                        for (int l = 0; l < ids->num_children; l++) {
                            if (strcasecmp(ids->children[l]->value,
                                           param_name) == 0) {
                                param_type = get_base_type_from_specifiers(
                                    decl->children[1]);
                                param_type = build_declarator_type(param_type, decl);
                                break;
                            }
                        }
                    }
                }
            }
        }

        if (!param_type) {
            param_type = get_base_type_from_specifiers(NULL);
        }

        Symbol* new_param = (Symbol*) malloc(sizeof(Symbol));
        new_param->name = param_name;
        new_param->type = param_type;
        new_param->kind = SYM_VARIABLE;
        new_param->next = NULL;

        if (head) {
            Symbol* current = head;
            while (current->next) {
                current = current->next;
            }
            current->next = new_param;
        } else {
            head = new_param;
        }
    }

    return head;
}

void calculate_struct_layout(Type* struct_type, ASTNode* decl_list_node) {
    if (!struct_type || !decl_list_node) return;

    int current_offset = 0;
    StructMember* head = NULL;
    StructMember* tail = NULL;

    for (int i = 1; i < decl_list_node->num_children; i++) {
        ASTNode* declarator = decl_list_node->children[i];

        if (declarator->num_children < 2 ||
            strcmp(declarator->children[0]->node_type, "Level") != 0) {
            break;
        }

        int level = atoi(declarator->children[0]->value);

        if (level == 1) break;

        if (level != 2 ||
            strcmp(declarator->node_type, "Declarator") != 0) {
            fprintf(stderr, "Semantic Error: Unsupported structure member.\n");
            break;
        }

        Type* base_member_type = get_base_type_from_specifiers(
            declarator->children[1]);

        char* member_name = get_declarator_name(declarator);
        Type* member_type = build_declarator_type(base_member_type, declarator);

        StructMember* new_member = (StructMember*) malloc(sizeof(StructMember));
        new_member->name = member_name;
        new_member->type = member_type;
        new_member->offset = current_offset;
        new_member->next = NULL;

        if (!head) head = tail = new_member;
        else {
            tail->next = new_member;
            tail = new_member;
        }

        current_offset += get_type_size(member_type);
    }

    struct_type->data.record_info.members = head;
    struct_type->size = current_offset;
}

int get_member_offset(Type* struct_type, const char* member_name) {
    if (!struct_type) return -1;

    if (struct_type->kind != TYPE_STRUCT) {
        return -1;
    }

    StructMember* member = struct_type->data.record_info.members;

    while (member) {
        if (strcasecmp(member->name, member_name) == 0) {
            return member->offset;
        }
        member = member->next;
    }

    return -1;
}

void register_procedures(ASTNode *node) {
    if (!node) return;

    if (strcmp(node->node_type, "LabeledStatement") == 0 &&
        is_function_declarator(node)) {

        char* func_name = get_declarator_name(node);
        ASTNode* procedure = node->children[1];
        ASTNode* options = procedure->children[1];
        ASTNode* body = procedure->children[2];

        Type* return_type = NULL;

        if (options) {
            for (int i = 0; i < options->num_children; i++) {
                ASTNode* option = options->children[i];

                if (strcmp(option->node_type, "ReturnsClause") == 0) {
                    return_type = get_base_type_from_specifiers(
                        option->children[0]);
                    break;
                }
            }
        }

        if (!return_type) {
            return_type = (Type*) calloc(1, sizeof(Type));
            return_type->kind = TYPE_VOID;
        }

        ASTNode* params_node = get_function_parameters_node(node);
        Symbol* params_list = build_parameter_list_from_ast(params_node, body);

        Type* func_type = create_function_type(return_type, params_list);
        insert_symbol(func_name, func_type, SYM_FUNCTION);

        free(func_name);
    }

    for (int i = 0; i < node->num_children; i++) {
        register_procedures(node->children[i]);
    }
}

int are_types_compatible(Type* type1, Type* type2) {
    if (!type1 || !type2) return 0;

    if (type1->kind != type2->kind) {
        return 0;
    }

    switch (type1->kind) {
        case TYPE_BASE:
            if ((strncmp(type1->data.base_info.base_name, "FIXED", 5) == 0 ||
                 strncmp(type1->data.base_info.base_name, "FLOAT", 5) == 0) &&
                (strncmp(type2->data.base_info.base_name, "FIXED", 5) == 0 ||
                 strncmp(type2->data.base_info.base_name, "FLOAT", 5) == 0)) {
                return 1;
            }

            return strcmp(type1->data.base_info.base_name,
                          type2->data.base_info.base_name) == 0;

        case TYPE_POINTER:
            return 1;

        default:
            return 0;
    }
}

static Type* check_subscripts(const char* name, Type* array_type, ASTNode* arg_list) {
    for (int i = 0; i < arg_list->num_children; i++) {
        ASTNode* index_node = arg_list->children[i];

        if (array_type->kind != TYPE_ARRAY) {
            fprintf(stderr, "Semantic Error: Too many indices for array '%s'.\n", name);
            return NULL;
        }

        if (index_node->type &&
            (index_node->type->kind != TYPE_BASE ||
             strncmp(index_node->type->data.base_info.base_name, "FIXED", 5) != 0)) {
            fprintf(stderr, "Semantic Error: Index %d of array '%s' is not an integer.\n",
                    i + 1, name);
        }

        if (strcmp(index_node->node_type, "IntConstant") == 0) {
            int index_val = atoi(index_node->value);
            int array_size = array_type->data.array_info.size;

            if (index_val < 1 || index_val > array_size) {
                fprintf(stderr, "Semantic Error: Array index %d is out of bounds for array '%s' of size %d.\n",
                        index_val, name, array_size);
            }
        }

        array_type = array_type->data.array_info.element_type;
    }

    return array_type;
}

static Type* current_return_type = NULL;

void check_semantics(ASTNode *node) {
    if (!node) return;

    if (strcmp(node->node_type, "LabeledStatement") == 0 &&
        is_function_declarator(node)) {

        ASTNode* procedure = node->children[1];
        ASTNode* body = procedure->children[2];

        char* name = get_declarator_name(node);
        Symbol* sym = lookup_symbol(name);
        free(name);

        Type* old_return_type = current_return_type;
        current_return_type = sym && sym->kind == SYM_FUNCTION
            ? sym->type->data.function_info.return_type : NULL;

        enter_scope();

        check_semantics(body);

        leave_scope();

        current_return_type = old_return_type;
        return;
    }

    if (strcmp(node->node_type, "IfStatement") == 0 ||
        strcmp(node->node_type, "IfElseStatement") == 0) {
        ASTNode* cond = node->children[0];

        for (int i = 0; i < node->num_children; i++) {
            check_semantics(node->children[i]);

            if (i == 0 && cond->type &&
                (cond->type->kind != TYPE_BASE ||
                 strcmp(cond->type->data.base_info.base_name, "BIT") != 0)) {
                fprintf(stderr, "Semantic Error: IF condition is not a BIT expression.\n");
            }
        }
        return;
    }

    if (strcmp(node->node_type, "Return") == 0) {
        if (node->num_children == 0) return;

        ASTNode* value = node->children[0];
        check_semantics(value);

        if (value->type && current_return_type &&
            !are_types_compatible(current_return_type, value->type)) {
            fprintf(stderr, "Semantic Error: Type mismatch in RETURN.\n");
        }
        return;
    }

    if (strcmp(node->node_type, "Declaration") == 0) {
        ASTNode* decl_list = node->children[0];

        for (int i = 0; i < decl_list->num_children; i++) {
            ASTNode* decl = decl_list->children[i];

            if (strcmp(decl->node_type, "Declarator") == 0 &&
                decl->num_children == 2 &&
                strcmp(decl->children[0]->node_type, "Level") == 0 &&
                atoi(decl->children[0]->value) == 1) {

                char* name = get_declarator_name(decl);

                Type* struct_type = create_aggregate_type(TYPE_STRUCT, name);
                calculate_struct_layout(struct_type, decl_list);

                insert_symbol(name, struct_type, SYM_VARIABLE);
                free(name);

                continue;
            }

            if (strcmp(decl->node_type, "Declarator") == 0 &&
                decl->num_children == 1) {

                Type* base_type = get_base_type_from_specifiers(
                    decl->children[0]);

                Type* full_type = build_declarator_type(base_type, decl);
                char* name = get_declarator_name(decl);

                insert_symbol(name, full_type, SYM_VARIABLE);
                free(name);

            } else if (strcmp(decl->node_type, "DeclaratorGroup") == 0 &&
                       decl->num_children == 2) {

                ASTNode* id_list = decl->children[0];

                for (int j = 0; j < id_list->num_children; j++) {
                    Type* base_type = get_base_type_from_specifiers(
                        decl->children[1]);

                    Type* full_type = build_declarator_type(base_type, decl);
                    char* name = get_declarator_name(id_list->children[j]);

                    insert_symbol(name, full_type, SYM_VARIABLE);
                    free(name);
                }
            }
        }

        return;
    }

    if (strcmp(node->node_type, "Assignment") == 0) {
        ASTNode* lhs = node->children[0];
        ASTNode* rhs = node->children[1];

        check_semantics(lhs);
        check_semantics(rhs);

        if (lhs->type && rhs->type) {
            if (!are_types_compatible(lhs->type, rhs->type)) {
                char* lhs_name = get_declarator_name(lhs);

                fprintf(stderr, "Semantic Error: Type mismatch in assignment to '%s'.\n",
                        lhs_name ? lhs_name : "expression");

                free(lhs_name);
            }
        }

        node->type = lhs->type;
        return;
    }

    if (strcmp(node->node_type, "BinaryOp") == 0) {
        ASTNode* left = node->children[0];
        ASTNode* right = node->children[1];

        check_semantics(left);
        check_semantics(right);

        if (left->type && right->type) {
            if (!are_types_compatible(left->type, right->type)) {
                fprintf(stderr, "Semantic Error: Type mismatch in binary operation '%s'.\n",
                        node->value);
            }

            if (strcmp(node->value, "=") == 0 ||
                strcmp(node->value, "NE") == 0 ||
                strcmp(node->value, "<") == 0 ||
                strcmp(node->value, ">") == 0 ||
                strcmp(node->value, "<=") == 0 ||
                strcmp(node->value, ">=") == 0 ||
                strcmp(node->value, "NLT") == 0 ||
                strcmp(node->value, "NGT") == 0) {

                node->type = create_base_type("BIT");
                node->type->data.base_info.precision = 1;

            } else {
                node->type = left->type;
            }
        }

        return;
    }

    if (strcmp(node->node_type, "UnaryOp") == 0) {
        ASTNode* operand = node->children[0];

        check_semantics(operand);

        node->type = operand->type;
        return;
    }

    if (strcmp(node->node_type, "CallOrSubscript") == 0) {
        Symbol* sym = lookup_symbol(node->value);
        ASTNode* arg_list = node->children[0];

        check_semantics(arg_list);

        if (!sym) {
            fprintf(stderr, "Semantic Error: Identifier '%s' is not declared.\n",
                    node->value);
            return;
        }

        if (sym->kind == SYM_FUNCTION) {
            node->type = sym->type->data.function_info.return_type;

            Symbol* expected_param = sym->type->data.function_info.params;

            for (int i = 0; i < arg_list->num_children; i++) {
                ASTNode* current_arg = arg_list->children[i];

                if (!expected_param) {
                    fprintf(stderr, "Semantic Error: Too many arguments to function '%s'.\n",
                            node->value);
                    return;
                }

                if (!are_types_compatible(expected_param->type,
                                          current_arg->type)) {
                    fprintf(stderr, "Semantic Error: Type mismatch for argument %d in call to '%s'.\n",
                            i + 1, node->value);
                }

                expected_param = expected_param->next;
            }

            if (expected_param) {
                fprintf(stderr, "Semantic Error: Too few arguments to function '%s'.\n",
                        node->value);
            }

        } else if (sym->type->kind == TYPE_ARRAY) {
            node->type = check_subscripts(node->value, sym->type, arg_list);

        } else {
            fprintf(stderr, "Semantic Error: '%s' is not a function or array.\n",
                    node->value);
        }

        return;
    }

    if (strcmp(node->node_type, "MemberAccess") == 0) {
        ASTNode* struct_node = node->children[0];
        ASTNode* member_node = node->children[1];
        char* member_name = member_node->value;

        check_semantics(struct_node);

        if (!struct_node->type) return;

        if (struct_node->type->kind != TYPE_STRUCT) {
            fprintf(stderr, "Semantic Error: Request for member '%s' in something that is not a structure.\n",
                    member_name);
            return;
        }

        StructMember* member = get_struct_member(struct_node->type, member_name);

        if (member) {
            Type* member_type = member->type;

            if (strcmp(member_node->node_type, "CallOrSubscript") == 0) {
                check_semantics(member_node->children[0]);

                if (member_type->kind != TYPE_ARRAY) {
                    fprintf(stderr, "Semantic Error: Member '%s' is not an array.\n",
                            member_name);
                    return;
                }

                member_type = check_subscripts(member_name, member_type,
                                               member_node->children[0]);
            }

            node->type = member_type;
            member_node->type = member_type;
        } else {
            fprintf(stderr, "Semantic Error: No member named '%s' in structure '%s'.\n",
                    member_name, struct_node->type->data.record_info.name);
        }

        return;
    }

    if (strcmp(node->node_type, "PointerAccess") == 0) {
        ASTNode* ptr_node = node->children[0];

        check_semantics(ptr_node);

        if (!ptr_node->type) return;

        if (ptr_node->type->kind != TYPE_POINTER) {
            fprintf(stderr, "Semantic Error: Arrow operator -> applied to non-pointer type.\n");
            return;
        }

        return;
    }

    if (strcmp(node->node_type, "Edit") == 0) {
        check_semantics(node->children[0]);
        return;
    }

    if (strcmp(node->node_type, "Identifier") == 0) {
        Symbol* sym = lookup_symbol(node->value);

        if (!sym) {
            fprintf(stderr, "Semantic Error: Identifier '%s' is not declared.\n",
                    node->value);
        } else {
            node->type = sym->type;
        }

    } else if (strcmp(node->node_type, "IntConstant") == 0) {
        node->type = create_base_type("FIXED DECIMAL");

    } else if (strcmp(node->node_type, "FloatConstant") == 0) {
        node->type = create_base_type("FLOAT DECIMAL");

    } else if (strcmp(node->node_type, "CharConstant") == 0) {
        node->type = create_base_type("CHARACTER");

    } else if (strcmp(node->node_type, "StringLiteral") == 0 ||
               strcmp(node->node_type, "HexString") == 0) {
        node->type = create_base_type("CHARACTER");

    } else if (strcmp(node->node_type, "BitString") == 0) {
        node->type = create_base_type("BIT");

    } else if (strcmp(node->node_type, "BinaryConstant") == 0) {
        node->type = create_base_type("FIXED BINARY");

    } else if (strcmp(node->node_type, "ComplexConstant") == 0) {
        node->type = create_base_type("FLOAT DECIMAL");
        node->type->data.base_info.complex = 1;
    }

    for (int i = 0; i < node->num_children; i++) {
        check_semantics(node->children[i]);
    }
}
