# Quetype Developer Documentation

A lightweight TELETYPE-like scripting engine for the Quex rhythm computer

⸻

1. Overview

Quetype is a compact event-driven scripting engine inspired by the monome TELETYPE environment, adapted for the hardware, timing model, and constraints of the Quex instrument.

It provides:
	•	A single user-editable script (up to N lines, executed on each tick)
	•	Deterministic real-time execution
	•	A TELETYPE-compatible syntax subset
	•	Gate-based sequencing instead of CV
	•	Tight integration with Quex global parameters (BPM, clock division, pattern memory, etc.)

The purpose of Quetype is to allow live-coding rhythmic logic: algorithmic drum triggers, rule-based sequences, Euclidean rhythms, randomized variations, and stateful pattern logic, all executed inside Quex with minimal latency.

⸻

2. Relationship to Quex Global Parameters

Quetype does not manage its own transport or clock.
Instead, it depends on Quex system-level timing:

2.1 Global BPM
	•	Controlled by the main Quex UI.
	•	Exposed inside Quetype as:

BPM x        // sets global BPM  

Writing into BPM updates Quex’s master clock.

2.2 Tick Resolution

The Quex master clock is divided into ticks.
Default resolution: 16 ticks per quarter note.

Inside Quetype:

TICK n      // redefine tick subdivision

2.3 Pattern Memory (P[])

Quetype has access to Quex’s pattern buffers:
	•	8 patterns (0–7)
	•	64 steps per pattern
	•	Boolean or integer values depending on mode

Quex uses these patterns for its internal rhythm engine; Quetype scripts can read/write them live.

2.4 Gate Outputs

Quex has four physical gate outputs:
	•	A, B, C, D
	•	0–5V digital pulse

Exposed in Quetype using TR.* commands.

2.5 Gate Input

Quex has one external gate input used for sync / triggers:

IN    // returns 0 or 1


⸻

3. Interpreter Architecture

Quetype uses a three-layer minimal design optimized for low RAM usage on RP2040/2350:

⸻

3.1 Layer 1: Tokenizer

The tokenizer processes one line at a time:
	•	Removes whitespace / comments
	•	Splits tokens by space
	•	Supports:
	•	identifiers: TR.PULSE, P.I, EVERY
	•	variables: A–Z
	•	numbers: decimal integers
	•	operators: + - * / % == != < > <= >= && || ! =
	•	punctuation: :

The tokenizer is deterministic and non-allocating (uses static buffers).

⸻

3.2 Layer 2: Parser

A minimal Pratt parser evaluates expressions:
	•	integer arithmetic
	•	boolean expressions
	•	variable references
	•	function calls like:

TR.PULSE A
P.I 1



It handles TELETYPE-style inline conditionals:

IF A == 3 : TR.PULSE B

And probability blocks:

PROB 30 : TR.PULSE A


⸻

3.3 Layer 3: Execution Engine

At each tick:
	1.	The interpreter reads the script line by line.
	2.	Executes valid commands sequentially.
	3.	Ignores comment lines or empty lines.
	4.	Uses protected execution (no exceptions / no dynamic allocation).
	5.	Total runtime per tick is bounded << 1ms (depending on script length).

Script execution is performed in Quex’s dedicated interpreter task, with pre-emption disabled during gate pulses.

⸻

4. Memory Model

4.1 Variables

A–Z : int32_t

Reset only by the RESET command.

4.2 Patterns

P[0..7][0..63] : uint8_t

Mode-dependent:
	•	0/1 boolean patterns or
	•	small integer patterns (0–15)

4.3 Script

Stored as text lines in flash/RAM (configurable).
Typical script length: 32 lines.

⸻

5. Command Reference

The following commands are supported by Quetype.

⸻

5.1 Gate Output Commands (TR)

Command	Description
TR.PULSE x	short pulse on output x
TR.ON x	set gate high
TR.OFF x	set gate low
TR.TOG x	toggle
TR.DELAY x t	pulse after t ms

Where x is A, B, C, or D.

⸻

5.2 Pattern Commands (P)

Command	Description
P.L n	select pattern n
P.I v	write v to current step
P.GET	read value
P.NEXT	advance one step
P.RESET	reset pointer
P.ALL v	fill pattern with v


⸻

5.3 Math / Logic

+ - * / %
== != < <= > >=
&& || !


⸻

5.4 Variables

A = 0
A++
A--
A = RND 8


⸻

5.5 Conditionals

IF condition : cmd
WHEN condition : cmd
PROB n : cmd


⸻

5.6 Timing

BPM x
TICK n


⸻

5.7 System

RESET
PRINT x


⸻

5.8 Input

IN


⸻

5.9 Quetype Extensions

EVERY n : cmd

EVERY 4 : TR.PULSE A

EUCLID k n

fills selected pattern with an Euclidean sequence

EUCLID 5 16

LFSR

A = LFSR

DRUNK v min max

A = DRUNK A 0 15

WRAP v min max

A = WRAP A 0 7


⸻

6. Integration with Quex UI

Quetype appears in Quex as:
	•	Prompter Mode (live REPL)
	•	Script Editor (editable program)
	•	Script Runner (executed every tick)

Users can:
	•	Write code live on grid/keyboard
	•	Execute commands instantly
	•	Save/load scripts
	•	Combine Quetype patterns with built-in Quex rhythm engines

⸻

7. Example Scripts

7.1 Basic probabilistic kick

EVERY 4 : TR.PULSE A
PROB 20 : TR.PULSE A

7.2 Euclidean snare + random fills

P.L 1
EUCLID 5 16
IF P.GET : TR.PULSE B
P.NEXT
PROB 10 : TR.PULSE B

7.3 Drunk hi-hat

A = DRUNK A 0 7
IF A == 0 : TR.PULSE C


⸻

8. Future Extensions

Possible additions:
	•	function definitions (small macros)
	•	per-pattern clock dividers
	•	grid input → operator triggers
	•	arc integration

⸻

9. Summary

Quetype is:
	•	deterministic
	•	expressive
	•	memory-efficient
	•	TELETYPE-compatible
	•	tightly integrated with Quex timing

It enables advanced algorithmic rhythm creation without requiring external hardware or a full scripting VM.
