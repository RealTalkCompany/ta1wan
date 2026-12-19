# The recordings in h1

BARD, TWANG and PLUNK are built on recordings of real instruments. Every one of them is CC0: the people
who made them gave them to the public domain, so they can be used in anything, sold or not, with no
credit owed. They are credited here all the same.

This file is written by `tools/samples/build.py` from `tools/samples/sources.py`, with
`core/smp_data.c`. To change a recording, change the sources and run it again. (PLUNK's hits are
at the end, and `tools/samples/drums.py` cuts those.)

In the firmware BARD's and TWANG's come to 117,944 bytes: 48 cuts, 8-bit mu-law at 22.05 kHz.

## Libraries

| Library | By | Licence |
|---|---|---|
| [REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1)](https://github.com/sgossner/VCSL) | REAL TALK COMPANY, from Versilian Community Sample Library recordings | raw material CC0 1.0; see 取樣素材/恆春/來源紀錄.md |
| [REAL TALK COMPANY: Yilan opera band (our own; raw material VCSL, shaped in Ableton Live, project FM1_宜蘭後場_v1)](https://github.com/sgossner/VCSL) | REAL TALK COMPANY, from Versilian Community Sample Library recordings | raw material CC0 1.0; see 取樣素材/宜蘭/來源紀錄.md |

## What is cut from what

A plucked bank keeps only the first tenth of a second of each note, with the string taken back out
of it: the pluck and the instrument's body. The firmware's own string model plays it back, tuned
to the recording's decay. A held bank keeps a note's start and a short stretch that repeats.

### 恆春 MOON: the moon lute, plain

`SMP_HC_MOON`, plucked, 11,025 bytes.

| Note | Recording | Library |
|---|---|---|
| 52.1 | [hc01_moonlute_E3.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/%E5%85%B6%E4%BB%96%E9%9F%B3%E9%AB%98/hc01_moonlute_E3.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |
| 57.1 | [hc01_moonlute_A3.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/hc01_moonlute_A3.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |
| 64.0 | [hc01_moonlute_E4.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/%E5%85%B6%E4%BB%96%E9%9F%B3%E9%AB%98/hc01_moonlute_E4.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |
| 69.0 | [hc01_moonlute_A4.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/%E5%85%B6%E4%BB%96%E9%9F%B3%E9%AB%98/hc01_moonlute_A4.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |
| 76.0 | [hc01_moonlute_E5.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/%E5%85%B6%E4%BB%96%E9%9F%B3%E9%AB%98/hc01_moonlute_E5.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |

### 恆春 SOFT: the moon lute, played softly

`SMP_HC_SOFT`, plucked, 11,025 bytes.

| Note | Recording | Library |
|---|---|---|
| 57.0 | [hc02_moonlute_soft_A3.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/hc02_moonlute_soft_A3.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |
| 62.0 | [hc02_moonlute_soft_D4.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/%E5%85%B6%E4%BB%96%E9%9F%B3%E9%AB%98/hc02_moonlute_soft_D4.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |
| 64.0 | [hc02_moonlute_soft_E3.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/%E5%85%B6%E4%BB%96%E9%9F%B3%E9%AB%98/hc02_moonlute_soft_E3.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |
| 69.0 | [hc02_moonlute_soft_A4.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/%E5%85%B6%E4%BB%96%E9%9F%B3%E9%AB%98/hc02_moonlute_soft_A4.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |
| 74.0 | [hc02_moonlute_soft_D5.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/%E5%85%B6%E4%BB%96%E9%9F%B3%E9%AB%98/hc02_moonlute_soft_D5.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |

### 恆春 DOUBLE: two strings plucked at once

`SMP_HC_DOUBLE`, plucked, 11,025 bytes.

| Note | Recording | Library |
|---|---|---|
| 50.1 | [hc03_double_D3.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/%E5%85%B6%E4%BB%96%E9%9F%B3%E9%AB%98/hc03_double_D3.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |
| 57.1 | [hc03_double_A3.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/hc03_double_A3.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |
| 62.1 | [hc03_double_D4.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/%E5%85%B6%E4%BB%96%E9%9F%B3%E9%AB%98/hc03_double_D4.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |
| 69.1 | [hc03_double_A4.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/%E5%85%B6%E4%BB%96%E9%9F%B3%E9%AB%98/hc03_double_A4.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |
| 74.0 | [hc03_double_D5.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/%E5%85%B6%E4%BB%96%E9%9F%B3%E9%AB%98/hc03_double_D5.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |

### 恆春 BUZZ: a string that buzzes

`SMP_HC_BUZZ`, plucked, 12,125 bytes.

| Note | Recording | Library |
|---|---|---|
| 52.1 | [hc04_buzz_E3.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/%E5%85%B6%E4%BB%96%E9%9F%B3%E9%AB%98/hc04_buzz_E3.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |
| 57.1 | [hc04_buzz_A3.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/hc04_buzz_A3.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |
| 64.0 | [hc04_buzz_E4.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/%E5%85%B6%E4%BB%96%E9%9F%B3%E9%AB%98/hc04_buzz_E4.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |
| 69.1 | [hc04_buzz_A4.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/%E5%85%B6%E4%BB%96%E9%9F%B3%E9%AB%98/hc04_buzz_A4.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |
| 76.0 | [hc04_buzz_E5.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/%E5%85%B6%E4%BB%96%E9%9F%B3%E9%AB%98/hc04_buzz_E5.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |

### 恆春 BRIGHT: high and hard

`SMP_HC_BRIGHT`, plucked, 7,936 bytes.

| Note | Recording | Library |
|---|---|---|
| 69.1 | [hc05_bright_A4.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/hc05_bright_A4.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |
| 74.0 | [hc05_bright_D5.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/%E5%85%B6%E4%BB%96%E9%9F%B3%E9%AB%98/hc05_bright_D5.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |
| 76.0 | [hc05_bright_E5.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/%E5%85%B6%E4%BB%96%E9%9F%B3%E9%AB%98/hc05_bright_E5.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |
| 81.0 | [hc05_bright_A5.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/%E5%85%B6%E4%BB%96%E9%9F%B3%E9%AB%98/hc05_bright_A5.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |

### 恆春 ZHENG: a zither

`SMP_HC_ZHENG`, plucked, 11,025 bytes.

| Note | Recording | Library |
|---|---|---|
| 52.1 | [hc06_zheng_E3.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/%E5%85%B6%E4%BB%96%E9%9F%B3%E9%AB%98/hc06_zheng_E3.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |
| 57.1 | [hc06_zheng_A3.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/hc06_zheng_A3.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |
| 64.1 | [hc06_zheng_E4.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/%E5%85%B6%E4%BB%96%E9%9F%B3%E9%AB%98/hc06_zheng_E4.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |
| 69.0 | [hc06_zheng_A4.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/%E5%85%B6%E4%BB%96%E9%9F%B3%E9%AB%98/hc06_zheng_A4.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |
| 76.1 | [hc06_zheng_E5.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/%E5%85%B6%E4%BB%96%E9%9F%B3%E9%AB%98/hc06_zheng_E5.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |

### 恆春 BASS: the low strings

`SMP_HC_BASS`, plucked, 13,230 bytes.

| Note | Recording | Library |
|---|---|---|
| 33.1 | [hc07_bass_A1.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/%E5%85%B6%E4%BB%96%E9%9F%B3%E9%AB%98/hc07_bass_A1.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |
| 40.1 | [hc07_bass_E2.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/%E5%85%B6%E4%BB%96%E9%9F%B3%E9%AB%98/hc07_bass_E2.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |
| 45.1 | [hc07_bass_A2.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/hc07_bass_A2.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |
| 52.1 | [hc07_bass_E3.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/%E5%85%B6%E4%BB%96%E9%9F%B3%E9%AB%98/hc07_bass_E3.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |
| 57.0 | [hc07_bass_A3.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/%E5%85%B6%E4%BB%96%E9%9F%B3%E9%AB%98/hc07_bass_A3.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |

### 恆春 SONG: the moon lute for Su-siong-khi

`SMP_HC_SONG`, plucked, 13,230 bytes.

| Note | Recording | Library |
|---|---|---|
| 50.1 | [hc08_sixiangqi_D3.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/%E5%85%B6%E4%BB%96%E9%9F%B3%E9%AB%98/hc08_sixiangqi_D3.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |
| 52.1 | [hc08_sixiangqi_E3.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/%E5%85%B6%E4%BB%96%E9%9F%B3%E9%AB%98/hc08_sixiangqi_E3.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |
| 57.1 | [hc08_sixiangqi_A3.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/hc08_sixiangqi_A3.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |
| 62.1 | [hc08_sixiangqi_D4.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/%E5%85%B6%E4%BB%96%E9%9F%B3%E9%AB%98/hc08_sixiangqi_D4.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |
| 64.0 | [hc08_sixiangqi_E4.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/%E5%85%B6%E4%BB%96%E9%9F%B3%E9%AB%98/hc08_sixiangqi_E4.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |
| 69.0 | [hc08_sixiangqi_A4.wav](/home/user/tw_samples/%E6%81%86%E6%98%A5/%E5%85%B6%E4%BB%96%E9%9F%B3%E9%AB%98/hc08_sixiangqi_A4.wav) | REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1) |

### 宜蘭 YUEQIN: the opera band's moon lute

`SMP_YL_YUEQIN`, plucked, 2,205 bytes.

| Note | Recording | Library |
|---|---|---|
| 57.1 | [yl01_yueqin_shot_A3.wav](/home/user/tw_samples/%E5%AE%9C%E8%98%AD/yl01_yueqin_shot_A3.wav) | REAL TALK COMPANY: Yilan opera band (our own; raw material VCSL, shaped in Ableton Live, project FM1_宜蘭後場_v1) |

### 宜蘭 YANGQIN: the hammered dulcimer

`SMP_YL_YANGQIN`, plucked, 2,205 bytes.

| Note | Recording | Library |
|---|---|---|
| 69.0 | [yl02_yangqin_shot_A4.wav](/home/user/tw_samples/%E5%AE%9C%E8%98%AD/yl02_yangqin_shot_A4.wav) | REAL TALK COMPANY: Yilan opera band (our own; raw material VCSL, shaped in Ableton Live, project FM1_宜蘭後場_v1) |

### 宜蘭 SANXIAN: the three-string lute

`SMP_YL_SANXIAN`, plucked, 2,425 bytes.

| Note | Recording | Library |
|---|---|---|
| 50.1 | [yl08_sanxian_shot_D3.wav](/home/user/tw_samples/%E5%AE%9C%E8%98%AD/yl08_sanxian_shot_D3.wav) | REAL TALK COMPANY: Yilan opera band (our own; raw material VCSL, shaped in Ableton Live, project FM1_宜蘭後場_v1) |

### 宜蘭 DAGUANG: the big low fiddle

`SMP_YL_DAGUANG`, held, 4,631 bytes.

| Note | Recording | Library |
|---|---|---|
| 57.0 | [yl04_daguangxian_loop_A3.wav](/home/user/tw_samples/%E5%AE%9C%E8%98%AD/yl04_daguangxian_loop_A3.wav) | REAL TALK COMPANY: Yilan opera band (our own; raw material VCSL, shaped in Ableton Live, project FM1_宜蘭後場_v1) |

### 宜蘭 KEXIAN: the coconut fiddle

`SMP_YL_KEXIAN`, held, 4,623 bytes.

| Note | Recording | Library |
|---|---|---|
| 69.0 | [yl03_kexian_loop_A4.wav](/home/user/tw_samples/%E5%AE%9C%E8%98%AD/yl03_kexian_loop_A4.wav) | REAL TALK COMPANY: Yilan opera band (our own; raw material VCSL, shaped in Ableton Live, project FM1_宜蘭後場_v1) |

### 宜蘭 SUONA: the shawm

`SMP_YL_SUONA`, held, 3,956 bytes.

| Note | Recording | Library |
|---|---|---|
| 69.0 | [yl06_suona_loop_A4.wav](/home/user/tw_samples/%E5%AE%9C%E8%98%AD/yl06_suona_loop_A4.wav) | REAL TALK COMPANY: Yilan opera band (our own; raw material VCSL, shaped in Ableton Live, project FM1_宜蘭後場_v1) |

### 宜蘭 DIZI: the side-blown flute

`SMP_YL_DIZI`, held, 3,210 bytes.

| Note | Recording | Library |
|---|---|---|
| 74.0 | [yl05_dizi_loop_D5.wav](/home/user/tw_samples/%E5%AE%9C%E8%98%AD/yl05_dizi_loop_D5.wav) | REAL TALK COMPANY: Yilan opera band (our own; raw material VCSL, shaped in Ableton Live, project FM1_宜蘭後場_v1) |

### 宜蘭 XIAO: the end-blown flute

`SMP_YL_XIAO`, held, 3,950 bytes.

| Note | Recording | Library |
|---|---|---|
| 62.0 | [yl07_dongxiao_loop_D4.wav](/home/user/tw_samples/%E5%AE%9C%E8%98%AD/yl07_dongxiao_loop_D4.wav) | REAL TALK COMPANY: Yilan opera band (our own; raw material VCSL, shaped in Ableton Live, project FM1_宜蘭後場_v1) |

## PLUNK's hits

PLUNK's kits are picked from one pool of recorded hits, each of them a single stroke from the Versilian
Community Sample Library (CC0 1.0, credited above). `tools/samples/drums.py` cuts them from
`sources.DRUMS` into `core/plunk_data.c`: 113 hits, about 169,510 bytes, 4-bit ADPCM at the rate
each one's top allows. A ringing hit keeps its start and a short stretch that repeats.

| Hit | What it is | Kept | Recording |
|---|---|---|---|
| `VZ_COWBELL` | a cowbell | 16 kHz, 90 ms | [Cowbell2_Normal_v3_rr1_Mid.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Struck%20Idiophones/Cowbells/Cowbell2_Normal_v3_rr1_Mid.wav) |
| `VZ_TIMP` | a kettledrum | 11.025 kHz, 176 ms | [Timpani3_Hit_v3_rr2_Sum.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Membranophones/Struck%20Membranophones/Timpani%201/Hit/Timpani3_Hit_v3_rr2_Sum.wav) |
| `VZ_CYMBAL` | a suspended cymbal | 16 kHz, 230 ms | [susCymb1_hit_fff1.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Struck%20Idiophones/Suspended%20Cymbal%201/susCymb1_hit_fff1.wav) |
| `VZ_MZDRUM` | temple kit: the big drum | 8 kHz, 260 ms | [mazu_01_bigdrum.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K01_base/mazu_01_bigdrum.wav) |
| `VZ_MZBAN` | temple kit: the clapper | 22.05 kHz, 60 ms | [mazu_02_ban.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K01_base/mazu_02_ban.wav) |
| `VZ_MZPOP1` | temple kit: firecrackers | 16 kHz, 220 ms | [mazu_03_pop1.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K01_base/mazu_03_pop1.wav) |
| `VZ_MZPOP2` | temple kit: more firecrackers | 16 kHz, 220 ms | [mazu_04_pop2.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K01_base/mazu_04_pop2.wav) |
| `VZ_MZTONGL` | temple kit: tong drum, low | 8 kHz, 220 ms | [mazu_05_tong_low.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K01_base/mazu_05_tong_low.wav) |
| `VZ_MZTONGM` | temple kit: tong drum, middle | 8 kHz, 200 ms | [mazu_06_tong_mid.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K01_base/mazu_06_tong_mid.wav) |
| `VZ_MZCYMM` | temple kit: small cymbals, choked | 22.05 kHz, 120 ms | [mazu_07_cym_mute.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K01_base/mazu_07_cym_mute.wav) |
| `VZ_MZTONGH` | temple kit: tong drum, high | 11.025 kHz, 180 ms | [mazu_08_tong_high.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K01_base/mazu_08_tong_high.wav) |
| `VZ_MZBELL` | temple kit: bells | 22.05 kHz, 160 ms | [mazu_09_bell.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K01_base/mazu_09_bell.wav) |
| `VZ_MZGONGS` | temple kit: the small gong | 16 kHz, 290 ms | [mazu_10_gong_small.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K01_base/mazu_10_gong_small.wav) |
| `VZ_MZCYMO` | temple kit: cymbals, open | 22.05 kHz, 230 ms | [mazu_11_cym_open.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K01_base/mazu_11_cym_open.wav) |
| `VZ_MZGONGB` | temple kit: the great gong | 11.025 kHz, 350 ms | [mazu_12_gong_big.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K01_base/mazu_12_gong_big.wav) |
| `VZ_BBKICK` | OLD DIGGA BOOM BAP: kick | 11.025 kHz, 260 ms | [d_boombap_kick.flac](/home/user/old-digga/assets/genlib/d_boombap_kick.flac) |
| `VZ_BBRIM` | OLD DIGGA BOOM BAP: rim | 22.05 kHz, 60 ms | [d_boombap_rim.flac](/home/user/old-digga/assets/genlib/d_boombap_rim.flac) |
| `VZ_BBSNARE` | OLD DIGGA BOOM BAP: snare | 22.05 kHz, 170 ms | [d_boombap_snare.flac](/home/user/old-digga/assets/genlib/d_boombap_snare.flac) |
| `VZ_BBCLAP` | OLD DIGGA BOOM BAP: clap | 16 kHz, 150 ms | [d_boombap_clap.flac](/home/user/old-digga/assets/genlib/d_boombap_clap.flac) |
| `VZ_BBHAT` | OLD DIGGA BOOM BAP: closed hat | 22.05 kHz, 70 ms | [d_boombap_chat.flac](/home/user/old-digga/assets/genlib/d_boombap_chat.flac) |
| `VZ_BBSHK` | OLD DIGGA BOOM BAP: shaker | 22.05 kHz, 100 ms | [d_boombap_shk.flac](/home/user/old-digga/assets/genlib/d_boombap_shk.flac) |
| `VZ_BBOHAT` | OLD DIGGA BOOM BAP: open hat | 22.05 kHz, 240 ms | [d_boombap_ohat.flac](/home/user/old-digga/assets/genlib/d_boombap_ohat.flac) |
| `VZ_DUKICK` | OLD DIGGA DUSTY: kick | 11.025 kHz, 260 ms | [d_dusty_kick.flac](/home/user/old-digga/assets/genlib/d_dusty_kick.flac) |
| `VZ_DURIM` | OLD DIGGA DUSTY: rim | 22.05 kHz, 60 ms | [d_dusty_rim.flac](/home/user/old-digga/assets/genlib/d_dusty_rim.flac) |
| `VZ_DUSNARE` | OLD DIGGA DUSTY: snare | 22.05 kHz, 170 ms | [d_dusty_snare.flac](/home/user/old-digga/assets/genlib/d_dusty_snare.flac) |
| `VZ_DUCLAP` | OLD DIGGA DUSTY: clap | 16 kHz, 150 ms | [d_dusty_clap.flac](/home/user/old-digga/assets/genlib/d_dusty_clap.flac) |
| `VZ_DUHAT` | OLD DIGGA DUSTY: closed hat | 22.05 kHz, 70 ms | [d_dusty_chat.flac](/home/user/old-digga/assets/genlib/d_dusty_chat.flac) |
| `VZ_DUSHK` | OLD DIGGA DUSTY: shaker | 22.05 kHz, 100 ms | [d_dusty_shk.flac](/home/user/old-digga/assets/genlib/d_dusty_shk.flac) |
| `VZ_DUOHAT` | OLD DIGGA DUSTY: open hat | 22.05 kHz, 240 ms | [d_dusty_ohat.flac](/home/user/old-digga/assets/genlib/d_dusty_ohat.flac) |
| `VZ_MFAR01` | temple kit far: bigdrum | 8 kHz, 260 ms | [mazu_K02_far_01_bigdrum.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K02_far/mazu_K02_far_01_bigdrum.wav) |
| `VZ_MFAR02` | temple kit far: ban | 22.05 kHz, 60 ms | [mazu_K02_far_02_ban.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K02_far/mazu_K02_far_02_ban.wav) |
| `VZ_MFAR03` | temple kit far: pop1 | 16 kHz, 220 ms | [mazu_K02_far_03_pop1.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K02_far/mazu_K02_far_03_pop1.wav) |
| `VZ_MFAR04` | temple kit far: pop2 | 16 kHz, 220 ms | [mazu_K02_far_04_pop2.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K02_far/mazu_K02_far_04_pop2.wav) |
| `VZ_MFAR05` | temple kit far: tong low | 8 kHz, 220 ms | [mazu_K02_far_05_tong_low.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K02_far/mazu_K02_far_05_tong_low.wav) |
| `VZ_MFAR06` | temple kit far: tong mid | 8 kHz, 200 ms | [mazu_K02_far_06_tong_mid.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K02_far/mazu_K02_far_06_tong_mid.wav) |
| `VZ_MFAR07` | temple kit far: cym mute | 22.05 kHz, 120 ms | [mazu_K02_far_07_cym_mute.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K02_far/mazu_K02_far_07_cym_mute.wav) |
| `VZ_MFAR08` | temple kit far: tong high | 11.025 kHz, 180 ms | [mazu_K02_far_08_tong_high.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K02_far/mazu_K02_far_08_tong_high.wav) |
| `VZ_MFAR09` | temple kit far: bell | 22.05 kHz, 160 ms | [mazu_K02_far_09_bell.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K02_far/mazu_K02_far_09_bell.wav) |
| `VZ_MFAR10` | temple kit far: gong small | 16 kHz, 290 ms | [mazu_K02_far_10_gong_small.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K02_far/mazu_K02_far_10_gong_small.wav) |
| `VZ_MFAR11` | temple kit far: cym open | 22.05 kHz, 230 ms | [mazu_K02_far_11_cym_open.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K02_far/mazu_K02_far_11_cym_open.wav) |
| `VZ_MFAR12` | temple kit far: gong big | 11.025 kHz, 350 ms | [mazu_K02_far_12_gong_big.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K02_far/mazu_K02_far_12_gong_big.wav) |
| `VZ_MDRY01` | temple kit dry: bigdrum | 8 kHz, 260 ms | [mazu_K03_dry_01_bigdrum.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K03_dry/mazu_K03_dry_01_bigdrum.wav) |
| `VZ_MDRY02` | temple kit dry: ban | 22.05 kHz, 60 ms | [mazu_K03_dry_02_ban.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K03_dry/mazu_K03_dry_02_ban.wav) |
| `VZ_MDRY03` | temple kit dry: pop1 | 16 kHz, 220 ms | [mazu_K03_dry_03_pop1.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K03_dry/mazu_K03_dry_03_pop1.wav) |
| `VZ_MDRY04` | temple kit dry: pop2 | 16 kHz, 220 ms | [mazu_K03_dry_04_pop2.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K03_dry/mazu_K03_dry_04_pop2.wav) |
| `VZ_MDRY05` | temple kit dry: tong low | 8 kHz, 220 ms | [mazu_K03_dry_05_tong_low.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K03_dry/mazu_K03_dry_05_tong_low.wav) |
| `VZ_MDRY06` | temple kit dry: tong mid | 8 kHz, 200 ms | [mazu_K03_dry_06_tong_mid.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K03_dry/mazu_K03_dry_06_tong_mid.wav) |
| `VZ_MDRY07` | temple kit dry: cym mute | 22.05 kHz, 120 ms | [mazu_K03_dry_07_cym_mute.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K03_dry/mazu_K03_dry_07_cym_mute.wav) |
| `VZ_MDRY08` | temple kit dry: tong high | 11.025 kHz, 180 ms | [mazu_K03_dry_08_tong_high.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K03_dry/mazu_K03_dry_08_tong_high.wav) |
| `VZ_MDRY09` | temple kit dry: bell | 22.05 kHz, 160 ms | [mazu_K03_dry_09_bell.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K03_dry/mazu_K03_dry_09_bell.wav) |
| `VZ_MDRY10` | temple kit dry: gong small | 16 kHz, 290 ms | [mazu_K03_dry_10_gong_small.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K03_dry/mazu_K03_dry_10_gong_small.wav) |
| `VZ_MDRY11` | temple kit dry: cym open | 22.05 kHz, 230 ms | [mazu_K03_dry_11_cym_open.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K03_dry/mazu_K03_dry_11_cym_open.wav) |
| `VZ_MDRY12` | temple kit dry: gong big | 11.025 kHz, 350 ms | [mazu_K03_dry_12_gong_big.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K03_dry/mazu_K03_dry_12_gong_big.wav) |
| `VZ_MBIG01` | temple kit big: bigdrum | 8 kHz, 260 ms | [mazu_K04_bigdrum_01_bigdrum.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K04_bigdrum/mazu_K04_bigdrum_01_bigdrum.wav) |
| `VZ_MBIG02` | temple kit big: ban | 22.05 kHz, 60 ms | [mazu_K04_bigdrum_02_ban.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K04_bigdrum/mazu_K04_bigdrum_02_ban.wav) |
| `VZ_MBIG03` | temple kit big: bigdrum soft | 16 kHz, 220 ms | [mazu_K04_bigdrum_03_bigdrum_soft.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K04_bigdrum/mazu_K04_bigdrum_03_bigdrum_soft.wav) |
| `VZ_MBIG04` | temple kit big: bigdrum mute | 16 kHz, 220 ms | [mazu_K04_bigdrum_04_bigdrum_mute.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K04_bigdrum/mazu_K04_bigdrum_04_bigdrum_mute.wav) |
| `VZ_MBIG05` | temple kit big: tong low | 8 kHz, 220 ms | [mazu_K04_bigdrum_05_tong_low.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K04_bigdrum/mazu_K04_bigdrum_05_tong_low.wav) |
| `VZ_MBIG06` | temple kit big: tong mid | 8 kHz, 200 ms | [mazu_K04_bigdrum_06_tong_mid.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K04_bigdrum/mazu_K04_bigdrum_06_tong_mid.wav) |
| `VZ_MBIG07` | temple kit big: cym mute | 22.05 kHz, 120 ms | [mazu_K04_bigdrum_07_cym_mute.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K04_bigdrum/mazu_K04_bigdrum_07_cym_mute.wav) |
| `VZ_MBIG08` | temple kit big: tong high | 11.025 kHz, 180 ms | [mazu_K04_bigdrum_08_tong_high.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K04_bigdrum/mazu_K04_bigdrum_08_tong_high.wav) |
| `VZ_MBIG09` | temple kit big: bigdrum rim | 22.05 kHz, 160 ms | [mazu_K04_bigdrum_09_bigdrum_rim.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K04_bigdrum/mazu_K04_bigdrum_09_bigdrum_rim.wav) |
| `VZ_MBIG10` | temple kit big: gong small | 16 kHz, 290 ms | [mazu_K04_bigdrum_10_gong_small.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K04_bigdrum/mazu_K04_bigdrum_10_gong_small.wav) |
| `VZ_MBIG11` | temple kit big: cym open | 22.05 kHz, 230 ms | [mazu_K04_bigdrum_11_cym_open.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K04_bigdrum/mazu_K04_bigdrum_11_cym_open.wav) |
| `VZ_MBIG12` | temple kit big: gong big | 11.025 kHz, 350 ms | [mazu_K04_bigdrum_12_gong_big.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K04_bigdrum/mazu_K04_bigdrum_12_gong_big.wav) |
| `VZ_MCYM01` | temple kit cym: bigdrum | 8 kHz, 260 ms | [mazu_K05_cymgong_01_bigdrum.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K05_cymgong/mazu_K05_cymgong_01_bigdrum.wav) |
| `VZ_MCYM02` | temple kit cym: ban | 22.05 kHz, 60 ms | [mazu_K05_cymgong_02_ban.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K05_cymgong/mazu_K05_cymgong_02_ban.wav) |
| `VZ_MCYM03` | temple kit cym: cym choke | 16 kHz, 220 ms | [mazu_K05_cymgong_03_cym_choke.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K05_cymgong/mazu_K05_cymgong_03_cym_choke.wav) |
| `VZ_MCYM04` | temple kit cym: cym small | 16 kHz, 220 ms | [mazu_K05_cymgong_04_cym_small.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K05_cymgong/mazu_K05_cymgong_04_cym_small.wav) |
| `VZ_MCYM05` | temple kit cym: gong small low | 8 kHz, 220 ms | [mazu_K05_cymgong_05_gong_small_low.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K05_cymgong/mazu_K05_cymgong_05_gong_small_low.wav) |
| `VZ_MCYM06` | temple kit cym: gong small mid | 8 kHz, 200 ms | [mazu_K05_cymgong_06_gong_small_mid.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K05_cymgong/mazu_K05_cymgong_06_gong_small_mid.wav) |
| `VZ_MCYM07` | temple kit cym: cym mute | 22.05 kHz, 120 ms | [mazu_K05_cymgong_07_cym_mute.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K05_cymgong/mazu_K05_cymgong_07_cym_mute.wav) |
| `VZ_MCYM08` | temple kit cym: gong small high | 11.025 kHz, 180 ms | [mazu_K05_cymgong_08_gong_small_high.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K05_cymgong/mazu_K05_cymgong_08_gong_small_high.wav) |
| `VZ_MCYM09` | temple kit cym: bell | 22.05 kHz, 160 ms | [mazu_K05_cymgong_09_bell.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K05_cymgong/mazu_K05_cymgong_09_bell.wav) |
| `VZ_MCYM10` | temple kit cym: gong small | 16 kHz, 290 ms | [mazu_K05_cymgong_10_gong_small.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K05_cymgong/mazu_K05_cymgong_10_gong_small.wav) |
| `VZ_MCYM11` | temple kit cym: cym open | 22.05 kHz, 230 ms | [mazu_K05_cymgong_11_cym_open.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K05_cymgong/mazu_K05_cymgong_11_cym_open.wav) |
| `VZ_MCYM12` | temple kit cym: gong mid | 11.025 kHz, 350 ms | [mazu_K05_cymgong_12_gong_mid.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K05_cymgong/mazu_K05_cymgong_12_gong_mid.wav) |
| `VZ_MFIRE01` | temple kit fire: bigdrum | 8 kHz, 260 ms | [mazu_K06_firecracker_01_bigdrum.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K06_firecracker/mazu_K06_firecracker_01_bigdrum.wav) |
| `VZ_MFIRE02` | temple kit fire: ban | 22.05 kHz, 60 ms | [mazu_K06_firecracker_02_ban.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K06_firecracker/mazu_K06_firecracker_02_ban.wav) |
| `VZ_MFIRE03` | temple kit fire: pop1 | 16 kHz, 220 ms | [mazu_K06_firecracker_03_pop1.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K06_firecracker/mazu_K06_firecracker_03_pop1.wav) |
| `VZ_MFIRE04` | temple kit fire: pop2 | 16 kHz, 220 ms | [mazu_K06_firecracker_04_pop2.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K06_firecracker/mazu_K06_firecracker_04_pop2.wav) |
| `VZ_MFIRE05` | temple kit fire: tong low | 8 kHz, 220 ms | [mazu_K06_firecracker_05_tong_low.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K06_firecracker/mazu_K06_firecracker_05_tong_low.wav) |
| `VZ_MFIRE06` | temple kit fire: tong mid | 8 kHz, 200 ms | [mazu_K06_firecracker_06_tong_mid.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K06_firecracker/mazu_K06_firecracker_06_tong_mid.wav) |
| `VZ_MFIRE07` | temple kit fire: cym mute | 22.05 kHz, 120 ms | [mazu_K06_firecracker_07_cym_mute.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K06_firecracker/mazu_K06_firecracker_07_cym_mute.wav) |
| `VZ_MFIRE08` | temple kit fire: tong high | 11.025 kHz, 180 ms | [mazu_K06_firecracker_08_tong_high.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K06_firecracker/mazu_K06_firecracker_08_tong_high.wav) |
| `VZ_MFIRE09` | temple kit fire: bell | 22.05 kHz, 160 ms | [mazu_K06_firecracker_09_bell.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K06_firecracker/mazu_K06_firecracker_09_bell.wav) |
| `VZ_MFIRE10` | temple kit fire: gong small | 16 kHz, 290 ms | [mazu_K06_firecracker_10_gong_small.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K06_firecracker/mazu_K06_firecracker_10_gong_small.wav) |
| `VZ_MFIRE11` | temple kit fire: cym open | 22.05 kHz, 230 ms | [mazu_K06_firecracker_11_cym_open.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K06_firecracker/mazu_K06_firecracker_11_cym_open.wav) |
| `VZ_MFIRE12` | temple kit fire: gong big | 11.025 kHz, 350 ms | [mazu_K06_firecracker_12_gong_big.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K06_firecracker/mazu_K06_firecracker_12_gong_big.wav) |
| `VZ_MELEC01` | temple kit elec: bigdrum | 8 kHz, 260 ms | [mazu_K07_electro_01_bigdrum.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K07_electro/mazu_K07_electro_01_bigdrum.wav) |
| `VZ_MELEC02` | temple kit elec: ban | 22.05 kHz, 60 ms | [mazu_K07_electro_02_ban.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K07_electro/mazu_K07_electro_02_ban.wav) |
| `VZ_MELEC03` | temple kit elec: pop1 | 16 kHz, 220 ms | [mazu_K07_electro_03_pop1.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K07_electro/mazu_K07_electro_03_pop1.wav) |
| `VZ_MELEC04` | temple kit elec: pop2 | 16 kHz, 220 ms | [mazu_K07_electro_04_pop2.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K07_electro/mazu_K07_electro_04_pop2.wav) |
| `VZ_MELEC05` | temple kit elec: tong low | 8 kHz, 220 ms | [mazu_K07_electro_05_tong_low.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K07_electro/mazu_K07_electro_05_tong_low.wav) |
| `VZ_MELEC06` | temple kit elec: tong mid | 8 kHz, 200 ms | [mazu_K07_electro_06_tong_mid.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K07_electro/mazu_K07_electro_06_tong_mid.wav) |
| `VZ_MELEC07` | temple kit elec: cym mute | 22.05 kHz, 120 ms | [mazu_K07_electro_07_cym_mute.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K07_electro/mazu_K07_electro_07_cym_mute.wav) |
| `VZ_MELEC08` | temple kit elec: tong high | 11.025 kHz, 180 ms | [mazu_K07_electro_08_tong_high.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K07_electro/mazu_K07_electro_08_tong_high.wav) |
| `VZ_MELEC09` | temple kit elec: bell | 22.05 kHz, 160 ms | [mazu_K07_electro_09_bell.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K07_electro/mazu_K07_electro_09_bell.wav) |
| `VZ_MELEC10` | temple kit elec: gong small | 16 kHz, 290 ms | [mazu_K07_electro_10_gong_small.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K07_electro/mazu_K07_electro_10_gong_small.wav) |
| `VZ_MELEC11` | temple kit elec: cym open | 22.05 kHz, 230 ms | [mazu_K07_electro_11_cym_open.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K07_electro/mazu_K07_electro_11_cym_open.wav) |
| `VZ_MELEC12` | temple kit elec: gong big | 11.025 kHz, 350 ms | [mazu_K07_electro_12_gong_big.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K07_electro/mazu_K07_electro_12_gong_big.wav) |
| `VZ_MNIGHT01` | temple kit night: bigdrum | 8 kHz, 338 ms | [mazu_K08_night_01_bigdrum.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K08_night/mazu_K08_night_01_bigdrum.wav) |
| `VZ_MNIGHT02` | temple kit night: ban | 22.05 kHz, 78 ms | [mazu_K08_night_02_ban.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K08_night/mazu_K08_night_02_ban.wav) |
| `VZ_MNIGHT03` | temple kit night: pop1 | 16 kHz, 286 ms | [mazu_K08_night_03_pop1.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K08_night/mazu_K08_night_03_pop1.wav) |
| `VZ_MNIGHT04` | temple kit night: pop2 | 16 kHz, 286 ms | [mazu_K08_night_04_pop2.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K08_night/mazu_K08_night_04_pop2.wav) |
| `VZ_MNIGHT05` | temple kit night: tong low | 8 kHz, 286 ms | [mazu_K08_night_05_tong_low.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K08_night/mazu_K08_night_05_tong_low.wav) |
| `VZ_MNIGHT06` | temple kit night: tong mid | 8 kHz, 260 ms | [mazu_K08_night_06_tong_mid.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K08_night/mazu_K08_night_06_tong_mid.wav) |
| `VZ_MNIGHT07` | temple kit night: cym mute | 22.05 kHz, 156 ms | [mazu_K08_night_07_cym_mute.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K08_night/mazu_K08_night_07_cym_mute.wav) |
| `VZ_MNIGHT08` | temple kit night: tong high | 11.025 kHz, 234 ms | [mazu_K08_night_08_tong_high.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K08_night/mazu_K08_night_08_tong_high.wav) |
| `VZ_MNIGHT09` | temple kit night: bell | 22.05 kHz, 208 ms | [mazu_K08_night_09_bell.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K08_night/mazu_K08_night_09_bell.wav) |
| `VZ_MNIGHT10` | temple kit night: gong small | 16 kHz, 341 ms | [mazu_K08_night_10_gong_small.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K08_night/mazu_K08_night_10_gong_small.wav) |
| `VZ_MNIGHT11` | temple kit night: cym open | 22.05 kHz, 272 ms | [mazu_K08_night_11_cym_open.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K08_night/mazu_K08_night_11_cym_open.wav) |
| `VZ_MNIGHT12` | temple kit night: gong big | 11.025 kHz, 410 ms | [mazu_K08_night_12_gong_big.wav](/home/user/tw_samples/%E5%AA%BD%E7%A5%96/K08_night/mazu_K08_night_12_gong_big.wav) |
