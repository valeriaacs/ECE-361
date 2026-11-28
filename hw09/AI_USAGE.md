# AI USAGE STATEMENT
*Tools used:*
 Gemini 
 
*Used for:*
- Explaining functions in ht.c
- Expaining table 2 and what each row is doing
- Debugging
- Makefile and write tests/test_ht.c

*One thing a model got wrong*
When generating the initial `Makefile` using a `cat << 'EOF'` block, copy-pasting the snippet into my terminal converted the leading Tab characters in the recipe lines into spaces, causing `make` to fail with `Makefile:1: *** missing separator. Stop.`. I caught the error when running `make && make clean`, diagnosed that `make` strictly requires literal Tab (`\t`) characters rather than spaces for recipe indentation, and resolved it by rewriting the `Makefile` with `printf` and explicit `\t` escape sequences so the tab separators were preserved.