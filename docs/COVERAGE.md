# Code coverage

## Summary

| Metric | Value |
| --- | --- |
| Code bytes | 18842 |
| Inline data bytes | 0 |
| Stops | 30 |
| Conflicts | 38 |
| Skipped overlapping instructions | 0 |
| Unplaced symbols | 0 |
| Raw branch operands | 0 |
| Auto jump tables | 19 |
| Immediate candidates | 16 |
| Table candidates | 50 |

## Code bytes by bank

| Bank | Bytes |
| --- | --- |
| $00 | 16088 |
| $01 | 700 |
| $02 | 534 |
| $03 | 40 |
| $04 | 1157 |
| $07 | 323 |

## Stops by reason

| Reason | Count |
| --- | --- |
| indirect | 30 |

## Stops

| Address | Reason |
| --- | --- |
| $00:80E6 | indirect |
| $00:8CB3 | indirect |
| $00:A035 | indirect |
| $00:A361 | indirect |
| $00:A51C | indirect |
| $00:A641 | indirect |
| $00:ABA3 | indirect |
| $00:BCCA | indirect |
| $00:C42E | indirect |
| $00:D2CD | indirect |
| $00:D342 | indirect |
| $00:D359 | indirect |
| $00:D380 | indirect |
| $00:D3AB | indirect |
| $00:D3CC | indirect |
| $00:D437 | indirect |
| $00:D48A | indirect |
| $00:D4E7 | indirect |
| $00:D544 | indirect |
| $00:DDE5 | indirect |
| $00:DEF1 | indirect |
| $00:E3B4 | indirect |
| $00:EE8F | indirect |
| $00:EFC8 | indirect |
| $01:8162 | indirect |
| $03:8018 | indirect |
| $04:932C | indirect |
| $04:9490 | indirect |
| $04:9600 | indirect |
| $07:815E | indirect |

## Conflicts

| Address | First | Second |
| --- | --- | --- |
| $00:E8A8 | m8 x8 | m16 x8 |
| $00:8100 | m8 x8 | m16 x8 |
| $00:8100 | m8 x8 | m16 x16 |
| $02:8031 | m8 x16 | m16 x16 |
| $00:80F8 | m8 x8 | m16 x16 |
| $00:80F8 | m8 x8 | m8 x16 |
| $00:8099 | m8 x8 | m16 x8 |
| $00:8100 | m8 x8 | m8 x16 |
| $00:B23C | m16 x8 | m8 x16 |
| $00:813B | m16 x8 | m8 x8 |
| $02:8011 | m16 x16 | m8 x16 |
| $00:88EC | m16 x8 | m8 x8 |
| $07:8145 | m8 x8 | m16 x8 |
| $02:8011 | m16 x16 | m8 x8 |
| $02:8000 | m8 x16 | m8 x8 |
| $00:B7C3 | m16 x16 | m16 x8 |
| $00:D53A | m8 x8 | m16 x8 |
| $00:D338 | m16 x8 | m8 x8 |
| $00:D4DD | m8 x8 | m16 x8 |
| $00:D42D | m8 x8 | m16 x8 |
| $04:9011 | m8 x16 | m16 x16 |
| $04:9083 | m8 x8 | m8 x16 |
| $01:9BB8 | m16 x8 | m8 x8 |
| $00:8A92 | m16 x8 | m8 x8 |
| $00:8AE5 | m8 x8 | m16 x8 |
| $04:9086 | m8 x8 | m16 x16 |
| $02:82D3 | m8 x8 | m8 x16 |
| $02:82D3 | m8 x8 | m16 x16 |
| $00:DD94 | m16 x16 | m8 x16 |
| $00:87B0 | m16 x8 | m8 x8 |
| $04:8F38 | m16 x16 | m16 x8 |
| $00:A2C6 | m8 x8 | m16 x16 |
| $04:9086 | m8 x8 | m16 x8 |
| $00:A48D | m16 x8 | m8 x8 |
| $00:9894 | m8 x8 | m16 x8 |
| $00:8A87 | m16 x8 | m8 x8 |
| $00:BA0A | m8 x16 | m16 x16 |
| $00:BA51 | m16 x16 | m8 x16 |

## Auto jump tables

| Instruction | Table | Count |
| --- | --- | --- |
| $00:E7B5 | $00:E7B8 | 11 |
| $00:91AC | $00:91AF | 3 |
| $00:9316 | $00:9319 | 3 |
| $00:EB2F | $00:EB32 | 10 |
| $00:EE38 | $00:EE3B | 2 |
| $00:9541 | $00:9544 | 6 |
| $00:DA22 | $00:DA25 | 5 |
| $00:D8FC | $00:D8FF | 4 |
| $00:D7D5 | $00:D7D8 | 4 |
| $02:80E7 | $02:80EA | 6 |
| $00:9978 | $00:997B | 7 |
| $00:9B8F | $00:9B92 | 5 |
| $02:82AE | $02:82B1 | 4 |
| $00:A248 | $00:A24B | 4 |
| $00:A1BA | $00:A1BD | 5 |
| $00:958B | $00:958E | 12 |
| $00:90A9 | $00:90AC | 3 |
| $00:84B8 | $00:84BB | 4 |
| $00:83E8 | $00:83EB | 3 |

## Immediate candidates

| At | Target | Kind | Score |
| --- | --- | --- | --- |
| $00:97BB | $00:FE00 | immediate | 64 |
| $00:97E4 | $00:FC00 | immediate | 64 |
| $00:9815 | $00:FC00 | immediate | 64 |
| $00:B675 | $00:FC1F | immediate | 64 |
| $04:903E | $04:FF00 | immediate | 64 |
| $04:91D0 | $04:FF00 | immediate | 64 |
| $00:B76C | $00:FF00 | immediate | 41 |
| $00:D792 | $00:FF00 | immediate | 41 |
| $00:D7BD | $00:FF00 | immediate | 41 |
| $04:916A | $04:E800 | immediate | 34 |
| $00:B175 | $00:F1B7 | immediate | 27 |
| $00:97C5 | $00:FF40 | immediate | 25 |
| $00:A1D9 | $00:A597 | immediate | 10 |
| $00:BAAE | $00:A600 | immediate | 5 |
| $00:DCE9 | $00:E000 | immediate | 4 |
| $00:DB91 | $00:FA02 | immediate | 3 |

## Table candidates

| At | Target | Kind | Score |
| --- | --- | --- | --- |
| $00:A4FC | $00:BD20 | table | 64 |
| $06:CBAE | $06:FC00 | table | 64 |
| $06:DEA8 | $06:FE00 | table | 64 |
| $06:E3EA | $06:FF00 | table | 64 |
| $0C:802D | $0C:BF1F | table | 64 |
| $0C:859C | $0C:CDFE | table | 64 |
| $0C:86C8 | $0C:C300 | table | 64 |
| $0C:875A | $0C:A54B | table | 64 |
| $0C:88CA | $0C:CC68 | table | 64 |
| $0C:8999 | $0C:9C58 | table | 64 |
| $0C:D404 | $0C:C040 | table | 64 |
| $0C:DB5F | $0C:A800 | table | 64 |
| $0C:DB8A | $0C:FB75 | table | 64 |
| $0C:E0C7 | $0C:CA06 | table | 64 |
| $0C:E0D9 | $0C:C203 | table | 64 |
| $0C:E131 | $0C:C204 | table | 64 |
| $0C:E39D | $0C:C00D | table | 64 |
| $0C:E461 | $0C:CA01 | table | 64 |
| $0C:E61B | $0C:C203 | table | 64 |
| $0C:E6C1 | $0C:C10F | table | 64 |
| $0C:EC5F | $0C:C10F | table | 64 |
| $0C:EC75 | $0C:C10F | table | 64 |
| $0C:F433 | $0C:C11D | table | 64 |
| $0C:F451 | $0C:C203 | table | 64 |
| $0C:F795 | $0C:C117 | table | 64 |
| $0C:FDEA | $0C:E77F | table | 64 |
| $0D:8052 | $0D:8D89 | table | 64 |
| $0D:8079 | $0D:8D8C | table | 64 |
| $0D:8085 | $0D:8D8D | table | 64 |
| $0D:813F | $0D:8D9D | table | 64 |
| $0D:814B | $0D:8D9E | table | 64 |
| $0D:8196 | $0D:8DA3 | table | 64 |
| $0D:89DF | $0D:8E84 | table | 64 |
| $0D:8A0F | $0D:8E87 | table | 64 |
| $0D:8A29 | $0D:8A30 | table | 64 |
| $0D:8A81 | $0D:8E8E | table | 64 |
| $0D:905A | $0D:8E84 | table | 64 |
| $0D:910B | $0D:8E84 | table | 64 |
| $0D:9228 | $0D:8F84 | table | 64 |
| $0D:9C6E | $0D:A458 | table | 64 |
| $0D:A290 | $0D:8E84 | table | 64 |
| $11:A83B | $11:F5FA | table | 64 |
| $11:ABD5 | $11:FA80 | table | 64 |
| $11:D82A | $11:FF00 | table | 64 |
| $12:803A | $12:8A0D | table | 64 |
| $12:9E5F | $12:8A00 | table | 64 |
| $12:B9C7 | $12:8500 | table | 64 |
| $12:BA01 | $12:8A00 | table | 64 |
| $12:BA09 | $12:8A00 | table | 64 |
| $12:DA47 | $12:8800 | table | 64 |
