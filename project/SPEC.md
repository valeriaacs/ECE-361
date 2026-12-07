# ECE 361 - Final Project
# Cold Chain Shipping Logger Specification
Valeria Yanez Garcia

## Device
**Device Type**: D (Monitor and Logger)
**Key**: K1 (`reading.timestamp`)
**Second Structure**: S4 (Hash Table with Separate Chaining)
**Report**: Q6 (Shipment Summary & Per-State Breakdown)


## States
- **`SEALED`**: Box packed, not yet shipped (initial state)
- **`IN_TRANSIT`**: Shipping, temperature within safe range (`2.0` to `8.0 °C`)
- **`EXCURSION`**: Temperature outside safe range (`< 2.0 °C` or `> 8.0 °C`)
- **`RECOVERED`**: Back in safe range after an excursion; counting `60` consecutive safe ticks to return to `IN_TRANSIT`
- **`BREACHED`**: Cumulative out-of-range time exceeded `300` ticks (or arrived during `EXCURSION`); shipment rejected


## Events
- **`EVENT_DEPART`**: `DEPART` switch pressed (`SW0` rising edge `0 -> 1`)
- **`EVENT_ARRIVE`**: `ARRIVE` switch pressed (`SW1` rising edge `0 -> 1`)
- **`EVENT_TEMP_IN_RANGE`**: Temperature reading is between `2.0 °C` and `8.0 °C` inclusive
- **`EVENT_TEMP_OUT_OF_RANGE`**: Temperature reading is below `2.0 °C` or above `8.0 °C`
- **`EVENT_RECOVERY_COMPLETE`**: `60` consecutive ticks logged in range while `RECOVERED`
- **`EVENT_BREACH_EXCEEDED`**: Cumulative out-of-range time exceeds `300` ticks (`total_excursion_ticks > 300`)


## State Machine Diagram
```text
                       +-------------------+
          EVENT_ARRIVE |                   |
          (ignore)     v                   |
                    +--------+             |
                    | SEALED |-------------+
                    +--------+
                        |
                        | EVENT_DEPART / ACTION_START_LOG
                        v
                 +--------------+   EVENT_ARRIVE / ACTION_STOP_LOG (ACCEPTED)
        +------->|  IN_TRANSIT  |-----------------------------------------------+
        |        +--------------+                                               |
        |           |        ^                                                  |
        |           |        | EVENT_RECOVERY_COMPLETE / ACTION_NONE            |
        |           |        | (60 consecutive in-range ticks)                  |
        |           |        |                                                  |
        |           |   +-----------+   EVENT_ARRIVE / ACTION_STOP_LOG          |
        |           |   | RECOVERED |------------------------------------------>+
        |           |   +-----------+                                           |
        |           |     ^       |                                             v
        |           |     |       | EVENT_TEMP_OUT_OF_RANGE             [ VERDICT: ACCEPTED ]
        |           |     |       | / ACTION_INC_EXCURSION
        |  EVENT_TEMP_    |       v
        |  OUT_OF_RANGE   |  +-----------+   EVENT_ARRIVE / ACTION_REJECT
        |  / ACTION_INC_  +--| EXCURSION |--------------------------------------+
        |  EXCURSION         +-----------+                                      |
        |               (EVENT_TEMP_IN_RANGE / ACTION_RESET_RECOVERY)           |
        |                          |                                            |
        |                          | EVENT_BREACH_EXCEEDED / ACTION_REJECT      |
        |                          | (total_excursion_ticks > 300)              |
        |                          v                                            v
        |                    +----------+  EVENT_ARRIVE / ACTION_STOP_LOG  [ VERDICT: REJECTED ]
        +------------------->| BREACHED |-------------------------------------->+
          (EVENT_BREACH_     +----------+
           EXCEEDED)            ^    |
                                +----+ (all other events ignored)
```


## Transition Table
| Current State | `EVENT_DEPART` | `EVENT_ARRIVE` | `EVENT_TEMP_IN_RANGE` | `EVENT_TEMP_OUT_OF_RANGE` | `EVENT_RECOVERY_COMPLETE` | `EVENT_BREACH_EXCEEDED` |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **`SEALED`** | `IN_TRANSIT` (`ACTION_START_LOG`) | `SEALED` (`ACTION_NONE`) | `SEALED` (`ACTION_NONE`) | `SEALED` (`ACTION_NONE`) | `SEALED` (`ACTION_NONE`) | `SEALED` (`ACTION_NONE`) |
| **`IN_TRANSIT`** | `IN_TRANSIT` (`ACTION_NONE`) | `IN_TRANSIT` (`ACTION_STOP_LOG`) | `IN_TRANSIT` (`ACTION_NONE`) | `EXCURSION` (`ACTION_INC_EXCURSION`) | `IN_TRANSIT` (`ACTION_NONE`) | `BREACHED` (`ACTION_REJECT`) |
| **`EXCURSION`** | `EXCURSION` (`ACTION_NONE`) | `BREACHED` (`ACTION_REJECT`) | `RECOVERED` (`ACTION_RESET_RECOVERY`) | `EXCURSION` (`ACTION_INC_EXCURSION`) | `EXCURSION` (`ACTION_NONE`) | `BREACHED` (`ACTION_REJECT`) |
| **`RECOVERED`** | `RECOVERED` (`ACTION_NONE`) | `RECOVERED` (`ACTION_STOP_LOG`) | `RECOVERED` (`ACTION_INC_RECOVERY`) | `EXCURSION` (`ACTION_INC_EXCURSION`) | `IN_TRANSIT` (`ACTION_NONE`) | `BREACHED` (`ACTION_REJECT`) |
| **`BREACHED`** | `BREACHED` (`ACTION_NONE`) | `BREACHED` (`ACTION_STOP_LOG`) | `BREACHED` (`ACTION_NONE`) | `BREACHED` (`ACTION_NONE`) | `BREACHED` (`ACTION_NONE`) | `BREACHED` (`ACTION_NONE`) |


## Edge-Case Decisions
- **`ARRIVE` before `DEPART` (`SEALED` + `EVENT_ARRIVE`)**: Ignored; the device remains in `SEALED` because the shipment has not departed.
- **Temperatures while `SEALED`**: Out-of-range temperatures before `DEPART` is pressed are ignored and do not increment `total_excursion_ticks`; monitoring starts only once `logging` becomes `true` on `EVENT_DEPART`.
- **Duplicate `DEPART` (`EVENT_DEPART` after leaving `SEALED`)**: Ignored; logging is already active (or completed).
- **`ARRIVE` during `EXCURSION` (`EXCURSION` + `EVENT_ARRIVE`)**: Transitions to `BREACHED` (`ACTION_REJECT`) and outputs `VERDICT: REJECTED` because the shipment arrived while actively outside the safe `2.0–8.0 °C` window.
- **`ARRIVE` during `IN_TRANSIT` or `RECOVERED`**: Stops logging (`ACTION_STOP_LOG`), retains the current accepted state, and outputs `VERDICT: ACCEPTED`.
- **First in-range tick after `EXCURSION` (`ACTION_RESET_RECOVERY`)**: Sets `recovery_ticks = 1` (counting the tick that entered `RECOVERED` as the first of the `60` consecutive safe ticks) and resets `recovery_ticks = 0` on any excursion tick before `60`.
- **`BREACHED` permanence**: Once `BREACHED` is entered (either via exceeding `300` cumulative out-of-range ticks or arriving during an active excursion), all subsequent temperature and recovery events are ignored; `ARRIVE` still stops logging (`ACTION_STOP_LOG`) and outputs `VERDICT: REJECTED`.
- **Switch handling**: Switch inputs (`SW0` = `DEPART`, `SW1` = `ARRIVE`) trigger events on rising edges (`sw & ~prev_sw`) so holding a switch high across multiple ticks does not fire duplicate events.

### Why Event Translation Lives in `main.c` Instead of `fsm.c`
The code that translates raw sensor temperatures, switch register bits, and tick thresholds into `event_t` values lives in `main.c` rather than `fsm.c`. Keeping `fsm.c` strictly responsible for the `transition_table[STATE_COUNT][EVENT_COUNT]` lookup makes the state machine a pure, stateless function (`fsm_step(current, event, &action_out)`) with zero hardware register dependencies (`iom361`) and no hidden static counters. Meanwhile, `main.c` already owns the hardware polling loop, `prev_sw` rising-edge state, and the duration counters (`total_excursion_ticks` and `recovery_ticks`) needed to synthesize threshold events like `EVENT_RECOVERY_COMPLETE` and `EVENT_BREACH_EXCEEDED`. This separation makes `fsm.c` directly unit-testable in `tests/test_project.c` without mocking hardware registers.


## Hardware Mapping & Trace Format
### Switches & Indicators
- **Switches (`SWITCHES_REG`)**:
  - Bit `0` (`0x1`): `DEPART`
  - Bit `1` (`0x2`): `ARRIVE`
- **Discrete LEDs (`LEDS_REG`)**:
  - Bit `0` (`0x1`): `IN_RANGE` (`2.0 °C` to `8.0 °C` inclusive)
  - Bit `1` (`0x2`): `EXCURSION_LAMP` (`< 2.0 °C` or `> 8.0 °C`)
  - Bit `2` (`0x4`): `REJECT` (lit when state is `BREACHED`)
- **RGB LED (`RGB_LED_REG`)**:
  - `SEALED`: Blue (`0, 0, 255`) — `build_rgb_reg(1, 0, 0, 255)`
  - `IN_TRANSIT`: Green (`0, 255, 0`) — `build_rgb_reg(1, 0, 255, 0)`
  - `EXCURSION`: Amber (`255, 165, 0`) — `build_rgb_reg(1, 255, 165, 0)`
  - `RECOVERED`: Cyan (`0, 255, 255`) — `build_rgb_reg(1, 0, 255, 255)`
  - `BREACHED`: Red (`255, 0, 0`) — `build_rgb_reg(1, 255, 0, 0)`

### 32-Bit Status Word Layout
- **Bits `[2:0]`**: Current `state_t` value (`0`–`4`)
- **Bit `[3]`**: `IN_RANGE` indicator
- **Bit `[4]`**: `EXCURSION_LAMP` indicator
- **Bit `[5]`**: `REJECT` indicator
- **Bit `[6]`**: Shipment arrived flag

### Trace Output Format
Each tick prints one UTC line followed by a final verdict upon arrival:
```text
YYYY-MM-DD HH:MM:SS state=<STATE> temp=<T.T> rh=<H.H> leds=0x<X> status=0x<XXXXXXXX>
VERDICT: <ACCEPTED|REJECTED>
```


## Data Structures
### Primary Store (`store.h` / `store.c`): Binary Search Tree (Key `K1`)
`store_t` uses a Binary Search Tree keyed by timestamp (`K1`), storing `record_t` entries:
```c
typedef struct {
    time_t timestamp; /* Primary key K1 (Unix epoch seconds) */
    float temp_c;     /* Temperature in degrees C (rounded to 0.1) */
    float rh_pct;     /* Relative humidity in %RH (rounded to 0.1) */
} reading_t;

typedef struct {
    reading_t reading; /* Timestamped sensor measurement (contains K1) */
    int state;         /* Device state_t at this tick */
    uint32_t status;   /* Packed 32-bit hardware/FSM status word */
} record_t;
```
- **Effect of Monotonically Increasing Timestamps**: Because live 1-Hz logger readings arrive with strictly increasing timestamps ($t_0 < t_1 < t_2 < \dots < t_{n-1}$), each new insertion is greater than every existing node and always follows the `right` child pointer. This degenerates an unbalanced BST into a right-skewed chain of height $h = N$, turning `store_insert()` and `store_find()` from $O(\log N)$ into $O(N)$ worst-case time.
- **What We Did About It**: `store_t` caches `size_t count` so `store_count()` runs in $O(1)$ without walking the skewed tree, exposes `store_height()` in the Q6 report to make skew visible, and uses iterative `while` loops for `store_insert()` and `store_find()` so searches and insertions never overflow the call stack regardless of shipment length. *(For multi-day shipments with tens of thousands of ticks, replacing the unbalanced BST with a self-balancing AVL or Red-Black tree would guarantee $O(\log N)$ height.)*

### Auxiliary Structure (`aux.h` / `aux.c`): Separate-Chaining Hash Table (`S4`)
`aux_t` aggregates per-state metrics (`count`, `transitions`, `min_temp_c`, `max_temp_c`) across `5` buckets using Knuth's multiplicative hash:
```c
static size_t hash_state(state_t key, size_t bucket_count) {
    return ((size_t)key * 2654435761u) % bucket_count;
}
```
- **Hash Function Defense & Bucket Distribution**: Multiplying `key` by the 32-bit golden-ratio prime `2654435761u` mixes bits before taking `% 5`. Because $\gcd(2654435761, 5) = 1$, every `state_t` value (`0..4`) maps to a unique bucket:
  - `STATE_SEALED` (`0`) $\rightarrow$ bucket `0`
  - `STATE_IN_TRANSIT` (`1`) $\rightarrow$ bucket `1`
  - `STATE_EXCURSION` (`2`) $\rightarrow$ bucket `2`
  - `STATE_RECOVERED` (`3`) $\rightarrow$ bucket `3`
  - `STATE_BREACHED` (`4`) $\rightarrow$ bucket `4`
- **States Sharing a Bucket**: **None** — all 5 states land in separate buckets (`0` collisions, load factor $\alpha = 1.0$, $O(1)$ lookup and update).


## Report Definition (`Q6` / `--report`)
Running `./logger <scenario.txt> --report` suppresses per-tick trace output and calls `report_generate()`, which performs one in-order BST traversal (`store_walk`) and five $O(1)$ hash lookups (`aux_lookup`) to produce:
```text
=== COLD CHAIN SHIPMENT REPORT (DEVICE D) ===
Start Time      : YYYY-MM-DD HH:MM:SS UTC
End Time        : YYYY-MM-DD HH:MM:SS UTC
Total Ticks     : <N> (store=<N>, aux=<N>)
BST Height      : <H>
Hash Buckets    : <B> used
Temp Range (C)  : <MIN> to <MAX>
Excursion Ticks : <E> / 300 max

--- State Breakdown (S4 Hash Table) ---
STATE           TICKS  TRANSITIONS      MIN_C      MAX_C
SEALED          <cnt>       <trans>      <min>      <max>
IN_TRANSIT      <cnt>       <trans>      <min>      <max>
EXCURSION       <cnt>       <trans>      <min>      <max>
RECOVERED       <cnt>       <trans>      <min>      <max>
BREACHED        <cnt>       <trans>      <min>      <max>

VERDICT: <ACCEPTED|REJECTED>
```
*(Any state with `0` recorded ticks prints `0` for `TICKS` and `TRANSITIONS`, and `-` for `MIN_C` and `MAX_C`.)*


## Year 2038 Problem (`32-bit time_t`)
If `time_t` were a signed 32-bit integer (`int32_t`), its maximum positive value would be $2^{31} - 1 = 2{,}147{,}483{,}647$ seconds since the Unix epoch, reached on **19 January 2038 at 03:14:07 UTC**. On the next tick (`03:14:08 UTC`), `sc.start_time + (time_t)tick` would overflow signed 32-bit integer bounds (undefined behavior in C, wrapping in two's complement to `-2,147,483,648`, which `gmtime()` formats as **13 December 1901 at 20:45:52 UTC**). In this logger, any sample taken after `03:14:07 UTC` would produce a negative `timestamp` that compares *smaller* than earlier readings in `record_compare()`, routing post-overflow nodes into the left subtree of the BST so `store_walk()` outputs out-of-order records and corrupts `Start Time` and `End Time` in the Q6 report. (On 64-bit Linux with `_POSIX_C_SOURCE 200809L`, `time_t` is 64-bit and avoids overflow for ~292 billion years.)


## Design Critique & Data-Structure Comparison
### Critique of the Five Given States
The five given states (`SEALED`, `IN_TRANSIT`, `EXCURSION`, `RECOVERED`, `BREACHED`) form a clean, well-bounded model that separates pre-shipment (`SEALED`), terminal failure (`BREACHED`), and normal transit (`IN_TRANSIT`), while distinguishing active temperature violations (`EXCURSION`) from post-excursion stabilization (`RECOVERED`). However, the name `RECOVERED` is slightly misleading because it actually represents a *probationary recovering* period rather than a completed recovery: the package has not yet satisfied the 60 consecutive in-range ticks and immediately drops back into `EXCURSION` on a single out-of-range reading. Renaming `RECOVERED` to `RECOVERING` (or `STABILIZING`) would align the state name with its behavior, while the other four state names accurately capture the physical lifecycle of a cold-chain shipment.

### Separate Chaining (`S4`) vs. Linear Probing (Open Addressing)
Compared to **open addressing with linear probing** (which stores all entries directly inside a flat array of size $M$ and resolves collisions by scanning consecutive slots `(idx + 1) % M`), **separate chaining** stores a singly linked list of `aux_node_t` entries per bucket. Both achieve $O(1)$ average-case `insert`, `lookup`, and `delete` when the load factor $\alpha = N / M$ is small, and both degrade to $O(N)$ worst-case if all keys collide into a single bucket. Separate chaining handles load factors $\alpha \ge 1$ without requiring table resizing and supports $O(1)$ node unlinking on deletion without needing tombstone markers (whereas linear probing requires tombstones or backward-shift deletion to avoid breaking probe chains), at the cost of per-node `malloc` overhead, an extra `next` pointer per entry, and lower CPU cache locality than a contiguous array.