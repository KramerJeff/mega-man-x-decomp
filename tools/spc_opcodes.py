import re
from dataclasses import dataclass

_TABLE = """
00 nop
01 tcall {t}
02 set1 {d}.{b}
03 bbs {d}.{b},{r}
04 or a,{d}
05 or a,{a}
06 or a,(x)
07 or a,({d}+x)
08 or a,#{i}
09 or {d},{d}
0A or1 c,{m}
0B asl {d}
0C asl {a}
0D push p
0E tset {a},a
0F brk
10 bpl {r}
11 tcall {t}
12 clr1 {d}.{b}
13 bbc {d}.{b},{r}
14 or a,{d}+x
15 or a,{a}+x
16 or a,{a}+y
17 or a,({d})+y
18 or {d},#{i}
19 or (x),(y)
1A decw {d}
1B asl {d}+x
1C asl a
1D dec x
1E cmp x,{a}
1F jmp ({a}+x)
20 clrp
21 tcall {t}
22 set1 {d}.{b}
23 bbs {d}.{b},{r}
24 and a,{d}
25 and a,{a}
26 and a,(x)
27 and a,({d}+x)
28 and a,#{i}
29 and {d},{d}
2A or1 c,!{m}
2B rol {d}
2C rol {a}
2D push a
2E cbne {d},{r}
2F bra {r}
30 bmi {r}
31 tcall {t}
32 clr1 {d}.{b}
33 bbc {d}.{b},{r}
34 and a,{d}+x
35 and a,{a}+x
36 and a,{a}+y
37 and a,({d})+y
38 and {d},#{i}
39 and (x),(y)
3A incw {d}
3B rol {d}+x
3C rol a
3D inc x
3E cmp x,{d}
3F call {a}
40 setp
41 tcall {t}
42 set1 {d}.{b}
43 bbs {d}.{b},{r}
44 eor a,{d}
45 eor a,{a}
46 eor a,(x)
47 eor a,({d}+x)
48 eor a,#{i}
49 eor {d},{d}
4A and1 c,{m}
4B lsr {d}
4C lsr {a}
4D push x
4E tclr {a},a
4F pcall {p}
50 bvc {r}
51 tcall {t}
52 clr1 {d}.{b}
53 bbc {d}.{b},{r}
54 eor a,{d}+x
55 eor a,{a}+x
56 eor a,{a}+y
57 eor a,({d})+y
58 eor {d},#{i}
59 eor (x),(y)
5A cmpw ya,{d}
5B lsr {d}+x
5C lsr a
5D mov x,a
5E cmp y,{a}
5F jmp {a}
60 clrc
61 tcall {t}
62 set1 {d}.{b}
63 bbs {d}.{b},{r}
64 cmp a,{d}
65 cmp a,{a}
66 cmp a,(x)
67 cmp a,({d}+x)
68 cmp a,#{i}
69 cmp {d},{d}
6A and1 c,!{m}
6B ror {d}
6C ror {a}
6D push y
6E dbnz {d},{r}
6F ret
70 bvs {r}
71 tcall {t}
72 clr1 {d}.{b}
73 bbc {d}.{b},{r}
74 cmp a,{d}+x
75 cmp a,{a}+x
76 cmp a,{a}+y
77 cmp a,({d})+y
78 cmp {d},#{i}
79 cmp (x),(y)
7A addw ya,{d}
7B ror {d}+x
7C ror a
7D mov a,x
7E cmp y,{d}
7F reti
80 setc
81 tcall {t}
82 set1 {d}.{b}
83 bbs {d}.{b},{r}
84 adc a,{d}
85 adc a,{a}
86 adc a,(x)
87 adc a,({d}+x)
88 adc a,#{i}
89 adc {d},{d}
8A eor1 c,{m}
8B dec {d}
8C dec {a}
8D mov y,#{i}
8E pop p
8F mov {d},#{i}
90 bcc {r}
91 tcall {t}
92 clr1 {d}.{b}
93 bbc {d}.{b},{r}
94 adc a,{d}+x
95 adc a,{a}+x
96 adc a,{a}+y
97 adc a,({d})+y
98 adc {d},#{i}
99 adc (x),(y)
9A subw ya,{d}
9B dec {d}+x
9C dec a
9D mov x,sp
9E div ya,x
9F xcn a
A0 ei
A1 tcall {t}
A2 set1 {d}.{b}
A3 bbs {d}.{b},{r}
A4 sbc a,{d}
A5 sbc a,{a}
A6 sbc a,(x)
A7 sbc a,({d}+x)
A8 sbc a,#{i}
A9 sbc {d},{d}
AA mov1 c,{m}
AB inc {d}
AC inc {a}
AD cmp y,#{i}
AE pop a
AF mov (x+),a
B0 bcs {r}
B1 tcall {t}
B2 clr1 {d}.{b}
B3 bbc {d}.{b},{r}
B4 sbc a,{d}+x
B5 sbc a,{a}+x
B6 sbc a,{a}+y
B7 sbc a,({d})+y
B8 sbc {d},#{i}
B9 sbc (x),(y)
BA movw ya,{d}
BB inc {d}+x
BC inc a
BD mov sp,x
BE das a
BF mov a,(x+)
C0 di
C1 tcall {t}
C2 set1 {d}.{b}
C3 bbs {d}.{b},{r}
C4 mov {d},a
C5 mov {a},a
C6 mov (x),a
C7 mov ({d}+x),a
C8 cmp x,#{i}
C9 mov {a},x
CA mov1 {m},c
CB mov {d},y
CC mov {a},y
CD mov x,#{i}
CE pop x
CF mul ya
D0 bne {r}
D1 tcall {t}
D2 clr1 {d}.{b}
D3 bbc {d}.{b},{r}
D4 mov {d}+x,a
D5 mov {a}+x,a
D6 mov {a}+y,a
D7 mov ({d})+y,a
D8 mov {d},x
D9 mov {d}+y,x
DA movw {d},ya
DB mov {d}+x,y
DC dec y
DD mov a,y
DE cbne {d}+x,{r}
DF daa a
E0 clrv
E1 tcall {t}
E2 set1 {d}.{b}
E3 bbs {d}.{b},{r}
E4 mov a,{d}
E5 mov a,{a}
E6 mov a,(x)
E7 mov a,({d}+x)
E8 mov a,#{i}
E9 mov x,{a}
EA not1 {m}
EB mov y,{d}
EC mov y,{a}
ED notc
EE pop y
EF sleep
F0 beq {r}
F1 tcall {t}
F2 clr1 {d}.{b}
F3 bbc {d}.{b},{r}
F4 mov a,{d}+x
F5 mov a,{a}+x
F6 mov a,{a}+y
F7 mov a,({d})+y
F8 mov x,{d}
F9 mov x,{d}+y
FA mov {d},{d}
FB mov y,{d}+x
FC inc y
FD mov y,a
FE dbnz y,{r}
FF stop
"""

_TOKEN = re.compile(r"\{([a-z])\}")

_ENCODED_BYTES = {"i": 1, "d": 1, "r": 1, "p": 1, "a": 2, "m": 2}
_REVERSED_MODES = {"{d},{d}", "{d},#{i}"}


@dataclass(frozen=True)
class SpcOp:
    mnemonic: str
    mode: str
    size: int


def _kinds(mode):
    return _TOKEN.findall(mode)


def _build():
    table = {}
    for line in _TABLE.strip().splitlines():
        code, rest = line.split(" ", 1)
        mnemonic, _, mode = rest.partition(" ")
        size = 1 + sum(_ENCODED_BYTES.get(k, 0) for k in _kinds(mode))
        table[int(code, 16)] = SpcOp(mnemonic, mode, size)
    return table


SPC_OPCODES = _build()


def encoded_order(mode):
    kinds = [k for k in _kinds(mode) if k in _ENCODED_BYTES]
    order = list(range(len(kinds)))
    if mode in _REVERSED_MODES:
        order.reverse()
    return kinds, order
