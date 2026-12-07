# AI Usage Statement — Project 30: Cold Chain Shipping Logger

**Author:** Valeria Yanez Garcia  
**Course:** ECE 361 — Fall 2026  

*AI Tools Used*
Gemini
Used as a conceptual tutor, debugging partner, and study aid throughout the development of Project 30.

*What I Used AI For*
* **Clarifying Project Requirements & C Concepts:** Breaking down specification details for Project 30, including opaque pointers (`typedef struct store store_t;`), callback functions for in-order BST traversal, and bit-masking/shifting for packing the 32-bit `status` word.
* **Debugging & Memory Safety:** Interpreting compiler warnings (`-Wall -Wextra`) and AddressSanitizer / UndefinedBehaviorSanitizer (`-fsanitize=address,undefined`) output when resolving memory leaks and pointer lifetime issues in `store.c` and `aux.c`.
* **Test Planning & Edge Cases:** Brainstorming unit test and scenario edge cases—such as exact threshold boundaries (`2.0°C` and `8.0°C`), rising-edge vs. level switch behavior, midnight UTC rollovers, and collisions in the 3-bucket chained hash table.
* **Exam Preparation:** Generating study summaries and practicing explaining my architecture, state machine transitions, and data structure trade-offs.

*Specific Mistake an AI Tool Made*
* **What went wrong:** When helping reason through hash table bucket indexing and `iom361` sensor conversions, the AI initially suggested mapping keys using decimal digits / approximate floating-point comparisons without accounting for 20-bit AHT20 quantization error (where setting `8.0°C` in `_iom361_set_sensor1()` reads back from `TEMP_REG` as `7.99998°C` instead of `8.0°C`).
* **How I caught and fixed it:** Testing boundary scenario #3 (`Thresholds`) showed that `7.99998°C` was being treated as strictly inside `[2.0, 8.0]` when testing the upper threshold. I verified the `iom361_r4` specification, ensured `sensor.c` rounds temperature and humidity readings to `0.1°C` and `0.1 %RH` (`roundf(val * 10.0f) / 10.0f`), and verified bucket indexing using modulo arithmetic (`state % 3`).
