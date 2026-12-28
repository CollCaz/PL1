#ifndef SEMANTICS_H
#define SEMANTICS_H

#include "symbol_table.h"
#include "ast.h"

void yyerror(const char *s);

Type* get_base_type_from_specifiers(ASTNode* specifiers_node);
int is_function_declarator(ASTNode* declarator_node);
void check_semantics(ASTNode *node);
char* get_declarator_name(ASTNode* declarator_node);
Type* build_declarator_type(Type* base_type, ASTNode* declarator_node);
ASTNode* get_function_parameters_node(ASTNode* declarator_node);
Symbol* build_parameter_list_from_ast(ASTNode* param_list_node,
                                     ASTNode* body_node);
void calculate_struct_layout(Type* struct_type, ASTNode* decl_list_node);
int get_member_offset(Type* struct_type, const char* member_name);
int evaluate_constant_expression(ASTNode* expr_node);
void register_procedures(ASTNode *node);
int are_types_compatible(Type* type1, Type* type2);

#endif
