# AI USAGE STATEMENT
*Tools used:*
 Gemini 
 

*Used for:*
- Writing unit tests (`test_bst.c` and `test_remove.c`) and help verifying edge cases under AddressSanitizer and UBSan
- Creating the `Makefile` build/sanitizer targets
- Tracing the tree deletions for `BONUS.md`


*One thing a model got wrong*
When providing the `Makefile` code, the model dropped spaces between variables like `$(CC)` and `$(CFLAGS)` (producing `gcc-Wall` instead of `gcc -Wall`) and initially gave a three-sentence explanation for Part 3 when the prompt strictly required two sentences, both of which had to be caught and corrected.