all:
	bison -d -v parser.y
	flex lexer.l
	gcc -include ctype.h lex.yy.c parser.tab.c ast.c symbol_table.c semantics.c ir_generator.c -o pli

test: all
	./pli ir_test.pli output.3ac

clean:
	rm -f pli lex.yy.c parser.tab.c parser.tab.h parser.output

.PHONY: all test clean
