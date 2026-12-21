# TA1WAN (Taiwan)

Sixteen places in Taiwan, each a full-screen animated picture you play on the M-VAVE FM-1. Jiufen lanterns, Alishan at dawn, the frogs of Sun Moon Lake, the Mazu procession, Yilan scallions, the garbage-truck tune and more. Every place has eight variations (Taichung has a ninth), 129 sounds in all. All text on the device is English.

The "1" in TA1WAN is FM One, drawn as a tower.

![TA1WAN](docs/img/ta1wan.png)

## Credits

Redesigned by Mr. TRUE / REAL TALK COMPANY. Sounds shaped by TRUE and made with [OLD DIGGA](https://olddigga.realtalktaiwan.com).

TA1WAN is built on [h1 (handy-1)](https://github.com/jakehandy/h1) by Jake Handy, MIT licence. The controls, the loop recorder, the step sequencer, the arpeggiator and the sound engine are h1's; TA1WAN replaces the pictures and the sounds. Thank you, Jake. h1's own README is kept as [README_h1.md](README_h1.md); everything it says about playing the instrument holds for TA1WAN.

h1 is built on fm1-base by Charles Vestal and felucca-bsp, which come from Felucca by Leo Kuroshita, Hügelton Instruments.

## Follow / 追蹤

- REAL TALK COMPANY: [YouTube @realtalktaiwan](https://www.youtube.com/@realtalktaiwan) · [Instagram @real_talk_company](https://www.instagram.com/real_talk_company/)
- 褚爺 Mr. TRUE: [YouTube @kllg_mrtrue](https://www.youtube.com/@kllg_mrtrue) · [Instagram @kllg_mrtrue](https://www.instagram.com/kllg_mrtrue/)

Play it in your browser: https://realtalkcompany.github.io/ta1wan/ / 線上試玩：同一網址

## Install

Download the latest `ta1wan-X.Y.Z.fwsc` from Releases and flash it the way you flash any FM-1 firmware (The Firmware Hub, or `base/tools/fm1_install.py`). Back up your loop first. To go back, flash h1 from [jakehandy.com/h1](https://jakehandy.com/h1) or the stock firmware.

TA1WAN has its own identity, `FM-1_886…` (+886 is Taiwan), and shows up over USB as "TA1WAN FM-1".

## Sounds

- Versilian VCSL recordings (CC0), shaped in Ableton: the Pingtung moon lute, the Yilan instruments, the Mazu temple drums and gongs. VCSL has no Taiwanese instruments, so Yilan's are Western instruments shaped toward them.
- h1's CC0 drum hits (see README_h1.md and docs/SAMPLES.md).
- OLD DIGGA library kits on the 101 station: DUSTY (CC0) and BOOMBAP (CC BY 4.0: Lars Muldjord's MuldjordKit and DrumGizmo's DRSKit).
- Everything else is synthesised.

## Pictures and type

All pictures are drawn in code. The Taiwan outline on the power-on screen is from Natural Earth (public domain). The power-on lettering uses Chakra Petch (SIL Open Font License).

## Building

Same as h1: `./build.sh` for a development build, `./build.sh --release X.Y.Z` for a release. See README_h1.md.

## 中文

TA1WAN 是以台灣為主題的 FM-1 韌體：16 個台灣地點，每個都是一幅可以彈的動畫，各有 8 種變化。操作、錄音和步進音序都是 Jake Handy 的 h1；畫面和聲音由 Mr. TRUE / REAL TALK COMPANY 重新設計，音色由 TRUE 用 [OLD DIGGA](https://olddigga.realtalktaiwan.com) 調製。
