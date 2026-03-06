# Jak to funguje — Interpret aritmetických výrazů

## Přehled

Program čte aritmetické výrazy (jeden na řádek) a vyhodnocuje je. Podporuje operátory `+`, `-`, `*`, `/` (celočíselné dělení), závorky a kladná celá čísla. Unární operátory nejsou povoleny.

Interpret má dvě hlavní fáze:

1. **Lexer** (lexikální analýza) — převede řetězec znaků na seznam tokenů
2. **Parser** (syntaktická analýza + vyhodnocení) — zpracuje tokeny podle gramatiky a vypočítá výsledek

---

## 1. Lexer — Lexikální analýza

**Soubor:** `src/main.cpp`, funkce `tokenize()`

Lexer vezme vstupní řetězec (např. `"2 * (3+5)"`) a rozseká ho na seznam **tokenů** — strukturovaných jednotek, které reprezentují smysluplné části výrazu.

### Typy tokenů

| TokenType | Význam                  | Příklad |
|-----------|-------------------------|---------|
| `Number`  | kladné celé číslo       | `42`    |
| `Plus`    | operátor sčítání        | `+`     |
| `Minus`   | operátor odčítání       | `-`     |
| `Star`    | operátor násobení       | `*`     |
| `Slash`   | celočíselné dělení      | `/`     |
| `LParen`  | levá závorka            | `(`     |
| `RParen`  | pravá závorka           | `)`     |
| `End`     | označení konce vstupu   | —       |

### Jak to funguje

Lexer prochází vstup znak po znaku:

- **Mezery a tabulátory** se přeskakují (volný formát).
- **Číslice** — jakmile lexer narazí na první číslici, čte další číslice a skládá z nich celé číslo: znaky `'1'`, `'5'` se stanou `Token(Number, 15)`.
- **Operátory a závorky** — každý znak `+`, `-`, `*`, `/`, `(`, `)` se stane jedním tokenem.
- **Jakýkoliv jiný znak** — vyhodí výjimku (chyba).
- Na konec se přidá `Token(End)` jako zarážka.

### Příklad

Vstup: `"2 * (3+5)"`

```
Tokeny: [Number(2), Star, LParen, Number(3), Plus, Number(5), RParen, End]
```

---

## 2. Parser — Syntaktická analýza a vyhodnocení

**Soubor:** `src/main.cpp`, třída `Parser`

Parser používá metodu **rekurzivního sestupu** (recursive descent). Zpracovává proud tokenů podle gramatiky a vyhodnocuje výraz průběžně (nestaví se žádný abstraktní syntaktický strom).

### Gramatika

```
expr   → term (('+' | '-') term)*
term   → factor (('*' | '/') factor)*
factor → NUMBER | '(' expr ')'
```

Každé pravidlo gramatiky odpovídá přímo jedné metodě ve třídě `Parser`.

### Jak jsou zakódovány priority operátorů

Samotná struktura gramatiky kóduje priority operátorů:

| Metoda         | Operátory  | Priorita  |
|----------------|------------|-----------|
| `parseFactor`  | `()`, čísla| nejvyšší  |
| `parseTerm`    | `*`, `/`   | střední   |
| `parseExpr`    | `+`, `-`   | nejnižší  |

`parseExpr` volá `parseTerm`, který volá `parseFactor`. Čím hlouběji v řetězci volání, tím vyšší priorita. To znamená, že `*` a `/` vážou silněji než `+` a `-`, přesně jako standardní matematická pravidla.

### Levá asociativita

Každé pravidlo používá cyklus `while`, který zpracovává operátory zleva doprava a průběžně akumuluje výsledek. Tím je zajištěna **levá asociativita**: `8/4/2` se vyhodnotí jako `(8/4)/2 = 1`, nikoliv `8/(4/2) = 4`.

### Popis metod

#### `parseFactor()` — Nejvyšší priorita

Zpracovává nejmenší jednotky ("atomy"):

- **Token Number** — přečte hodnotu a vrátí ji.
- **Levá závorka** — konzumuje `(`, rekurzivně zavolá `parseExpr()` pro vnitřní podvýraz, pak očekává `)`.
- **Cokoliv jiného** — syntaktická chyba (výjimka).

#### `parseTerm()` — Střední priorita (`*`, `/`)

1. Zavolá `parseFactor()` pro levý operand.
2. Dokud je aktuální token `*` nebo `/`:
   - konzumuje operátor
   - zavolá `parseFactor()` pro pravý operand
   - vypočítá `result *= right` nebo `result /= right`
3. Dělení nulou vyhodí výjimku.

#### `parseExpr()` — Nejnižší priorita (`+`, `-`)

Stejná struktura jako `parseTerm()`, ale pro `+` a `-`. Jako svůj podvýraz volá `parseTerm()`.

#### `parse()` — Vstupní bod

Zavolá `parseExpr()` a poté ověří, že aktuální token je `End`. Pokud ne, ve vstupu zbyly neočekávané tokeny — syntaktická chyba.

### Ukázkový průchod: `2 * (3+5)`

```
parseExpr()
  └─ parseTerm()
       └─ parseFactor() → čte Number(2) → vrací 2
       ← vidí Star → konzumuje *
       └─ parseFactor() → vidí LParen → konzumuje (
            └─ parseExpr()                          ← rekurze!
                 └─ parseTerm()
                      └─ parseFactor() → čte Number(3) → vrací 3
                 ← vidí Plus → konzumuje +
                 └─ parseTerm()
                      └─ parseFactor() → čte Number(5) → vrací 5
                 ← 3 + 5 = 8
            ← expect RParen → konzumuje )
            ← vrací 8
       ← 2 * 8 = 16
  ← vrací 16

Výstup: 16
```

### Příklad chyby: `15 - 2**7`

```
Tokeny: [Number(15), Minus, Number(2), Star, Star, Number(7), End]

parseExpr()
  └─ parseTerm()
       └─ parseFactor() → vrací 15
  ← vidí Minus → konzumuje -
  └─ parseTerm()
       └─ parseFactor() → vrací 2
       ← vidí Star → konzumuje první *
       └─ parseFactor() → vidí Star (není číslo, není '(')
            → VÝJIMKA: "expected number or '('"

Výstup: ERROR
```

Gramatika přirozeně odmítne `**` — žádná speciální kontrola není potřeba. Po konzumaci prvního `*` metoda `parseFactor` očekává číslo nebo `(`, ale najde další `*`.

---

## 3. Funkce main

1. Přečte `n` — počet výrazů k vyhodnocení.
2. `std::getline` po `cin >> n` sežere zbývající znak nového řádku z prvního řádku (jinak by první `getline` v cyklu přečetl prázdný řetězec).
3. Pro každý z `n` řádků:
   - zavolá `tokenize()` pro vytvoření tokenů
   - vytvoří `Parser` a zavolá `parse()`
   - vypíše výsledek, nebo zachytí výjimku a vypíše `ERROR`

---

## Shrnutí

```
Vstupní řetězec
    │
    ▼
┌─────────┐    seznam tokenů     ┌─────────┐
│  Lexer  │ ───────────────────► │  Parser │ ──► celočíselný výsledek
└─────────┘                      └─────────┘
 tokenize()                     parseExpr()
                                  parseTerm()
                                    parseFactor()
```

- **Lexer** řeší práci na úrovni znaků (mezery, číslice, operátory).
- **Parser** řeší strukturu (priority, asociativita, závorky).
- Vyhodnocení probíhá přímo během parsování — nestaví se žádný mezilehlý strom.
- Všechny chyby (neplatné znaky, chybné výrazy, dělení nulou) se šíří jako výjimky a výsledkem je výpis `ERROR`.
