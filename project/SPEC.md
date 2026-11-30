# Draft design decisions
- Events: NONE, FILLED, YEAST_PITCHED (only at <=22 C in PITCH), CRASH (only ACTIVE), EMPTY (highest priority), COLD (CRASH_COOL at <=2 C). Ignore other presses. Use rising edges, not levels.
- IDLE -> PITCH -> ACTIVE -> CRASH_COOL -> CONDITION; EMPTY returns any state to IDLE.
- PITCH cools above 22 C. ACTIVE starts heat below 18.5 and cooling above 19.5; CONDITION starts heat below 1 and cooling above 3. Running actuator stops at target. Never run both. Reset previous actuator on phase change.
- Event derivation belongs in FSM to keep policy together.
- BST key floor(temp*2), half-degree bins, duplicates linked per node. Height counts tree nodes, not duplicate links. Stack uses private dynamic array, starts at 8, doubles; amortized O(1) push, O(1) pop/peek, versus linked stack O(1) each but allocation per push.
- Report inclusive Unix timestamps, sorted chronologically, empty or reversed window prints No readings.
- Signed 32-bit time_t cannot represent times after 2038-01-19 03:14:07 UTC; overflow can invalidate ordering and durations.
- Proposed status bits: 0–2 state, 3 heat, 4 glycol, 5 yeast. Proposed RGB: gray, yellow, green, blue, cyan respectively.
- TODO: expand transition/action table, state critique, verify against course AI rules and finish tests.
