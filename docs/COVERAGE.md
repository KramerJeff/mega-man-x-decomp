# Code coverage

## Summary

| Metric | Value |
| --- | --- |
| Code bytes | 38050 |
| Inline data bytes | 0 |
| Stops | 20 |
| Conflicts | 82 |
| Skipped overlapping instructions | 0 |
| Unplaced symbols | 0 |
| Raw branch operands | 0 |
| Raw jumps | 0 |
| Raw table words | 0 |
| Unused hints | 0 |
| Waiting for callers | 2 |
| Auto jump tables | 55 |
| Immediate candidates | 38 |
| Table candidates | 2230 |

## Code bytes by bank

| Bank | Bytes |
| --- | --- |
| $00 | 25519 |
| $01 | 8085 |
| $02 | 712 |
| $03 | 1200 |
| $04 | 1978 |
| $07 | 556 |

## Stops by reason

| Reason | Count |
| --- | --- |
| indirect | 19 |
| plp_unknown | 1 |

## Stops

| Address | Reason |
| --- | --- |
| $00:80E6 | indirect |
| $00:80F4 | plp_unknown |
| $00:A715 | indirect |
| $00:ACC2 | indirect |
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
| $00:E060 | indirect |
| $01:8007 | indirect |
| $03:80E3 | indirect |
| $04:932C | indirect |
| $04:9490 | indirect |
| $04:9600 | indirect |

## Conflicts

| Address | First | Second |
| --- | --- | --- |
| $00:8099 | m8 x8 | m16 x8 |
| $00:80F8 | m8 x8 | m16 x16 |
| $00:80F8 | m8 x8 | m8 x16 |
| $00:8100 | m8 x8 | m16 x16 |
| $00:8100 | m8 x8 | m16 x8 |
| $00:8100 | m8 x8 | m8 x16 |
| $00:813B | m16 x8 | m8 x8 |
| $00:87B0 | m8 x8 | m16 x8 |
| $00:88A2 | m8 x16 | m8 x8 |
| $00:88CD | m8 x8 | m8 x16 |
| $00:88D4 | m8 x8 | m16 x8 |
| $00:88EC | m16 x8 | m8 x8 |
| $00:8A87 | m8 x8 | m16 x8 |
| $00:8A92 | m16 x8 | m8 x8 |
| $00:8AE5 | m8 x8 | m16 x8 |
| $00:8C12 | m8 x8 | m16 x8 |
| $00:9894 | m8 x8 | m16 x8 |
| $00:A2C6 | m8 x8 | m16 x16 |
| $00:A358 | m8 x8 | m8 x16 |
| $00:A48D | m16 x8 | m8 x8 |
| $00:B23C | m8 x16 | m16 x8 |
| $00:B23C | m8 x16 | m8 x8 |
| $00:B7C3 | m16 x16 | m16 x8 |
| $00:B8C1 | m16 x16 | m16 x8 |
| $00:BA0A | m8 x16 | m16 x16 |
| $00:BA51 | m16 x16 | m8 x16 |
| $00:CAC3 | m16 x8 | m8 x8 |
| $00:CAF0 | m16 x8 | m8 x8 |
| $00:CB0F | m16 x8 | m8 x8 |
| $00:D338 | m16 x8 | m8 x8 |
| $00:D42D | m16 x8 | m8 x8 |
| $00:D4DD | m16 x8 | m8 x8 |
| $00:D53A | m16 x8 | m8 x8 |
| $00:DD94 | m16 x16 | m8 x16 |
| $00:E4AF | m8 x16 | m8 x8 |
| $00:E673 | m8 x8 | m16 x8 |
| $00:E8A8 | m8 x8 | m16 x8 |
| $01:9430 | m8 x16 | m8 x8 |
| $01:94AA | m8 x16 | m8 x8 |
| $01:953D | m8 x16 | m16 x16 |
| $01:9934 | m16 x8 | m8 x8 |
| $01:9982 | m16 x8 | m8 x8 |
| $01:9998 | m16 x8 | m8 x8 |
| $01:9AC9 | m16 x16 | m8 x16 |
| $01:9B2A | m16 x16 | m8 x16 |
| $01:9B2A | m16 x16 | m8 x8 |
| $01:9BB8 | m16 x16 | m8 x16 |
| $01:9BBC | m8 x16 | m8 x8 |
| $01:9C12 | m16 x16 | m8 x16 |
| $01:9C12 | m16 x16 | m8 x8 |
| $01:9C54 | m16 x16 | m8 x16 |
| $01:9C54 | m16 x16 | m8 x8 |
| $01:9D0A | m16 x8 | m8 x8 |
| $01:9D7A | m8 x16 | m8 x8 |
| $01:9E0B | m16 x16 | m8 x16 |
| $01:9E3B | m16 x16 | m8 x16 |
| $01:9E8C | m16 x16 | m8 x16 |
| $02:8000 | m16 x16 | m8 x16 |
| $02:8000 | m16 x16 | m8 x8 |
| $02:8011 | m16 x16 | m8 x16 |
| $02:8011 | m16 x16 | m8 x8 |
| $02:8031 | m8 x16 | m16 x16 |
| $02:8174 | m16 x8 | m8 x8 |
| $02:820B | m8 x8 | m16 x8 |
| $02:82D3 | m16 x16 | m8 x16 |
| $02:82D3 | m16 x16 | m8 x8 |
| $02:833E | m8 x16 | m8 x8 |
| $03:CDE7 | m16 x16 | m8 x16 |
| $03:CDE7 | m16 x16 | m8 x8 |
| $04:8F07 | m8 x16 | m8 x8 |
| $04:8F38 | m16 x16 | m16 x8 |
| $04:9011 | m8 x16 | m16 x16 |
| $04:9083 | m8 x8 | m8 x16 |
| $04:9086 | m16 x16 | m16 x8 |
| $04:9086 | m16 x16 | m8 x16 |
| $04:9086 | m16 x16 | m8 x8 |
| $04:90A0 | m8 x16 | m8 x8 |
| $04:9129 | m16 x16 | m16 x8 |
| $04:A4B3 | m16 x16 | m8 x16 |
| $04:A522 | m16 x8 | m8 x8 |
| $04:AC95 | m16 x16 | m8 x16 |
| $07:8145 | m8 x8 | m16 x8 |

## Unused hints

| Kind | Address |
| --- | --- |

## Waiting for callers

| Kind | Address |
| --- | --- |
| returns | $02:8307 |
| returns | $02:8321 |

## Auto jump tables

| Instruction | Table | Count |
| --- | --- | --- |
| $00:83E8 | $00:83EB | 3 |
| $00:84B8 | $00:84BB | 4 |
| $00:8DEA | $00:8DED | 6 |
| $00:90A9 | $00:90AC | 3 |
| $00:91AC | $00:91AF | 3 |
| $00:9316 | $00:9319 | 3 |
| $00:9541 | $00:9544 | 6 |
| $00:958B | $00:958E | 12 |
| $00:9978 | $00:997B | 7 |
| $00:9B8F | $00:9B92 | 5 |
| $00:A1BA | $00:A1BD | 5 |
| $00:A248 | $00:A24B | 4 |
| $00:BE58 | $00:BE5B | 11 |
| $00:BFDB | $00:BFDE | 16 |
| $00:C4E0 | $00:C4E3 | 2 |
| $00:D7D5 | $00:D7D8 | 4 |
| $00:D8FC | $00:D8FF | 4 |
| $00:DA22 | $00:DA25 | 5 |
| $00:DFDC | $00:DFDF | 2 |
| $00:E038 | $00:E03B | 2 |
| $00:E079 | $00:E07C | 3 |
| $00:E7B5 | $00:E7B8 | 11 |
| $00:EB2F | $00:EB32 | 10 |
| $00:EE38 | $00:EE3B | 2 |
| $01:82A3 | $01:82A6 | 36 |
| $01:82F0 | $01:82F3 | 2 |
| $01:839F | $01:83A2 | 2 |
| $01:840A | $01:840D | 2 |
| $01:8488 | $01:848B | 3 |
| $01:8524 | $01:8527 | 2 |
| $01:8602 | $01:8605 | 2 |
| $01:865D | $01:8660 | 2 |
| $01:871A | $01:871D | 4 |
| $01:8840 | $01:8843 | 2 |
| $01:8910 | $01:8913 | 2 |
| $01:89FC | $01:89FF | 3 |
| $01:8A51 | $01:8A54 | 4 |
| $01:8B59 | $01:8B5C | 3 |
| $01:8BB3 | $01:8BB6 | 8 |
| $01:8E92 | $01:8E95 | 3 |
| $01:8F5A | $01:8F5D | 4 |
| $01:8FC0 | $01:8FC3 | 3 |
| $01:9019 | $01:901C | 3 |
| $01:905D | $01:9060 | 6 |
| $01:9188 | $01:918B | 5 |
| $01:91E9 | $01:91EC | 3 |
| $01:924B | $01:924E | 5 |
| $01:931A | $01:931D | 5 |
| $01:972A | $01:972D | 2 |
| $01:9841 | $01:9844 | 3 |
| $01:A064 | $01:A067 | 4 |
| $02:80E7 | $02:80EA | 6 |
| $02:82AE | $02:82B1 | 4 |
| $03:884E | $03:8851 | 3 |
| $03:88C6 | $03:88C9 | 3 |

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
| $00:E428 | $00:FF00 | immediate | 41 |
| $00:9461 | $00:FF10 | immediate | 37 |
| $04:916A | $04:E800 | immediate | 34 |
| $00:97C5 | $00:FF40 | immediate | 25 |
| $01:90AA | $01:FC8B | immediate | 16 |
| $01:8225 | $01:A597 | immediate | 14 |
| $01:8307 | $01:A597 | immediate | 14 |
| $01:8942 | $01:A597 | immediate | 14 |
| $01:8A6E | $01:A597 | immediate | 14 |
| $01:8C1E | $01:A597 | immediate | 14 |
| $01:8D45 | $01:FF00 | immediate | 14 |
| $01:8F6D | $01:A597 | immediate | 14 |
| $01:8FD3 | $01:A597 | immediate | 14 |
| $01:9084 | $01:FED0 | immediate | 14 |
| $01:990F | $01:FF00 | immediate | 14 |
| $01:9E02 | $01:FF00 | immediate | 14 |
| $01:893D | $01:BB38 | immediate | 13 |
| $01:94F4 | $01:C000 | immediate | 13 |
| $01:9516 | $01:C000 | immediate | 13 |
| $00:8D00 | $00:FF80 | immediate | 9 |
| $00:8E0C | $00:FF80 | immediate | 9 |
| $01:8A11 | $01:F800 | immediate | 7 |
| $01:8208 | $01:FA80 | immediate | 6 |
| $01:86A5 | $01:FA80 | immediate | 6 |
| $01:8F0D | $01:FA80 | immediate | 6 |
| $03:86B8 | $03:A552 | immediate | 5 |
| $03:86BE | $03:A597 | immediate | 4 |
| $00:DB91 | $00:FA02 | immediate | 3 |
| $03:8064 | $03:BB4C | immediate | 3 |

## Table candidates

| At | Target | Kind | Score |
| --- | --- | --- | --- |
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
| $12:DA57 | $12:8900 | table | 64 |
