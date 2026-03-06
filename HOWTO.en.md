# How It Works — Arithmetic Expression Interpreter

## Overview

The program reads arithmetic expressions (one per line) and evaluates them. It supports `+`, `-`, `*`, `/` (integer division), parentheses, and positive integers. No unary operators are allowed.

The interpreter has two main phases:

1. **Lexer** (lexical analysis) — converts a string of characters into a list of tokens
2. **Parser** (syntactic analysis + evaluation) — processes tokens according to a grammar and computes the result

---

## 1. Lexer — Lexical Analysis

**File:** `src/main.cpp`, function `tokenize()`

The lexer takes a raw input string (e.g. `"2 * (3+5)"`) and breaks it into a list of **tokens** — structured units that represent meaningful parts of the expression.

### Token Types

| TokenType | Meaning              | Example |
|-----------|----------------------|---------|
| `Number`  | positive integer     | `42`    |
| `Plus`    | addition operator    | `+`     |
| `Minus`   | subtraction operator | `-`     |
| `Star`    | multiplication       | `*`     |
| `Slash`   | integer division     | `/`     |
| `LParen`  | left parenthesis     | `(`     |
| `RParen`  | right parenthesis    | `)`     |
| `End`     | end-of-input marker  | —       |

### How It Works

The lexer iterates through the input character by character:

- **Spaces and tabs** are skipped (free format).
- **Digits** — when the first digit is found, the lexer keeps reading digits and composes the full integer value: characters `'1'`, `'5'` become `Token(Number, 15)`.
- **Operators and parentheses** — each `+`, `-`, `*`, `/`, `(`, `)` becomes a single token.
- **Any other character** — throws an exception (error).
- At the end, a `Token(End)` is appended as a sentinel.

### Example

Input: `"2 * (3+5)"`

```
Tokens: [Number(2), Star, LParen, Number(3), Plus, Number(5), RParen, End]
```

---

## 2. Parser — Syntactic Analysis and Evaluation

**File:** `src/main.cpp`, class `Parser`

The parser uses the **recursive descent** method. It processes the token stream according to a grammar and evaluates the expression on-the-fly (no abstract syntax tree is built).

### Grammar

```
expr   → term (('+' | '-') term)*
term   → factor (('*' | '/') factor)*
factor → NUMBER | '(' expr ')'
```

Each grammar rule maps directly to one method in the `Parser` class.

### How Operator Priority Is Encoded

The grammar structure itself encodes operator priorities:

| Method         | Operators  | Priority |
|----------------|------------|----------|
| `parseFactor`  | `()`, nums | highest  |
| `parseTerm`    | `*`, `/`   | medium   |
| `parseExpr`    | `+`, `-`   | lowest   |

`parseExpr` calls `parseTerm`, which calls `parseFactor`. The deeper in the call chain, the higher the priority. This means `*` and `/` bind tighter than `+` and `-`, just like standard math rules.

### Left Associativity

Each rule uses a `while` loop that processes operators left to right, accumulating the result. This ensures **left associativity**: `8/4/2` is evaluated as `(8/4)/2 = 1`, not `8/(4/2) = 4`.

### Method Details

#### `parseFactor()` — Highest Priority

Handles the smallest units ("atoms"):

- **Number token** — reads the value and returns it.
- **Left parenthesis** — consumes `(`, recursively calls `parseExpr()` for the sub-expression inside, then expects `)`.
- **Anything else** — syntax error (exception).

#### `parseTerm()` — Medium Priority (`*`, `/`)

1. Calls `parseFactor()` to get the left operand.
2. While the current token is `*` or `/`:
   - consumes the operator
   - calls `parseFactor()` for the right operand
   - computes `result *= right` or `result /= right`
3. Division by zero throws an exception.

#### `parseExpr()` — Lowest Priority (`+`, `-`)

Same structure as `parseTerm()`, but for `+` and `-`. Calls `parseTerm()` as its sub-expression.

#### `parse()` — Entry Point

Calls `parseExpr()` and then verifies the current token is `End`. If not, there are leftover tokens — syntax error.

### Walkthrough Example: `2 * (3+5)`

```
parseExpr()
  └─ parseTerm()
       └─ parseFactor() → reads Number(2) → returns 2
       ← sees Star → consumes *
       └─ parseFactor() → sees LParen → consumes (
            └─ parseExpr()                          ← recursion!
                 └─ parseTerm()
                      └─ parseFactor() → reads Number(3) → returns 3
                 ← sees Plus → consumes +
                 └─ parseTerm()
                      └─ parseFactor() → reads Number(5) → returns 5
                 ← 3 + 5 = 8
            ← expect RParen → consumes )
            ← returns 8
       ← 2 * 8 = 16
  ← returns 16

Output: 16
```

### Error Example: `15 - 2**7`

```
Tokens: [Number(15), Minus, Number(2), Star, Star, Number(7), End]

parseExpr()
  └─ parseTerm()
       └─ parseFactor() → returns 15
  ← sees Minus → consumes -
  └─ parseTerm()
       └─ parseFactor() → returns 2
       ← sees Star → consumes first *
       └─ parseFactor() → sees Star (not a number, not '(')
            → EXCEPTION: "expected number or '('"

Output: ERROR
```

The grammar naturally rejects `**` — there is no special check needed. After consuming the first `*`, `parseFactor` expects a number or `(` but finds another `*`.

---

## 3. Main Function

1. Reads `n` — the number of expressions to evaluate.
2. `std::getline` after `cin >> n` consumes the leftover newline from the first line (otherwise the first `getline` in the loop would read an empty string).
3. For each of the `n` lines:
   - calls `tokenize()` to produce tokens
   - creates a `Parser` and calls `parse()`
   - prints the result, or catches any exception and prints `ERROR`

---

## Summary

```
Input string
    │
    ▼
┌─────────┐    list of tokens    ┌─────────┐
│  Lexer  │ ───────────────────► │  Parser │ ──► integer result
└─────────┘                      └─────────┘
 tokenize()                     parseExpr()
                                  parseTerm()
                                    parseFactor()
```

- **Lexer** handles character-level details (whitespace, digits, operators).
- **Parser** handles structure (priorities, associativity, parentheses).
- Evaluation happens during parsing — no intermediate tree is built.
- All errors (bad characters, malformed expressions, division by zero) propagate as exceptions and result in `ERROR` output.
