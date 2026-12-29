# Code coverage

## Summary

| Metric | Value |
| --- | --- |
| Code bytes | 192568 |
| Inline data bytes | 0 |
| Stops | 4 |
| Conflicts | 560 |
| Skipped overlapping instructions | 0 |
| Unplaced symbols | 0 |
| Raw branch operands | 0 |
| Raw jumps | 0 |
| Raw indirect jumps | 0 |
| Raw table words | 0 |
| Raw data refs | 0 |
| Yield-dependent refs | 765 |
| Yield-dependent refs by bank | $06 765 |
| Tables skipped | 0 |
| SPC code bytes | 2518 |
| SPC raw branches | 0 |
| Unused hints | 0 |
| Waiting for callers | 0 |
| Auto jump tables | 365 |
| Immediate candidates | 101 |
| Table candidates | 569 |

## Code bytes by bank

| Bank | Bytes |
| --- | --- |
| $00 | 29123 |
| $01 | 31433 |
| $02 | 31611 |
| $03 | 31520 |
| $04 | 10703 |
| $06 | 74 |
| $07 | 31482 |
| $08 | 26622 |

## Stops by reason

| Reason | Count |
| --- | --- |
| indirect | 1 |
| overlap | 2 |
| plp_unknown | 1 |

## Stops

| Address | Reason |
| --- | --- |
| $00:80E6 | indirect |
| $00:80F4 | plp_unknown |
| $01:A274 | overlap |
| $01:A290 | overlap |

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
| $00:88A2 | m8 x8 | m16 x16 |
| $00:88A2 | m8 x8 | m16 x8 |
| $00:88A2 | m8 x8 | m8 x16 |
| $00:88CD | m8 x8 | m16 x8 |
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
| $00:AD3D | m8 x8 | m16 x8 |
| $00:AE93 | m8 x8 | m16 x8 |
| $00:B071 | m8 x8 | m16 x8 |
| $00:B23C | m8 x16 | m16 x8 |
| $00:B23C | m8 x16 | m8 x8 |
| $00:B7C3 | m16 x16 | m16 x8 |
| $00:B8C1 | m16 x16 | m16 x8 |
| $00:B8C1 | m16 x16 | m8 x8 |
| $00:BA0A | m8 x16 | m16 x16 |
| $00:BA51 | m16 x16 | m8 x16 |
| $00:CAC3 | m16 x8 | m8 x8 |
| $00:CAF0 | m16 x8 | m8 x8 |
| $00:CB0F | m16 x8 | m8 x8 |
| $00:CE9A | m16 x16 | m16 x8 |
| $00:D338 | m16 x8 | m8 x8 |
| $00:D42D | m16 x8 | m8 x8 |
| $00:D4DD | m16 x8 | m8 x8 |
| $00:D53A | m16 x8 | m8 x8 |
| $00:DD94 | m16 x16 | m8 x16 |
| $00:E008 | m8 x8 | m16 x8 |
| $00:E018 | m8 x8 | m16 x8 |
| $00:E4AF | m8 x16 | m8 x8 |
| $00:E673 | m8 x8 | m16 x8 |
| $00:E8A8 | m8 x8 | m16 x8 |
| $01:812E | m16 x8 | m8 x8 |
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
| $01:9F8A | m16 x16 | m8 x8 |
| $01:9FB2 | m8 x16 | m8 x8 |
| $01:A18C | m8 x16 | m8 x8 |
| $01:B11E | m8 x8 | m8 x16 |
| $01:B18E | m16 x16 | m8 x16 |
| $01:B264 | m8 x16 | m8 x8 |
| $01:B285 | m8 x8 | m8 x16 |
| $01:B2C0 | m8 x16 | m8 x8 |
| $01:B35D | m8 x16 | m8 x8 |
| $01:B37D | m16 x16 | m8 x16 |
| $01:B5EC | m16 x16 | m8 x16 |
| $01:B767 | m16 x16 | m8 x16 |
| $01:B9C6 | m8 x8 | m16 x8 |
| $01:BD4E | m16 x16 | m8 x16 |
| $01:BDF1 | m8 x8 | m8 x16 |
| $01:BE9D | m16 x8 | m8 x8 |
| $01:BF59 | m16 x16 | m8 x16 |
| $01:BF96 | m16 x16 | m8 x16 |
| $01:BF9E | m8 x8 | m8 x16 |
| $01:C134 | m8 x8 | m8 x16 |
| $01:C8F6 | m8 x8 | m8 x16 |
| $01:CA6C | m16 x8 | m16 x16 |
| $01:CAA7 | m16 x16 | m8 x16 |
| $01:CAE2 | m8 x8 | m16 x16 |
| $01:CB03 | m16 x16 | m8 x16 |
| $01:CDBD | m8 x8 | m16 x8 |
| $01:D02E | m16 x16 | m8 x16 |
| $01:D200 | m16 x8 | m16 x16 |
| $01:D2BB | m8 x16 | m16 x16 |
| $01:D3AB | m8 x8 | m16 x8 |
| $01:D6EE | m16 x16 | m8 x16 |
| $01:D8C6 | m8 x8 | m16 x8 |
| $01:D91E | m8 x8 | m16 x8 |
| $01:DA93 | m8 x16 | m8 x8 |
| $01:DB75 | m8 x8 | m8 x16 |
| $01:DBA7 | m8 x8 | m8 x16 |
| $01:DBD9 | m8 x8 | m8 x16 |
| $01:E11A | m16 x8 | m8 x8 |
| $01:ED87 | m8 x8 | m16 x8 |
| $01:F4AD | m8 x8 | m16 x8 |
| $01:F53A | m16 x8 | m8 x8 |
| $01:F6DC | m16 x16 | m8 x8 |
| $01:F71F | m16 x16 | m8 x16 |
| $01:FAEB | m8 x8 | m8 x16 |
| $01:FB2D | m8 x8 | m8 x16 |
| $01:FB90 | m8 x8 | m8 x16 |
| $01:FBF5 | m8 x8 | m8 x16 |
| $01:FE20 | m8 x8 | m16 x16 |
| $01:FE79 | m16 x16 | m8 x16 |
| $01:FF20 | m8 x8 | m16 x8 |
| $02:8000 | m16 x16 | m8 x16 |
| $02:8000 | m16 x16 | m8 x8 |
| $02:8011 | m16 x16 | m8 x16 |
| $02:8011 | m16 x16 | m8 x8 |
| $02:8031 | m8 x16 | m16 x16 |
| $02:806E | m16 x8 | m8 x16 |
| $02:806E | m16 x8 | m8 x8 |
| $02:808F | m8 x8 | m16 x8 |
| $02:808F | m8 x8 | m8 x16 |
| $02:80B4 | m16 x8 | m16 x16 |
| $02:80B4 | m16 x8 | m8 x16 |
| $02:80B4 | m16 x8 | m8 x8 |
| $02:8174 | m16 x8 | m8 x8 |
| $02:820A | m8 x8 | m16 x16 |
| $02:820A | m8 x8 | m16 x8 |
| $02:820B | m8 x8 | m16 x8 |
| $02:823E | m8 x16 | m16 x8 |
| $02:823E | m8 x16 | m8 x8 |
| $02:825D | m8 x8 | m16 x16 |
| $02:825D | m8 x8 | m16 x8 |
| $02:825D | m8 x8 | m8 x16 |
| $02:82B9 | m16 x16 | m8 x16 |
| $02:82B9 | m16 x16 | m8 x8 |
| $02:82D3 | m16 x16 | m16 x8 |
| $02:82D3 | m16 x16 | m8 x16 |
| $02:82D3 | m16 x16 | m8 x8 |
| $02:82ED | m8 x8 | m8 x16 |
| $02:8307 | m16 x16 | m8 x8 |
| $02:8321 | m16 x16 | m16 x8 |
| $02:8321 | m16 x16 | m8 x16 |
| $02:8321 | m16 x16 | m8 x8 |
| $02:833E | m8 x16 | m8 x8 |
| $02:8358 | m16 x8 | m8 x16 |
| $02:8358 | m16 x8 | m8 x8 |
| $02:8387 | m16 x8 | m16 x16 |
| $02:8387 | m16 x8 | m8 x16 |
| $02:8387 | m16 x8 | m8 x8 |
| $02:8398 | m8 x16 | m16 x16 |
| $02:8398 | m8 x16 | m16 x8 |
| $02:8398 | m8 x16 | m8 x8 |
| $02:83A3 | m16 x16 | m16 x8 |
| $02:83A3 | m16 x16 | m8 x16 |
| $02:83A3 | m16 x16 | m8 x8 |
| $02:844A | m8 x16 | m8 x8 |
| $02:899C | m16 x16 | m8 x8 |
| $02:9024 | m16 x16 | m8 x16 |
| $02:910E | m16 x16 | m8 x16 |
| $02:93F3 | m8 x16 | m8 x8 |
| $02:9B35 | m16 x16 | m8 x16 |
| $02:9E46 | m8 x8 | m16 x8 |
| $02:A084 | m8 x16 | m8 x8 |
| $02:A08C | m8 x16 | m8 x8 |
| $02:A762 | m16 x16 | m8 x16 |
| $02:A79D | m16 x16 | m8 x16 |
| $02:A7D8 | m16 x8 | m8 x8 |
| $02:ABEC | m16 x16 | m8 x16 |
| $02:ACBF | m16 x8 | m8 x8 |
| $02:AD0A | m16 x8 | m8 x8 |
| $02:AD9F | m16 x8 | m8 x8 |
| $02:AE15 | m16 x16 | m8 x16 |
| $02:AE15 | m16 x16 | m8 x8 |
| $02:AF42 | m8 x8 | m16 x8 |
| $02:B2CF | m16 x8 | m8 x8 |
| $02:B414 | m16 x16 | m16 x8 |
| $02:B62D | m16 x8 | m8 x8 |
| $02:B6BE | m8 x8 | m8 x16 |
| $02:BA05 | m16 x16 | m8 x16 |
| $02:BA6C | m8 x16 | m8 x8 |
| $02:BA83 | m8 x16 | m8 x8 |
| $02:BB27 | m8 x16 | m8 x8 |
| $02:BBD8 | m8 x16 | m8 x8 |
| $02:BC26 | m16 x16 | m8 x16 |
| $02:BC4E | m16 x16 | m8 x16 |
| $02:BC51 | m8 x16 | m8 x8 |
| $02:BD0E | m8 x16 | m16 x16 |
| $02:BD0E | m8 x16 | m8 x8 |
| $02:BD11 | m8 x16 | m16 x16 |
| $02:BD11 | m8 x16 | m8 x8 |
| $02:BD3F | m16 x16 | m8 x16 |
| $02:BD58 | m8 x16 | m8 x8 |
| $02:C037 | m8 x8 | m16 x8 |
| $02:C185 | m16 x8 | m8 x8 |
| $02:C25B | m16 x8 | m8 x8 |
| $02:C837 | m16 x16 | m8 x16 |
| $02:CAB2 | m8 x8 | m16 x8 |
| $02:CAD0 | m8 x8 | m16 x8 |
| $02:CB2D | m8 x8 | m16 x8 |
| $02:CC5A | m8 x8 | m8 x16 |
| $02:CC63 | m8 x16 | m8 x8 |
| $02:CD8D | m8 x16 | m8 x8 |
| $02:CE76 | m16 x8 | m8 x8 |
| $02:CE88 | m8 x8 | m16 x8 |
| $02:D7D7 | m8 x16 | m16 x8 |
| $02:D7D7 | m8 x16 | m8 x8 |
| $02:D8E6 | m8 x16 | m8 x8 |
| $02:D9AF | m16 x16 | m8 x16 |
| $02:DB50 | m16 x16 | m8 x16 |
| $02:DB7A | m16 x16 | m8 x16 |
| $02:DE8D | m16 x8 | m8 x8 |
| $02:DEB9 | m8 x8 | m8 x16 |
| $02:DF36 | m8 x16 | m8 x8 |
| $02:DF4F | m8 x8 | m16 x8 |
| $02:E0F3 | m8 x8 | m16 x8 |
| $02:E181 | m8 x8 | m16 x8 |
| $02:E2A8 | m8 x8 | m8 x16 |
| $02:E32B | m8 x8 | m8 x16 |
| $02:E6F7 | m16 x16 | m8 x16 |
| $02:E6FC | m8 x8 | m16 x16 |
| $02:E724 | m16 x16 | m8 x16 |
| $02:E9AA | m8 x16 | m8 x8 |
| $02:EA2B | m8 x8 | m16 x16 |
| $02:EA2B | m8 x8 | m8 x16 |
| $02:EA59 | m16 x16 | m8 x16 |
| $02:EA83 | m16 x8 | m16 x16 |
| $02:EABF | m16 x16 | m8 x16 |
| $02:F0D5 | m8 x8 | m8 x16 |
| $02:F112 | m8 x16 | m8 x8 |
| $02:F615 | m16 x16 | m8 x16 |
| $02:F7F2 | m16 x16 | m8 x8 |
| $02:FA6C | m16 x16 | m8 x8 |
| $02:FB57 | m16 x8 | m8 x16 |
| $02:FBFD | m8 x8 | m8 x16 |
| $02:FCAD | m16 x16 | m8 x16 |
| $02:FDCA | m8 x8 | m16 x8 |
| $02:FE75 | m16 x16 | m8 x16 |
| $02:FF1E | m8 x16 | m8 x8 |
| $02:FF60 | m16 x16 | m8 x16 |
| $02:FFA5 | m8 x8 | m16 x8 |
| $03:85FD | m16 x8 | m8 x8 |
| $03:8B9B | m8 x8 | m8 x16 |
| $03:8BD0 | m8 x8 | m8 x16 |
| $03:9051 | m8 x16 | m16 x16 |
| $03:9097 | m16 x16 | m8 x16 |
| $03:917A | m16 x16 | m8 x16 |
| $03:91B2 | m8 x16 | m16 x16 |
| $03:9921 | m16 x16 | m8 x16 |
| $03:9930 | m8 x8 | m8 x16 |
| $03:9B58 | m8 x8 | m8 x16 |
| $03:9F62 | m16 x16 | m8 x16 |
| $03:9FA7 | m16 x16 | m8 x16 |
| $03:A1D8 | m16 x16 | m8 x16 |
| $03:A27F | m8 x8 | m8 x16 |
| $03:A29C | m8 x16 | m8 x8 |
| $03:A2B5 | m16 x16 | m8 x16 |
| $03:A55F | m8 x8 | m8 x16 |
| $03:A73B | m8 x16 | m8 x8 |
| $03:A7E7 | m8 x8 | m8 x16 |
| $03:A7FF | m8 x16 | m8 x8 |
| $03:A8BA | m16 x16 | m8 x16 |
| $03:ADED | m8 x8 | m16 x8 |
| $03:B106 | m8 x16 | m16 x16 |
| $03:B729 | m16 x16 | m8 x16 |
| $03:B7DB | m8 x8 | m8 x16 |
| $03:B9C8 | m8 x16 | m8 x8 |
| $03:BA2C | m8 x16 | m16 x16 |
| $03:BA87 | m16 x16 | m8 x16 |
| $03:BA94 | m16 x16 | m8 x8 |
| $03:BACE | m8 x8 | m8 x16 |
| $03:BB38 | m16 x16 | m16 x8 |
| $03:BB48 | m8 x8 | m8 x16 |
| $03:BBD0 | m16 x16 | m8 x16 |
| $03:BBEC | m8 x16 | m16 x16 |
| $03:BC0E | m16 x16 | m8 x16 |
| $03:BC49 | m16 x8 | m8 x8 |
| $03:BE25 | m16 x16 | m8 x16 |
| $03:BEBF | m16 x16 | m8 x16 |
| $03:BEC3 | m16 x16 | m16 x8 |
| $03:BED2 | m8 x8 | m8 x16 |
| $03:C322 | m8 x8 | m8 x16 |
| $03:C43E | m8 x8 | m16 x8 |
| $03:C545 | m16 x16 | m8 x16 |
| $03:C5A6 | m16 x8 | m8 x8 |
| $03:CA35 | m8 x16 | m8 x8 |
| $03:CDE7 | m16 x16 | m8 x16 |
| $03:CDE7 | m16 x16 | m8 x8 |
| $03:CF48 | m16 x16 | m8 x16 |
| $03:D752 | m16 x16 | m8 x16 |
| $03:D7A9 | m16 x16 | m8 x16 |
| $03:D7EA | m16 x16 | m8 x16 |
| $03:D843 | m16 x16 | m8 x16 |
| $03:DA80 | m16 x16 | m8 x16 |
| $03:DA93 | m8 x8 | m8 x16 |
| $03:DB01 | m8 x8 | m8 x16 |
| $03:DBD4 | m16 x8 | m8 x8 |
| $03:DD64 | m16 x16 | m8 x16 |
| $03:DE59 | m8 x8 | m16 x8 |
| $03:DF35 | m16 x8 | m8 x8 |
| $03:E072 | m8 x16 | m16 x8 |
| $03:E09E | m16 x16 | m8 x8 |
| $03:E11C | m8 x16 | m8 x8 |
| $03:E293 | m16 x8 | m8 x8 |
| $03:E2C5 | m8 x8 | m16 x8 |
| $03:E33F | m16 x8 | m8 x8 |
| $03:E38F | m16 x8 | m8 x8 |
| $03:E3D4 | m8 x8 | m16 x8 |
| $03:E56F | m8 x8 | m16 x8 |
| $03:E5A6 | m8 x8 | m16 x8 |
| $03:EE20 | m8 x8 | m16 x8 |
| $03:EEC0 | m16 x16 | m8 x16 |
| $03:EF9D | m16 x16 | m8 x16 |
| $03:EFFB | m16 x16 | m8 x16 |
| $03:F182 | m16 x16 | m8 x16 |
| $03:F184 | m16 x8 | m8 x8 |
| $03:F32D | m16 x16 | m8 x16 |
| $03:FB0D | m16 x16 | m8 x8 |
| $03:FE9D | m16 x16 | m8 x16 |
| $03:FF33 | m8 x16 | m16 x8 |
| $03:FF33 | m8 x16 | m8 x8 |
| $04:8000 | m8 x16 | m8 x8 |
| $04:8011 | m16 x8 | m8 x8 |
| $04:80E9 | m16 x16 | m8 x16 |
| $04:8EEA | m16 x8 | m16 x16 |
| $04:8EEA | m16 x8 | m8 x16 |
| $04:8EEA | m16 x8 | m8 x8 |
| $04:8F07 | m16 x8 | m8 x16 |
| $04:8F07 | m16 x8 | m8 x8 |
| $04:8F38 | m16 x16 | m16 x8 |
| $04:8F52 | m16 x16 | m8 x8 |
| $04:8F9C | m16 x16 | m16 x8 |
| $04:9011 | m8 x16 | m16 x16 |
| $04:9083 | m8 x8 | m8 x16 |
| $04:9086 | m16 x16 | m16 x8 |
| $04:9086 | m16 x16 | m8 x16 |
| $04:9086 | m16 x16 | m8 x8 |
| $04:90A0 | m16 x8 | m8 x16 |
| $04:90A0 | m16 x8 | m8 x8 |
| $04:90A4 | m16 x8 | m8 x16 |
| $04:9111 | m16 x16 | m16 x8 |
| $04:9111 | m16 x16 | m8 x8 |
| $04:9129 | m16 x16 | m16 x8 |
| $04:92AC | m16 x16 | m8 x16 |
| $04:972E | m8 x16 | m16 x16 |
| $04:9775 | m8 x16 | m16 x16 |
| $04:97C8 | m8 x16 | m16 x16 |
| $04:9811 | m8 x16 | m16 x16 |
| $04:9B03 | m8 x16 | m8 x8 |
| $04:9B43 | m8 x16 | m8 x8 |
| $04:9B58 | m8 x16 | m16 x16 |
| $04:9B79 | m16 x16 | m8 x16 |
| $04:9B93 | m8 x16 | m16 x16 |
| $04:9BC5 | m16 x16 | m8 x16 |
| $04:9C0E | m8 x16 | m16 x16 |
| $04:9C0E | m8 x16 | m8 x8 |
| $04:9F2F | m16 x8 | m8 x16 |
| $04:9F2F | m16 x8 | m8 x8 |
| $04:9FEB | m8 x8 | m8 x16 |
| $04:A003 | m8 x8 | m8 x16 |
| $04:A09C | m8 x8 | m16 x8 |
| $04:A1D5 | m8 x16 | m8 x8 |
| $04:A316 | m8 x16 | m8 x8 |
| $04:A31F | m16 x16 | m8 x8 |
| $04:A464 | m16 x16 | m8 x16 |
| $04:A467 | m16 x16 | m16 x8 |
| $04:A467 | m16 x16 | m8 x8 |
| $04:A4B3 | m16 x16 | m8 x16 |
| $04:A4B5 | m8 x16 | m8 x8 |
| $04:A4D0 | m16 x8 | m8 x8 |
| $04:A522 | m16 x8 | m8 x8 |
| $04:A524 | m8 x16 | m8 x8 |
| $04:A54C | m16 x16 | m8 x16 |
| $04:AADA | m16 x16 | m8 x16 |
| $04:AADA | m16 x16 | m8 x8 |
| $04:AB56 | m16 x8 | m8 x8 |
| $04:AB81 | m16 x8 | m8 x8 |
| $04:AC33 | m8 x16 | m8 x8 |
| $04:AC95 | m16 x16 | m8 x16 |
| $04:AD51 | m16 x8 | m8 x8 |
| $04:B225 | m8 x8 | m16 x8 |
| $04:B443 | m16 x16 | m8 x16 |
| $04:B5A9 | m8 x16 | m8 x8 |
| $04:B5DA | m8 x16 | m8 x8 |
| $04:B60B | m16 x16 | m8 x16 |
| $04:B630 | m16 x16 | m8 x16 |
| $04:B832 | m16 x16 | m8 x16 |
| $04:B832 | m16 x16 | m8 x8 |
| $04:B8A5 | m8 x16 | m8 x8 |
| $06:E3D7 | m16 x8 | m8 x8 |
| $07:8145 | m8 x8 | m16 x8 |
| $07:88B2 | m16 x16 | m8 x16 |
| $07:8A6D | m16 x8 | m8 x8 |
| $07:8D8F | m16 x16 | m8 x16 |
| $07:8E39 | m16 x16 | m8 x16 |
| $07:8ED9 | m16 x8 | m8 x8 |
| $07:8EE9 | m8 x8 | m16 x8 |
| $07:9298 | m8 x8 | m16 x8 |
| $07:94D9 | m16 x16 | m8 x16 |
| $07:9582 | m16 x16 | m8 x16 |
| $07:9687 | m16 x8 | m8 x8 |
| $07:9782 | m16 x16 | m8 x16 |
| $07:98BB | m8 x16 | m16 x16 |
| $07:992D | m16 x16 | m8 x16 |
| $07:9CB4 | m8 x8 | m16 x8 |
| $07:9E3D | m8 x8 | m8 x16 |
| $07:9EF2 | m8 x8 | m16 x16 |
| $07:9F46 | m16 x16 | m8 x16 |
| $07:A024 | m8 x16 | m8 x8 |
| $07:A027 | m8 x8 | m8 x16 |
| $07:A2BB | m8 x8 | m16 x8 |
| $07:A384 | m8 x8 | m16 x8 |
| $07:A3E9 | m16 x16 | m8 x16 |
| $07:A42E | m16 x8 | m8 x8 |
| $07:A697 | m16 x16 | m8 x8 |
| $07:A72B | m16 x8 | m8 x8 |
| $07:A7ED | m16 x8 | m8 x8 |
| $07:A822 | m16 x16 | m8 x16 |
| $07:A835 | m8 x16 | m16 x16 |
| $07:A8C0 | m8 x16 | m16 x16 |
| $07:A916 | m16 x8 | m8 x8 |
| $07:B02B | m16 x8 | m8 x8 |
| $07:B048 | m16 x8 | m8 x8 |
| $07:B0B6 | m8 x16 | m8 x8 |
| $07:B270 | m8 x16 | m8 x8 |
| $07:B276 | m8 x8 | m8 x16 |
| $07:B440 | m16 x16 | m8 x16 |
| $07:B4F2 | m8 x16 | m16 x8 |
| $07:B50A | m8 x16 | m8 x8 |
| $07:B53D | m8 x16 | m8 x8 |
| $07:B55F | m16 x8 | m8 x8 |
| $07:B69C | m16 x16 | m8 x16 |
| $07:B6E7 | m16 x16 | m8 x16 |
| $07:B7AF | m16 x16 | m8 x16 |
| $07:B9E7 | m8 x16 | m8 x8 |
| $07:BBB7 | m16 x16 | m8 x16 |
| $07:BC04 | m16 x8 | m8 x8 |
| $07:BE81 | m16 x8 | m8 x8 |
| $07:BEC7 | m8 x8 | m16 x8 |
| $07:BEF0 | m8 x8 | m16 x8 |
| $07:BF17 | m8 x8 | m8 x16 |
| $07:C077 | m16 x16 | m8 x16 |
| $07:C0AD | m16 x8 | m8 x8 |
| $07:C23F | m8 x8 | m16 x8 |
| $07:C91C | m16 x16 | m8 x16 |
| $07:C949 | m16 x16 | m8 x16 |
| $07:CA78 | m16 x16 | m8 x16 |
| $07:CF5A | m16 x16 | m8 x16 |
| $07:CFB0 | m8 x16 | m8 x8 |
| $07:D00F | m16 x16 | m8 x16 |
| $07:D3AC | m8 x8 | m16 x8 |
| $07:D4F7 | m16 x16 | m8 x16 |
| $07:D537 | m16 x16 | m8 x16 |
| $07:D555 | m16 x8 | m8 x8 |
| $07:D7D0 | m8 x8 | m16 x8 |
| $07:D846 | m16 x16 | m8 x16 |
| $07:DB0E | m8 x8 | m16 x8 |
| $07:DBE5 | m8 x8 | m16 x8 |
| $07:DC0D | m8 x8 | m16 x8 |
| $07:DD1E | m16 x16 | m8 x16 |
| $07:DDCD | m16 x16 | m8 x16 |
| $07:DE90 | m16 x16 | m8 x16 |
| $07:E034 | m16 x16 | m8 x16 |
| $07:E164 | m8 x8 | m16 x8 |
| $07:E1C0 | m16 x16 | m8 x16 |
| $07:E283 | m8 x8 | m8 x16 |
| $07:E3E9 | m16 x8 | m8 x8 |
| $07:E443 | m8 x16 | m8 x8 |
| $07:E45F | m8 x8 | m16 x8 |
| $07:E5F9 | m8 x16 | m8 x8 |
| $07:E627 | m8 x8 | m8 x16 |
| $07:E655 | m8 x8 | m8 x16 |
| $07:E750 | m8 x16 | m8 x8 |
| $07:E8D6 | m8 x16 | m8 x8 |
| $07:E8FC | m8 x8 | m16 x8 |
| $07:E945 | m8 x16 | m8 x8 |
| $07:E95E | m16 x8 | m8 x8 |
| $07:E964 | m8 x8 | m16 x8 |
| $07:EA12 | m8 x8 | m16 x8 |
| $07:EA6F | m8 x8 | m8 x16 |
| $07:EA9C | m16 x16 | m8 x16 |
| $07:EADA | m16 x16 | m8 x16 |
| $07:EAF0 | m16 x16 | m8 x16 |
| $07:EB06 | m16 x16 | m8 x16 |
| $07:EB52 | m16 x8 | m8 x8 |
| $07:EBB1 | m8 x8 | m16 x16 |
| $07:EBFB | m16 x16 | m8 x16 |
| $07:EC4F | m16 x8 | m8 x8 |
| $07:ED6E | m8 x8 | m8 x16 |
| $07:EDE8 | m16 x16 | m8 x16 |
| $07:EE16 | m8 x16 | m8 x8 |
| $07:EF8E | m16 x8 | m8 x8 |
| $07:F13F | m16 x8 | m8 x8 |
| $07:F166 | m8 x16 | m8 x8 |
| $07:F1F9 | m8 x8 | m16 x8 |
| $07:F34F | m8 x8 | m16 x8 |
| $07:F48A | m16 x8 | m8 x8 |
| $07:F512 | m8 x8 | m8 x16 |
| $07:F56C | m16 x16 | m8 x16 |
| $07:F7F0 | m8 x8 | m16 x16 |
| $07:FC07 | m8 x16 | m8 x8 |
| $07:FC36 | m8 x16 | m8 x8 |
| $07:FC63 | m16 x8 | m8 x8 |
| $07:FC94 | m8 x8 | m8 x16 |
| $07:FD43 | m8 x8 | m8 x16 |
| $07:FDC6 | m16 x8 | m8 x16 |
| $07:FEA9 | m16 x16 | m8 x16 |
| $07:FED2 | m16 x16 | m8 x16 |
| $08:8182 | m8 x8 | m8 x16 |
| $08:8431 | m8 x8 | m8 x16 |
| $08:8494 | m8 x8 | m8 x16 |
| $08:8B51 | m16 x16 | m8 x16 |
| $08:8EF2 | m8 x8 | m8 x16 |
| $08:8FE9 | m8 x16 | m8 x8 |
| $08:954D | m8 x16 | m8 x8 |
| $08:9770 | m16 x16 | m8 x16 |
| $08:9798 | m16 x16 | m8 x16 |
| $08:9EF3 | m16 x16 | m8 x16 |
| $08:A2F1 | m8 x8 | m16 x16 |
| $08:A319 | m16 x16 | m8 x16 |
| $08:A775 | m16 x16 | m8 x16 |
| $08:A982 | m16 x16 | m8 x16 |
| $08:AD38 | m16 x16 | m8 x16 |
| $08:B13E | m8 x8 | m8 x16 |
| $08:B2FF | m8 x8 | m16 x8 |
| $08:B409 | m16 x16 | m8 x16 |
| $08:B60D | m8 x8 | m16 x8 |
| $08:B665 | m8 x8 | m16 x8 |
| $08:B8B0 | m8 x8 | m16 x8 |
| $08:B9C1 | m8 x8 | m16 x8 |
| $08:BD0D | m16 x16 | m8 x8 |
| $08:BD6E | m16 x16 | m8 x16 |
| $08:C045 | m8 x8 | m16 x8 |
| $08:C330 | m16 x16 | m8 x16 |
| $08:C89C | m16 x16 | m8 x16 |
| $08:C8E1 | m16 x16 | m8 x16 |
| $08:C99E | m16 x8 | m8 x8 |
| $08:CACC | m8 x16 | m8 x8 |
| $08:CCED | m8 x8 | m8 x16 |
| $08:D4C9 | m8 x8 | m16 x8 |
| $08:D82B | m16 x16 | m8 x16 |
| $08:D93B | m16 x16 | m8 x16 |
| $08:DC26 | m8 x8 | m16 x8 |
| $08:DDBE | m8 x8 | m16 x8 |
| $08:DDF2 | m16 x8 | m8 x8 |
| $08:DF69 | m8 x16 | m8 x8 |
| $08:E01D | m8 x8 | m16 x8 |
| $08:E368 | m16 x16 | m8 x16 |
| $08:E3C5 | m16 x8 | m8 x8 |
| $08:E3DE | m16 x8 | m8 x8 |
| $08:E447 | m8 x8 | m16 x8 |
| $08:E6DE | m8 x8 | m16 x8 |
| $08:E8A2 | m16 x16 | m8 x16 |
| $08:EA99 | m8 x8 | m16 x8 |
| $08:EAE8 | m16 x16 | m8 x8 |

## Unused hints

| Kind | Address |
| --- | --- |

## Waiting for callers

| Kind | Address |
| --- | --- |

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
| $00:A94D | $00:A950 | 3 |
| $00:A9AC | $00:A9AF | 3 |
| $00:AA18 | $00:AA1B | 3 |
| $00:AA84 | $00:AA87 | 3 |
| $00:AAF0 | $00:AAF3 | 3 |
| $00:AB44 | $00:AB47 | 3 |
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
| $01:A3D0 | $01:A3D3 | 3 |
| $01:A6B1 | $01:A6B4 | 4 |
| $01:A70C | $01:A70F | 5 |
| $01:A75D | $01:A760 | 5 |
| $01:A8F7 | $01:A8FA | 3 |
| $01:AB0F | $01:AB12 | 4 |
| $01:B518 | $01:B51B | 4 |
| $01:B701 | $01:B704 | 3 |
| $01:B798 | $01:B79B | 6 |
| $01:B890 | $01:B893 | 4 |
| $01:B93D | $01:B940 | 6 |
| $01:B9FE | $01:BA01 | 5 |
| $01:BAC1 | $01:BAC4 | 6 |
| $01:BC93 | $01:BC96 | 6 |
| $01:BE29 | $01:BE2C | 3 |
| $01:C17C | $01:C17F | 3 |
| $01:C435 | $01:C438 | 4 |
| $01:C5EF | $01:C5F2 | 5 |
| $01:C6A0 | $01:C6A3 | 6 |
| $01:C8C8 | $01:C8CB | 3 |
| $01:C940 | $01:C943 | 3 |
| $01:CB14 | $01:CB17 | 6 |
| $01:CCBB | $01:CCBE | 3 |
| $01:CD13 | $01:CD16 | 3 |
| $01:CDC6 | $01:CDC9 | 6 |
| $01:D17D | $01:D180 | 7 |
| $01:D4B7 | $01:D4BA | 4 |
| $01:DB6A | $01:DB6D | 3 |
| $01:DD4D | $01:DD50 | 4 |
| $01:DF16 | $01:DF19 | 4 |
| $01:E039 | $01:E03C | 3 |
| $01:E2AC | $01:E2AF | 4 |
| $01:E38D | $01:E390 | 3 |
| $01:E51F | $01:E522 | 4 |
| $01:E63A | $01:E63D | 3 |
| $01:E994 | $01:E997 | 3 |
| $01:E9ED | $01:E9F0 | 4 |
| $01:EAD8 | $01:EADB | 4 |
| $01:EFAE | $01:EFB1 | 3 |
| $01:F1F3 | $01:F1F6 | 3 |
| $01:F4E2 | $01:F4E5 | 3 |
| $01:F8B3 | $01:F8B6 | 3 |
| $01:F953 | $01:F956 | 2 |
| $02:80E7 | $02:80EA | 6 |
| $02:82AE | $02:82B1 | 4 |
| $02:83B2 | $02:83B5 | 5 |
| $02:868F | $02:8692 | 3 |
| $02:8726 | $02:8729 | 8 |
| $02:8857 | $02:885A | 3 |
| $02:8C55 | $02:8C58 | 5 |
| $02:8E7B | $02:8E7E | 7 |
| $02:9031 | $02:9034 | 3 |
| $02:95A6 | $02:95A9 | 6 |
| $02:9850 | $02:9853 | 6 |
| $02:9A51 | $02:9A54 | 2 |
| $02:A06F | $02:A072 | 3 |
| $02:A0E7 | $02:A0EA | 4 |
| $02:A42B | $02:A42E | 3 |
| $02:A622 | $02:A625 | 3 |
| $02:AB48 | $02:AB4B | 4 |
| $02:AC39 | $02:AC3C | 4 |
| $02:AD35 | $02:AD38 | 3 |
| $02:AE1A | $02:AE1D | 3 |
| $02:AE25 | $02:AE28 | 4 |
| $02:AFE7 | $02:AFEA | 2 |
| $02:BA9C | $02:BA9F | 4 |
| $02:BD6D | $02:BD70 | 3 |
| $02:BEB2 | $02:BEB5 | 3 |
| $02:BF28 | $02:BF2B | 4 |
| $02:BFD4 | $02:BFD7 | 3 |
| $02:C1E7 | $02:C1EA | 3 |
| $02:C395 | $02:C398 | 3 |
| $02:C736 | $02:C739 | 3 |
| $02:C83C | $02:C83F | 4 |
| $02:D295 | $02:D298 | 2 |
| $02:D44A | $02:D44D | 3 |
| $02:D522 | $02:D525 | 4 |
| $02:DB7F | $02:DB82 | 4 |
| $02:DF88 | $02:DF8B | 6 |
| $02:E3A1 | $02:E3A4 | 4 |
| $02:E4D7 | $02:E4DA | 4 |
| $02:E5D8 | $02:E5DB | 3 |
| $02:E729 | $02:E72C | 9 |
| $02:EAC6 | $02:EAC9 | 3 |
| $02:EBCA | $02:EBCD | 3 |
| $02:EC0E | $02:EC11 | 6 |
| $02:EDDB | $02:EDDE | 4 |
| $02:EE22 | $02:EE25 | 2 |
| $02:EE6B | $02:EE6E | 3 |
| $02:F194 | $02:F197 | 3 |
| $02:F35C | $02:F35F | 3 |
| $02:F3D2 | $02:F3D5 | 3 |
| $02:F47D | $02:F480 | 3 |
| $02:F4E9 | $02:F4EC | 3 |
| $02:F767 | $02:F76A | 3 |
| $02:F94B | $02:F94E | 3 |
| $02:FA73 | $02:FA76 | 3 |
| $03:884E | $03:8851 | 3 |
| $03:88C6 | $03:88C9 | 3 |
| $03:8A59 | $03:8A5C | 3 |
| $03:8B30 | $03:8B33 | 3 |
| $03:8CEA | $03:8CED | 3 |
| $03:8E53 | $03:8E56 | 3 |
| $03:8E9F | $03:8EA2 | 5 |
| $03:93A5 | $03:93A8 | 3 |
| $03:9809 | $03:980C | 5 |
| $03:995F | $03:9962 | 5 |
| $03:9B7F | $03:9B82 | 3 |
| $03:A1DD | $03:A1E0 | 5 |
| $03:A39C | $03:A39F | 5 |
| $03:A59D | $03:A5A0 | 5 |
| $03:A740 | $03:A743 | 3 |
| $03:A8BF | $03:A8C2 | 3 |
| $03:AB70 | $03:AB73 | 3 |
| $03:ADCE | $03:ADD1 | 3 |
| $03:AE41 | $03:AE44 | 2 |
| $03:AF9D | $03:AFA0 | 4 |
| $03:B146 | $03:B149 | 4 |
| $03:B3E6 | $03:B3E9 | 8 |
| $03:B5F7 | $03:B5FA | 3 |
| $03:B69F | $03:B6A2 | 3 |
| $03:B786 | $03:B789 | 3 |
| $03:B828 | $03:B82B | 7 |
| $03:BBD4 | $03:BBD7 | 4 |
| $03:C447 | $03:C44A | 4 |
| $03:C4B7 | $03:C4BA | 3 |
| $03:C5AD | $03:C5B0 | 3 |
| $03:C9E8 | $03:C9EB | 3 |
| $03:CBB4 | $03:CBB7 | 3 |
| $03:CF72 | $03:CF75 | 3 |
| $03:D1AF | $03:D1B2 | 3 |
| $03:D2F8 | $03:D2FB | 3 |
| $03:D3C7 | $03:D3CA | 3 |
| $03:D428 | $03:D42B | 6 |
| $03:D518 | $03:D51B | 3 |
| $03:D5A3 | $03:D5A6 | 3 |
| $03:D63D | $03:D640 | 5 |
| $03:DB9D | $03:DBA0 | 3 |
| $03:DC5B | $03:DC5E | 3 |
| $03:DE5E | $03:DE61 | 4 |
| $03:DF85 | $03:DF88 | 6 |
| $03:E7E3 | $03:E7E6 | 3 |
| $03:EA1A | $03:EA1D | 3 |
| $03:EB63 | $03:EB66 | 3 |
| $03:EC32 | $03:EC35 | 3 |
| $03:EC93 | $03:EC96 | 9 |
| $03:F000 | $03:F003 | 3 |
| $03:F054 | $03:F057 | 4 |
| $03:F09C | $03:F09F | 5 |
| $03:F362 | $03:F365 | 2 |
| $03:F3B0 | $03:F3B3 | 4 |
| $03:F49F | $03:F4A2 | 2 |
| $03:F5BA | $03:F5BD | 4 |
| $03:F7D6 | $03:F7D9 | 5 |
| $03:FC5A | $03:FC5D | 3 |
| $03:FD07 | $03:FD0A | 3 |
| $03:FDA4 | $03:FDA7 | 2 |
| $04:A399 | $04:A39C | 8 |
| $04:A679 | $04:A67C | 13 |
| $04:AE49 | $04:AE4C | 3 |
| $04:AE54 | $04:AE57 | 3 |
| $04:AFFF | $04:B002 | 3 |
| $04:B08B | $04:B08E | 8 |
| $04:B1F6 | $04:B1F9 | 3 |
| $04:B30D | $04:B310 | 6 |
| $04:B448 | $04:B44B | 3 |
| $07:8238 | $07:823B | 3 |
| $07:82D4 | $07:82D7 | 2 |
| $07:8401 | $07:8404 | 4 |
| $07:84DA | $07:84DD | 2 |
| $07:8645 | $07:8648 | 3 |
| $07:86F0 | $07:86F3 | 7 |
| $07:89C1 | $07:89C4 | 3 |
| $07:8A80 | $07:8A83 | 4 |
| $07:8CFE | $07:8D01 | 4 |
| $07:8DE8 | $07:8DEB | 3 |
| $07:8E5C | $07:8E5F | 5 |
| $07:8F48 | $07:8F4B | 5 |
| $07:9043 | $07:9046 | 5 |
| $07:90CB | $07:90CE | 4 |
| $07:91AD | $07:91B0 | 5 |
| $07:939E | $07:93A1 | 6 |
| $07:9477 | $07:947A | 3 |
| $07:9505 | $07:9508 | 3 |
| $07:95B6 | $07:95B9 | 4 |
| $07:A9E1 | $07:A9E4 | 3 |
| $07:AA58 | $07:AA5B | 3 |
| $07:AADD | $07:AAE0 | 3 |
| $07:ABA5 | $07:ABA8 | 3 |
| $07:ABFD | $07:AC00 | 10 |
| $07:AC16 | $07:AC19 | 3 |
| $07:AD7B | $07:AD7E | 4 |
| $07:AE64 | $07:AE67 | 3 |
| $07:BCC9 | $07:BCCC | 3 |
| $07:C07C | $07:C07F | 3 |
| $07:C105 | $07:C108 | 3 |
| $07:C173 | $07:C176 | 5 |
| $07:C389 | $07:C38C | 3 |
| $07:C40E | $07:C411 | 3 |
| $07:C464 | $07:C467 | 4 |
| $07:C4D3 | $07:C4D6 | 5 |
| $07:C760 | $07:C763 | 3 |
| $07:CA7D | $07:CA80 | 3 |
| $07:CC2C | $07:CC2F | 3 |
| $07:CCB4 | $07:CCB7 | 9 |
| $07:D014 | $07:D017 | 3 |
| $07:D0C1 | $07:D0C4 | 4 |
| $07:D85E | $07:D861 | 4 |
| $07:DA2C | $07:DA2F | 4 |
| $07:DB35 | $07:DB38 | 6 |
| $07:DC7E | $07:DC81 | 4 |
| $07:DD33 | $07:DD36 | 4 |
| $07:E03D | $07:E040 | 3 |
| $07:E2BB | $07:E2BE | 3 |
| $07:ED8F | $07:ED92 | 4 |
| $07:F45E | $07:F461 | 1 |
| $07:F4C0 | $07:F4C3 | 2 |
| $07:F799 | $07:F79C | 4 |
| $07:FB42 | $07:FB45 | 8 |
| $07:FD51 | $07:FD54 | 3 |
| $08:8540 | $08:8543 | 4 |
| $08:87CD | $08:87D0 | 6 |
| $08:8904 | $08:8907 | 4 |
| $08:895B | $08:895E | 10 |
| $08:8AE9 | $08:8AEC | 4 |
| $08:8B61 | $08:8B64 | 3 |
| $08:8BD1 | $08:8BD4 | 3 |
| $08:8C91 | $08:8C94 | 3 |
| $08:901F | $08:9022 | 3 |
| $08:90FD | $08:9100 | 3 |
| $08:91FD | $08:9200 | 3 |
| $08:93A6 | $08:93A9 | 3 |
| $08:93B1 | $08:93B4 | 3 |
| $08:97BC | $08:97BF | 3 |
| $08:9BE3 | $08:9BE6 | 4 |
| $08:9C5E | $08:9C61 | 7 |
| $08:9E3A | $08:9E3D | 4 |
| $08:9F26 | $08:9F29 | 7 |
| $08:A05B | $08:A05E | 5 |
| $08:A170 | $08:A173 | 5 |
| $08:A268 | $08:A26B | 5 |
| $08:A41B | $08:A41E | 7 |
| $08:A51E | $08:A521 | 3 |
| $08:A5AE | $08:A5B1 | 3 |
| $08:A628 | $08:A62B | 7 |
| $08:A6C7 | $08:A6CA | 3 |
| $08:A70A | $08:A70D | 3 |
| $08:A795 | $08:A798 | 3 |
| $08:A987 | $08:A98A | 3 |
| $08:A992 | $08:A995 | 6 |
| $08:AAC3 | $08:AAC6 | 3 |
| $08:AB79 | $08:AB7C | 4 |
| $08:ABE2 | $08:ABE5 | 6 |
| $08:AE0D | $08:AE10 | 3 |
| $08:AEAF | $08:AEB2 | 6 |
| $08:AF70 | $08:AF73 | 5 |
| $08:AFDF | $08:AFE2 | 7 |
| $08:B0AD | $08:B0B0 | 5 |
| $08:B218 | $08:B21B | 3 |
| $08:B2B6 | $08:B2B9 | 3 |
| $08:B39B | $08:B39E | 3 |
| $08:B454 | $08:B457 | 3 |
| $08:B49E | $08:B4A1 | 5 |
| $08:B68B | $08:B68E | 3 |
| $08:B763 | $08:B766 | 3 |
| $08:B7E4 | $08:B7E7 | 3 |
| $08:B86E | $08:B871 | 3 |
| $08:B959 | $08:B95C | 3 |
| $08:B9CE | $08:B9D1 | 5 |
| $08:BAA0 | $08:BAA3 | 8 |
| $08:BBBD | $08:BBC0 | 6 |
| $08:BDB6 | $08:BDB9 | 3 |
| $08:BF4A | $08:BF4D | 3 |
| $08:BF55 | $08:BF58 | 3 |
| $08:C059 | $08:C05C | 3 |
| $08:C133 | $08:C136 | 3 |
| $08:C1D0 | $08:C1D3 | 3 |
| $08:C21A | $08:C21D | 5 |
| $08:C291 | $08:C294 | 4 |
| $08:C3B4 | $08:C3B7 | 10 |
| $08:C3F9 | $08:C3FC | 4 |
| $08:C48D | $08:C490 | 4 |
| $08:C58E | $08:C591 | 7 |
| $08:C74F | $08:C752 | 3 |
| $08:C7E2 | $08:C7E5 | 3 |
| $08:C921 | $08:C924 | 3 |
| $08:C9B0 | $08:C9B3 | 3 |
| $08:CD39 | $08:CD3C | 9 |
| $08:CF53 | $08:CF56 | 8 |
| $08:D0BC | $08:D0BF | 3 |
| $08:D144 | $08:D147 | 2 |
| $08:D241 | $08:D244 | 3 |
| $08:D289 | $08:D28C | 3 |
| $08:D30A | $08:D30D | 3 |
| $08:D35B | $08:D35E | 3 |
| $08:D3D0 | $08:D3D3 | 4 |
| $08:D42D | $08:D430 | 7 |
| $08:D53A | $08:D53D | 7 |
| $08:D67B | $08:D67E | 7 |
| $08:D85B | $08:D85E | 3 |
| $08:DADC | $08:DADF | 4 |
| $08:E0FC | $08:E0FF | 7 |
| $08:E548 | $08:E54B | 6 |
| $08:E601 | $08:E604 | 7 |
| $08:E71F | $08:E722 | 4 |
| $08:E77D | $08:E780 | 4 |
| $08:EB4D | $08:EB50 | 3 |
| $08:EC3A | $08:EC3D | 3 |

## Immediate candidates

| At | Target | Kind | Score |
| --- | --- | --- | --- |
| $00:97BB | $00:FE00 | immediate | 64 |
| $00:97E4 | $00:FC00 | immediate | 64 |
| $00:9815 | $00:FC00 | immediate | 64 |
| $00:B675 | $00:FC1F | immediate | 64 |
| $04:823A | $04:FC1F | immediate | 64 |
| $04:903E | $04:FF00 | immediate | 64 |
| $04:91D0 | $04:FF00 | immediate | 64 |
| $04:9539 | $04:FA80 | immediate | 64 |
| $04:9566 | $04:FD40 | immediate | 64 |
| $04:956C | $04:FF00 | immediate | 64 |
| $04:96AC | $04:FA80 | immediate | 64 |
| $04:971E | $04:FEE0 | immediate | 64 |
| $04:97B8 | $04:FF00 | immediate | 64 |
| $04:988D | $04:FD40 | immediate | 64 |
| $04:9893 | $04:FF00 | immediate | 64 |
| $04:9C71 | $04:FF00 | immediate | 64 |
| $04:9C8B | $04:FF00 | immediate | 64 |
| $04:9CC7 | $04:FF00 | immediate | 64 |
| $04:9CD9 | $04:FF00 | immediate | 64 |
| $04:A589 | $04:FF00 | immediate | 64 |
| $04:A5BA | $04:FF00 | immediate | 64 |
| $04:A606 | $04:FF00 | immediate | 64 |
| $04:A62E | $04:FF00 | immediate | 64 |
| $04:B026 | $04:FE85 | immediate | 64 |
| $04:B0AE | $04:FF00 | immediate | 64 |
| $04:B106 | $04:FF00 | immediate | 64 |
| $04:B150 | $04:FF00 | immediate | 64 |
| $04:B2D1 | $04:FF00 | immediate | 64 |
| $07:B2EB | $07:FF00 | immediate | 64 |
| $07:BFA6 | $07:FF00 | immediate | 64 |
| $07:D8F1 | $07:FF00 | immediate | 64 |
| $07:D96F | $07:FF00 | immediate | 64 |
| $07:DA6A | $07:FF00 | immediate | 64 |
| $07:DC3A | $07:FF00 | immediate | 64 |
| $07:DCB6 | $07:FF00 | immediate | 64 |
| $08:8074 | $08:FC00 | immediate | 64 |
| $08:80BF | $08:FC00 | immediate | 64 |
| $08:80E8 | $08:FC00 | immediate | 64 |
| $08:8214 | $08:FF00 | immediate | 64 |
| $08:821E | $08:FD00 | immediate | 64 |
| $08:8481 | $08:FC00 | immediate | 64 |
| $08:89E8 | $08:FE00 | immediate | 64 |
| $08:8CA9 | $08:FF00 | immediate | 64 |
| $08:8F7E | $08:FE40 | immediate | 64 |
| $08:9115 | $08:FE40 | immediate | 64 |
| $08:926B | $08:FEAB | immediate | 64 |
| $08:9377 | $08:FE40 | immediate | 64 |
| $08:9426 | $08:FF00 | immediate | 64 |
| $08:94DB | $08:FEA0 | immediate | 64 |
| $08:98A7 | $08:FF00 | immediate | 64 |
| $08:9968 | $08:FB00 | immediate | 64 |
| $08:99FC | $08:FD00 | immediate | 64 |
| $08:9A3A | $08:FF00 | immediate | 64 |
| $08:A0B7 | $08:FC00 | immediate | 64 |
| $08:A21C | $08:FC00 | immediate | 64 |
| $08:A52D | $08:F800 | immediate | 64 |
| $08:A5C4 | $08:FC00 | immediate | 64 |
| $08:B84D | $08:FA00 | immediate | 64 |
| $08:B907 | $08:FE80 | immediate | 64 |
| $08:B972 | $08:FE67 | immediate | 64 |
| $08:B977 | $08:FECD | immediate | 64 |
| $08:B9F0 | $08:FF00 | immediate | 64 |
| $08:BA59 | $08:FA00 | immediate | 64 |
| $08:BAC3 | $08:FE80 | immediate | 64 |
| $08:BAE8 | $08:FEC0 | immediate | 64 |
| $08:BEEB | $08:FA00 | immediate | 64 |
| $08:C0BA | $08:FA00 | immediate | 64 |
| $08:C1EB | $08:FF00 | immediate | 64 |
| $08:C237 | $08:FE80 | immediate | 64 |
| $08:C4BD | $08:F000 | immediate | 64 |
| $08:C5CA | $08:F000 | immediate | 64 |
| $08:C767 | $08:FC00 | immediate | 64 |
| $08:C806 | $08:FA00 | immediate | 64 |
| $08:C9A0 | $08:FE80 | immediate | 64 |
| $08:D15D | $08:FC00 | immediate | 64 |
| $08:D170 | $08:F800 | immediate | 64 |
| $08:DA41 | $08:FF00 | immediate | 64 |
| $08:DEDB | $08:F000 | immediate | 64 |
| $08:DEEA | $08:F000 | immediate | 64 |
| $08:DFBC | $08:FC00 | immediate | 64 |
| $08:E85B | $08:FF00 | immediate | 64 |
| $08:E875 | $08:FF00 | immediate | 64 |
| $00:B76C | $00:FF00 | immediate | 41 |
| $00:CECD | $00:FF00 | immediate | 41 |
| $00:D792 | $00:FF00 | immediate | 41 |
| $00:D7BD | $00:FF00 | immediate | 41 |
| $00:E428 | $00:FF00 | immediate | 41 |
| $00:9461 | $00:FF10 | immediate | 37 |
| $04:805D | $04:8600 | immediate | 36 |
| $04:916A | $04:E800 | immediate | 34 |
| $00:97C5 | $00:FF40 | immediate | 25 |
| $04:A735 | $04:E400 | immediate | 14 |
| $04:A7D8 | $04:E400 | immediate | 14 |
| $00:8D00 | $00:FF80 | immediate | 9 |
| $00:8E0C | $00:FF80 | immediate | 9 |
| $04:915E | $04:EC00 | immediate | 9 |
| $04:B58A | $04:D0C0 | immediate | 7 |
| $04:B59B | $04:D0C0 | immediate | 7 |
| $01:C31A | $01:C5E3 | immediate | 4 |
| $04:A6E9 | $04:E200 | immediate | 4 |
| $07:A564 | $07:D0C6 | immediate | 3 |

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

## File layout

| Path | Bank | Start | End | Bytes |
| --- | --- | --- | --- | --- |
| engine/reset.asm | $00 | reset ($00:8000) | task_scheduler ($00:8099) | 153 |
| engine/task_scheduler.asm | $00 | task_scheduler ($00:8099) | nmi_handler ($00:8168) | 207 |
| engine/interrupts.asm | $00 | nmi_handler ($00:8168) | boot_task ($00:852C) | 964 |
| engine/boot.asm | $00 | boot_task ($00:852C) | apu_upload ($00:86C6) | 410 |
| engine/sound.asm | $00 | apu_upload ($00:86C6) | init_bg_registers ($00:88EC) | 550 |
| engine/screen.asm | $00 | init_bg_registers ($00:88EC) | text_print ($00:89E1) | 245 |
| engine/dma.asm | $00 | text_print ($00:89E1) | main_task_loop ($00:8C4E) | 621 |
| engine/game_modes.asm | $00 | main_task_loop ($00:8C4E) | final_stage_clear_scene ($00:A028) | 5082 |
| engine/scenes.asm | $00 | final_stage_clear_scene ($00:A028) | stage_gfx_load_task_start_long ($00:B071) | 4169 |
| engine/gfx_load.asm | $00 | stage_gfx_load_task_start_long ($00:B071) | stage_palettes_load_long ($00:B4DD) | 1132 |
| engine/palette.asm | $00 | stage_palettes_load_long ($00:B4DD) | bg1_draw_screen ($00:B56E) | 145 |
| engine/bg_draw.asm | $00 | bg1_draw_screen ($00:B56E) | stage_layout_load ($00:BAC1) | 1363 |
| engine/stage_layout.asm | $00 | stage_layout_load ($00:BAC1) | stage_select_frame ($00:BCBB) | 506 |
| engine/stage_select.asm | $00 | stage_select_frame ($00:BCBB) | pause_menu_state_reset ($00:C41B) | 1888 |
| engine/pause_menu.asm | $00 | pause_menu_state_reset ($00:C41B) | distance_long ($00:CE9A) | 2687 |
| engine/objects.asm | $00 | objects_update_all ($00:D1ED) | oam_build ($00:D56F) | 898 |
| engine/oam.asm | $00 | oam_build ($00:D56F) | object_ram_clear ($00:DB3F) | 1488 |
| engine/stage_objects.asm | $00 | object_ram_clear ($00:DB3F) | camera_update ($00:DDDB) | 668 |
| engine/camera.asm | $00 | camera_update ($00:DDDB) | demo_pad_update ($00:E2BC) | 1249 |
| engine/demo_input.asm | $00 | demo_pad_update ($00:E2BC) | player_pad_update ($00:E543) | 647 |
| engine/input.asm | $00 | player_pad_update ($00:E543) | checkpoint_place_cameras ($00:E5F7) | 180 |
| engine/checkpoint.asm | $00 | checkpoint_place_cameras ($00:E5F7) | text_box_task ($00:E6B1) | 186 |
| engine/text_box.asm | $00 | text_box_task ($00:E6B1) | option_mode_screen ($00:EA07) | 854 |
| engine/option_mode.asm | $00 | option_mode_screen ($00:EA07) | password_entry_screen ($00:EE85) | 1150 |
| engine/password.asm | $00 | password_entry_screen ($00:EE85) | $00:F320 | 1179 |
| engine/object_types.asm | $00 | $00:F320 | nmi_vector_stub ($00:FFA4) | 3204 |
| objects/visibility.asm | $02 | object_test_out_of_range ($02:806E) | object_apply_accel_down_left ($02:8174) | 262 |
| objects/movement.asm | $02 | object_apply_accel_down_left ($02:8174) | enemy_init_common ($02:827D) | 265 |
| objects/slots.asm | $02 | object_find_free_indexed ($02:82AC) | player_shot_boomerang_cutter ($02:83B0) | 260 |
| objects/animation.asm | $04 | object_anim_advance ($04:8EEA) | palette_cycle_update ($04:8F52) | 104 |
| objects/palette_and_sprites.asm | $04 | palette_cycle_update ($04:8F52) | object_probe_tile_long ($04:90A0) | 334 |
| objects/terrain.asm | $04 | object_probe_tile_long ($04:90A0) | object_mark_player_contact_always ($04:9A02) | 2402 |
| objects/walls_and_slopes.asm | $04 | object_mark_player_contact_always ($04:9A02) | enemy_contact_damage ($04:9B03) | 257 |
| objects/collision.asm | $04 | enemy_contact_damage ($04:9B03) | player_set_sub_state_16 ($04:9F19) | 1046 |
| objects/player_control.asm | $04 | player_set_sub_state_16 ($04:9F19) | object_angle_to_player ($04:A081) | 360 |
| objects/helpers_bank_04.asm | $04 | object_angle_to_player ($04:A081) | boss_defeat_step ($04:A677) | 1526 |
| objects/boss_defeat.asm | $04 | boss_defeat_step ($04:A677) | object_mark_player_contact ($04:AB56) | 1247 |
| objects/platform_and_arc.asm | $04 | object_mark_player_contact ($04:AB56) | enemy_thunder_slimer ($04:AE47) | 753 |
| enemies/thunder_slimer.asm | $04 | enemy_thunder_slimer ($04:AE47) | tile_patch_stage_offsets ($04:B8AC) | 2661 |
| menus/stage_select.asm | $01 | stage_select_cursor_update ($01:8000) | ram_write_list_apply_long ($01:80E3) | 227 |
| player/update.asm | $01 | player_update ($01:812E) | player_state_stand ($01:82EE) | 448 |
| player/states.asm | $01 | player_state_stand ($01:82EE) | player_fire_keep_frame ($01:93B2) | 4292 |
| weapons/fire.asm | $01 | player_fire_keep_frame ($01:93B2) | player_anim_step_keep_frame ($01:9540) | 398 |
| player/enter.asm | $01 | player_enter_stand ($01:95D6) | player_double_tap_dash ($01:971C) | 326 |
| player/dash.asm | $01 | player_double_tap_dash ($01:971C) | player_charge_update ($01:97D2) | 182 |
| weapons/charge.asm | $01 | player_charge_update ($01:97D2) | player_break_wall_block ($01:98FC) | 298 |
| weapons/switch.asm | $01 | player_weapon_switch ($01:99D3) | player_low_health_check ($01:9A70) | 157 |
| player/effects.asm | $01 | player_spawn_victory_effect ($01:9A93) | player_probe_slide_wall ($01:9CDD) | 586 |
| weapons/shots.asm | $01 | player_shot_buster ($01:A228) | enemy_shot_chain_ball ($01:A7A3) | 1403 |
| objects/ride_armor.asm | $03 | ride_armor_main ($03:8000) | player_shot_charge_2 ($03:898E) | 2446 |
| weapons/shots_bank_03.asm | $03 | player_shot_charge_2 ($03:898E) | enemy_shot_metall_bullet ($03:A605) | 7287 |
| enemies/enemy_shots.asm | $03 | enemy_shot_metall_bullet ($03:A605) | enemy_hoganmer ($03:AE81) | 2172 |
| enemies/hoganmer.asm | $03 | enemy_hoganmer ($03:AE81) | boss_armored_armadillo ($03:B144) | 707 |
| bosses/armored_armadillo.asm | $03 | boss_armored_armadillo ($03:B144) | enemy_falling_rock ($03:BBD2) | 2702 |
| enemies/falling_rock.asm | $03 | enemy_falling_rock ($03:BBD2) | enemy_mole_borer ($03:BF44) | 882 |
| enemies/mole_borer.asm | $03 | enemy_mole_borer ($03:BF44) | enemy_metall_c15 ($03:C387) | 1091 |
| enemies/metall_c15.asm | $03 | enemy_metall_c15 ($03:C387) | enemy_armor_soldier ($03:C5AB) | 548 |
| enemies/armor_soldier.asm | $03 | enemy_armor_soldier ($03:C5AB) | armor_face_player ($03:CB05) | 1370 |
| enemies/armor.asm | $03 | armor_face_player ($03:CB05) | enemy_dig_labour ($03:CE03) | 766 |
| enemies/dig_labour.asm | $03 | enemy_dig_labour ($03:CE03) | enemy_vile_armor_highway ($03:CF70) | 365 |
| enemies/vile_armor_highway.asm | $03 | enemy_vile_armor_highway ($03:CF70) | enemy_crag_man ($03:D85C) | 2284 |
| enemies/crag_man.asm | $03 | enemy_crag_man ($03:D85C) | enemy_metal_wing ($03:DB9B) | 831 |
| enemies/metal_wing.asm | $03 | enemy_metal_wing ($03:DB9B) | enemy_jamminger ($03:DD67) | 460 |
| enemies/jamminger.asm | $03 | enemy_jamminger ($03:DD67) | enemy_flamer ($03:DF7F) | 536 |
| enemies/flamer.asm | $03 | enemy_flamer ($03:DF7F) | enemy_factory_press ($03:E1BC) | 573 |
| enemies/factory_press.asm | $03 | enemy_factory_press ($03:E1BC) | enemy_tombot ($03:E404) | 584 |
| enemies/tombot.asm | $03 | enemy_tombot ($03:E404) | enemy_vile_armor_hideout ($03:E7E1) | 989 |
| enemies/vile_armor_hideout.asm | $03 | enemy_vile_armor_hideout ($03:E7E1) | item_falling_rock_spawner ($03:EF35) | 1876 |
| objects/items_bank_03.asm | $03 | item_falling_rock_spawner ($03:EF35) | effect_scrap_robo_piece ($03:F40F) | 1242 |
| objects/obj_1928_bank_03.asm | $03 | effect_scrap_robo_piece ($03:F40F) | trigger_stage_graphics_switch ($03:FD7B) | 2412 |
| objects/obj_1d08_bank_03.asm | $03 | trigger_stage_graphics_switch ($03:FD7B) | trigger_scrap_robo_spawner ($03:FEA0) | 293 |
| objects/password.asm | $07 | password_digits_update_all ($07:8000) | shot_effect_ice_spark ($07:8236) | 566 |
| objects/obj_0c98_bank_07.asm | $07 | shot_effect_ice_spark ($07:8236) | enemy_shot_chameleon_spike ($07:8328) | 242 |
| enemies/enemy_shots_bank_07.asm | $07 | enemy_shot_chameleon_spike ($07:8328) | boss_boomer_kuwanger ($07:8A7E) | 1878 |
| bosses/boomer_kuwanger.asm | $07 | boss_boomer_kuwanger ($07:8A7E) | boss_flame_mammoth ($07:91A7) | 1833 |
| bosses/flame_mammoth.asm | $07 | boss_flame_mammoth ($07:91A7) | enemy_turn_cannon_platform ($07:9794) | 1517 |
| enemies/turn_cannon_platform.asm | $07 | enemy_turn_cannon_platform ($07:9794) | enemy_turn_cannon ($07:9944) | 432 |
| enemies/turn_cannon.asm | $07 | enemy_turn_cannon ($07:9944) | enemy_scrap_robo ($07:9B70) | 556 |
| enemies/scrap_robo.asm | $07 | enemy_scrap_robo ($07:9B70) | object_face_player_bank_07 ($07:9ED4) | 868 |
| enemies/batton_bone.asm | $07 | enemy_batton_bone ($07:A07F) | object_test_near_point_long ($07:A3EC) | 877 |
| enemies/hotarion.asm | $07 | enemy_hotarion ($07:A45F) | enemy_ladder_yadder ($07:A9DF) | 1408 |
| enemies/ladder_yadder.asm | $07 | enemy_ladder_yadder ($07:A9DF) | enemy_dialogue_portrait ($07:ABA3) | 452 |
| enemies/dialogue_portrait.asm | $07 | enemy_dialogue_portrait ($07:ABA3) | enemy_tower_elevator ($07:ADD8) | 565 |
| enemies/tower_elevator.asm | $07 | enemy_tower_elevator ($07:ADD8) | enemy_tombot_hive ($07:AF5D) | 389 |
| enemies/tombot_hive.asm | $07 | enemy_tombot_hive ($07:AF5D) | enemy_slide_cannon ($07:B216) | 697 |
| enemies/slide_cannon.asm | $07 | enemy_slide_cannon ($07:B216) | enemy_spring_launcher ($07:B443) | 557 |
| enemies/spring_launcher.asm | $07 | enemy_spring_launcher ($07:B443) | enemy_breakable_window ($07:B542) | 255 |
| enemies/breakable_window.asm | $07 | enemy_breakable_window ($07:B542) | enemy_sensor_beam_emitter ($07:B808) | 710 |
| enemies/sensor_beam_emitter.asm | $07 | enemy_sensor_beam_emitter ($07:B808) | enemy_sensor_beam ($07:B91C) | 276 |
| enemies/sensor_beam.asm | $07 | enemy_sensor_beam ($07:B91C) | enemy_sensor_turret ($07:BA72) | 342 |
| enemies/sensor_turret.asm | $07 | enemy_sensor_turret ($07:BA72) | enemy_travelling_spark ($07:BBBE) | 332 |
| enemies/travelling_spark.asm | $07 | enemy_travelling_spark ($07:BBBE) | enemy_exploding_structure ($07:BC8B) | 205 |
| enemies/exploding_structure.asm | $07 | enemy_exploding_structure ($07:BC8B) | enemy_fire_plume ($07:BD70) | 229 |
| enemies/fire_plume.asm | $07 | enemy_fire_plume ($07:BD70) | enemy_storm_eagle_platform ($07:C07A) | 778 |
| enemies/storm_eagle_platform.asm | $07 | enemy_storm_eagle_platform ($07:C07A) | enemy_sky_claw ($07:C387) | 781 |
| enemies/sky_claw.asm | $07 | enemy_sky_claw ($07:C387) | enemy_explosion ($07:C70A) | 899 |
| enemies/explosion.asm | $07 | enemy_explosion ($07:C70A) | enemy_cruiziler_mine ($07:C75E) | 84 |
| enemies/cruiziler_mine.asm | $07 | enemy_cruiziler_mine ($07:C75E) | enemy_leaking_pipe ($07:C994) | 566 |
| enemies/leaking_pipe.asm | $07 | enemy_leaking_pipe ($07:C994) | enemy_upgrade_capsule ($07:CA7B) | 231 |
| enemies/upgrade_capsule.asm | $07 | enemy_upgrade_capsule ($07:CA7B) | enemy_armor_part ($07:D012) | 1431 |
| enemies/armor_part.asm | $07 | enemy_armor_part ($07:D012) | enemy_rolling_gabyoall ($07:D119) | 263 |
| enemies/rolling_gabyoall.asm | $07 | enemy_rolling_gabyoall ($07:D119) | enemy_deck_cannon ($07:D3AF) | 662 |
| enemies/deck_cannon.asm | $07 | enemy_deck_cannon ($07:D3AF) | enemy_ray_bit ($07:D607) | 600 |
| enemies/ray_bit.asm | $07 | enemy_ray_bit ($07:D607) | boss_storm_eagle ($07:D85C) | 597 |
| bosses/storm_eagle.asm | $07 | boss_storm_eagle ($07:D85C) | enemy_snow_shooter ($07:DE93) | 1591 |
| enemies/snow_shooter.asm | $07 | enemy_snow_shooter ($07:DE93) | enemy_snowball ($07:E037) | 420 |
| enemies/snowball.asm | $07 | enemy_snowball ($07:E037) | enemy_storm_eagle_egg ($07:E23A) | 515 |
| enemies/storm_eagle_egg.asm | $07 | enemy_storm_eagle_egg ($07:E23A) | enemy_storm_eagle_chick ($07:E2B9) | 127 |
| enemies/storm_eagle_chick.asm | $07 | enemy_storm_eagle_chick ($07:E2B9) | enemy_tombot_dome ($07:E354) | 155 |
| enemies/tombot_dome.asm | $07 | enemy_tombot_dome ($07:E354) | enemy_lift_cannon ($07:E547) | 499 |
| enemies/lift_cannon.asm | $07 | enemy_lift_cannon ($07:E547) | enemy_lift_cannon_platform ($07:E7D4) | 653 |
| enemies/lift_cannon_platform.asm | $07 | enemy_lift_cannon_platform ($07:E7D4) | enemy_lift_cannon_pillar ($07:EB09) | 821 |
| enemies/lift_cannon_pillar.asm | $07 | enemy_lift_cannon_pillar ($07:EB09) | enemy_mega_tortoise ($07:EBFE) | 245 |
| enemies/mega_tortoise.asm | $07 | enemy_mega_tortoise ($07:EBFE) | enemy_vile_room_cage ($07:ED8D) | 399 |
| enemies/vile_room_cage.asm | $07 | enemy_vile_room_cage ($07:ED8D) | item_drop_platform ($07:EE82) | 245 |
| objects/items_bank_07.asm | $07 | item_drop_platform ($07:EE82) | effect_light_window ($07:F110) | 654 |
| objects/obj_1928_bank_07.asm | $07 | effect_light_window ($07:F110) | trigger_boss_gate_blocks ($07:F797) | 1671 |
| objects/obj_1d08_bank_07.asm | $07 | trigger_boss_gate_blocks ($07:F797) | trigger_darkness ($07:FDC7) | 1584 |
| enemies/enemy_shots_bank_08.asm | $08 | enemy_shot_rangda_bangda ($08:8000) | boss_sting_chameleon ($08:853E) | 1342 |
| bosses/sting_chameleon.asm | $08 | boss_sting_chameleon ($08:853E) | enemy_rush_roader ($08:8F2A) | 2540 |
| enemies/rush_roader.asm | $08 | enemy_rush_roader ($08:8F2A) | enemy_death_rogumer ($08:93A4) | 1146 |
| enemies/death_rogumer.asm | $08 | enemy_death_rogumer ($08:93A4) | enemy_mine_cart ($08:97BA) | 1046 |
| enemies/mine_cart.asm | $08 | enemy_mine_cart ($08:97BA) | boss_spark_mandrill ($08:9BE1) | 1063 |
| bosses/spark_mandrill.asm | $08 | boss_spark_mandrill ($08:9BE1) | enemy_zero_rescue ($08:A382) | 1953 |
| enemies/zero_rescue.asm | $08 | enemy_zero_rescue ($08:A382) | enemy_dr_light_hologram ($08:A793) | 1041 |
| enemies/dr_light_hologram.asm | $08 | enemy_dr_light_hologram ($08:A793) | boss_rangda_bangda ($08:A985) | 498 |
| bosses/rangda_bangda.asm | $08 | boss_rangda_bangda ($08:A985) | table_7fd000_spread_from_middle ($08:AD92) | 1037 |
| enemies/rangda_bangda_eyes.asm | $08 | enemy_rangda_bangda_eyes ($08:AE0B) | enemy_rangda_bangda_nose ($08:B216) | 1035 |
| enemies/rangda_bangda_nose.asm | $08 | enemy_rangda_bangda_nose ($08:B216) | enemy_rangda_bangda_walls ($08:B452) | 572 |
| enemies/rangda_bangda_walls.asm | $08 | enemy_rangda_bangda_walls ($08:B452) | boss_d_rex ($08:B689) | 567 |
| bosses/d_rex.asm | $08 | boss_d_rex ($08:B689) | enemy_d_rex_lower_half ($08:BF48) | 2239 |
| enemies/d_rex_lower_half.asm | $08 | enemy_d_rex_lower_half ($08:BF48) | boss_sigma ($08:C3B2) | 1130 |
| bosses/sigma.asm | $08 | boss_sigma ($08:C3B2) | effect_wolf_sigma_part ($08:CF51) | 2975 |
| objects/effect_wolf_sigma_part.asm | $08 | effect_wolf_sigma_part ($08:CF51) | enemy_shot_sigma_charged ($08:D0BA) | 361 |
| enemies/enemy_shots_sigma.asm | $08 | enemy_shot_sigma_charged ($08:D0BA) | enemy_zero_hideout ($08:D1B8) | 254 |
| enemies/zero_hideout.asm | $08 | enemy_zero_hideout ($08:D1B8) | enemy_spawn_enemy_dialogue_portrait_long ($08:D83F) | 1671 |
| objects/effect_zero_scene_prop.asm | $08 | effect_zero_scene_prop ($08:D859) | enemy_creeper_spawner ($08:D8A9) | 80 |
| enemies/creeper_spawner.asm | $08 | enemy_creeper_spawner ($08:D8A9) | enemy_shaft_creeper ($08:D942) | 153 |
| enemies/shaft_creeper.asm | $08 | enemy_shaft_creeper ($08:D942) | enemy_vile ($08:DADA) | 408 |
| enemies/vile.asm | $08 | enemy_vile ($08:DADA) | effect_vile_hold_ring ($08:E36B) | 2193 |
| objects/effects_vile_hold_and_zero_scene.asm | $08 | effect_vile_hold_ring ($08:E36B) | enemy_wolf_sigma_hand ($08:E546) | 475 |
| enemies/wolf_sigma_hand.asm | $08 | enemy_wolf_sigma_hand ($08:E546) | enemy_shot_wolf_sigma_lightning ($08:E8A5) | 863 |
| enemies/enemy_shot_wolf_sigma_lightning.asm | $08 | enemy_shot_wolf_sigma_lightning ($08:E8A5) | effect_mandrill_ice_piece ($08:E940) | 155 |
| objects/obj_1928_bank_08.asm | $08 | effect_mandrill_ice_piece ($08:E940) | trigger_hideout_graphics ($08:EBC1) | 641 |
| objects/obj_1d08_bank_08.asm | $08 | trigger_hideout_graphics ($08:EBC1) | trigger_background_slide ($08:EBEE) | 45 |
| enemies/enemy_shots_bank_01.asm | $01 | enemy_shot_chain_ball ($01:A7A3) | boss_chill_penguin ($01:B516) | 3443 |
| enemies/flammingle.asm | $01 | enemy_flammingle ($01:C034) | enemy_planty ($01:C24B) | 535 |
| enemies/planty.asm | $01 | enemy_planty ($01:C24B) | boss_launch_octopus ($01:C433) | 488 |
| enemies/launch_octopus_torpedo.asm | $01 | enemy_launch_octopus_torpedo ($01:CB06) | enemy_rt_55j ($01:CC13) | 269 |
| enemies/rt_55j.asm | $01 | enemy_rt_55j ($01:CC13) | enemy_axe_max ($01:D033) | 1056 |
| enemies/axe_max.asm | $01 | enemy_axe_max ($01:D033) | enemy_sine_faller ($01:D2DF) | 684 |
| enemies/sine_faller.asm | $01 | enemy_sine_faller ($01:D2DF) | enemy_road_attacker ($01:D551) | 626 |
| enemies/road_attacker.asm | $01 | enemy_road_attacker ($01:D551) | enemy_road_attacker_car ($01:DCD0) | 1919 |
| enemies/road_attacker_car.asm | $01 | enemy_road_attacker_car ($01:DCD0) | item_weapon_energy ($01:DEB7) | 487 |
| objects/items_bank_01.asm | $01 | item_weapon_energy ($01:DEB7) | effect_planty_fragment ($01:EE2B) | 3956 |
| objects/obj_1928_bank_01.asm | $01 | effect_planty_fragment ($01:EE2B) | trigger_camera_region ($01:F6AB) | 2176 |
| objects/obj_1d08_bank_01.asm | $01 | trigger_camera_region ($01:F6AB) | trigger_checkpoint ($01:FF22) | 2167 |
| enemies/enemy_shots_bank_02.asm | $02 | enemy_shot_crusher_claw ($02:85A2) | enemy_flame_mammoth_trunk ($02:95A4) | 4098 |
| enemies/flame_mammoth_trunk.asm | $02 | enemy_flame_mammoth_trunk ($02:95A4) | enemy_crusher ($02:9689) | 229 |
| enemies/crusher.asm | $02 | enemy_crusher ($02:9689) | enemy_dodge_blaster ($02:99A6) | 797 |
| enemies/dodge_blaster.asm | $02 | enemy_dodge_blaster ($02:99A6) | enemy_shot_dodge_blaster ($02:9B82) | 476 |
| enemies/enemy_shot_dodge_blaster.asm | $02 | enemy_shot_dodge_blaster ($02:9B82) | enemy_spiky ($02:9BD2) | 80 |
| enemies/spiky.asm | $02 | enemy_spiky ($02:9BD2) | enemy_bomb_been ($02:9F52) | 896 |
| enemies/bomb_been.asm | $02 | enemy_bomb_been ($02:9F52) | enemy_death_rogumer_arm ($02:A0E5) | 403 |
| enemies/death_rogumer_arm.asm | $02 | enemy_death_rogumer_arm ($02:A0E5) | enemy_sea_attacker ($02:A190) | 171 |
| enemies/sea_attacker.asm | $02 | enemy_sea_attacker ($02:A190) | enemy_gulpfer ($02:A341) | 433 |
| enemies/gulpfer.asm | $02 | enemy_gulpfer ($02:A341) | enemy_mad_pecker ($02:A7DB) | 1178 |
| enemies/mad_pecker.asm | $02 | enemy_mad_pecker ($02:A7DB) | enemy_creeper ($02:A990) | 437 |
| enemies/creeper.asm | $02 | enemy_creeper ($02:A990) | enemy_amenhopper ($02:AAD7) | 327 |
| enemies/amenhopper.asm | $02 | enemy_amenhopper ($02:AAD7) | enemy_anglerge ($02:AE18) | 833 |
| enemies/anglerge.asm | $02 | enemy_anglerge ($02:AE18) | enemy_bee_blader ($02:B896) | 2686 |
| enemies/bee_blader.asm | $02 | enemy_bee_blader ($02:B896) | enemy_utuboros ($02:BD6B) | 1237 |
| enemies/utuboros.asm | $02 | enemy_utuboros ($02:BD6B) | enemy_utuboros_body ($02:C393) | 1576 |
| enemies/utuboros_body.asm | $02 | enemy_utuboros_body ($02:C393) | enemy_utuboros_tail ($02:C734) | 929 |
| enemies/utuboros_tail.asm | $02 | enemy_utuboros_tail ($02:C734) | enemy_velguarder ($02:C83A) | 262 |
| enemies/velguarder.asm | $02 | enemy_velguarder ($02:C83A) | enemy_ball_de_voux ($02:D1E5) | 2475 |
| enemies/ball_de_voux.asm | $02 | enemy_ball_de_voux ($02:D1E5) | enemy_cruiziler ($02:D520) | 827 |
| enemies/cruiziler.asm | $02 | enemy_cruiziler ($02:D520) | enemy_gun_volt ($02:D9EF) | 1231 |
| enemies/gun_volt.asm | $02 | enemy_gun_volt ($02:D9EF) | boss_bospider ($02:DB7D) | 398 |
| objects/effect_bospider_door.asm | $02 | effect_bospider_door ($02:E292) | item_health_energy ($02:E342) | 176 |
| objects/items_bank_02.asm | $02 | item_health_energy ($02:E342) | effect_dust ($02:EDA5) | 2659 |
| objects/obj_1928_bank_02.asm | $02 | effect_dust ($02:EDA5) | trigger_death_rogumer_start ($02:FB36) | 3473 |
| objects/obj_1d08_bank_02.asm | $02 | trigger_death_rogumer_start ($02:FB36) | trigger_palette_steps ($02:FF63) | 1069 |
