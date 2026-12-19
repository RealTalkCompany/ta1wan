"""Where h1's recordings come from, and what each bank is cut from.

Every source is CC0 (public domain dedication): free to use in anything, commercial or not, with no
credit owed. They are credited anyway, in docs/SAMPLES.md, which tools/samples/build.py writes from this
file.
"""

import os

VCSL = "https://raw.githubusercontent.com/sgossner/VCSL/master/"
SFZ = "https://raw.githubusercontent.com/sfzinstruments/"

LIBRARIES = {
    "mazu": dict(
        name="REAL TALK COMPANY: temple procession kit (our own hits; raw material VCSL, shaped with effects in Ableton Live, project FM1_媽祖鑼鼓_v1)",
        by="REAL TALK COMPANY, from Versilian Community Sample Library recordings",
        licence="raw material CC0 1.0; see 取樣素材/來源紀錄.md",
        url="https://github.com/sgossner/VCSL"),
    "hengchun": dict(
        name="REAL TALK COMPANY: Hengchun moon-lute plucks (our own; raw material VCSL Strumstick etc., shaped in Ableton Live, project FM1_恆春撥弦_v1)",
        by="REAL TALK COMPANY, from Versilian Community Sample Library recordings",
        licence="raw material CC0 1.0; see 取樣素材/恆春/來源紀錄.md",
        url="https://github.com/sgossner/VCSL"),
    "yilan": dict(
        name="REAL TALK COMPANY: Yilan opera band (our own; raw material VCSL, shaped in Ableton Live, project FM1_宜蘭後場_v1)",
        by="REAL TALK COMPANY, from Versilian Community Sample Library recordings",
        licence="raw material CC0 1.0; see 取樣素材/宜蘭/來源紀錄.md",
        url="https://github.com/sgossner/VCSL"),
    "odbb": dict(
        name="OLD DIGGA library: BOOM BAP kit (fingerdrum.io by Re: TUNES; from MuldjordKit by Lars Muldjord, DRSKit by DrumGizmo & Jes Eiler, Virtuosity Drums, VCSL)",
        by="Re: TUNES, Lars Muldjord (DrumGizmo), DrumGizmo & Jes Eiler (DRSDrums), Versilian Studios, Karoryfer Samples",
        licence="CC BY 4.0 (credit required)",
        url="https://drumgizmo.org/wiki/doku.php?id=kits:muldjordkit"),
    "oddu": dict(
        name="OLD DIGGA library: DUSTY kit (fingerdrum.io by Re: TUNES)",
        by="Re: TUNES",
        licence="CC0 1.0 (as recorded in OLD DIGGA's genlib.json)",
        url="https://fingerdrum.io"),
    "vcsl": dict(
        name="Versilian Community Sample Library (VCSL)",
        by="Versilian Studios LLC (Sam Gossner and contributors)",
        licence="CC0 1.0",
        url="https://github.com/sgossner/VCSL"),
    "cithara": dict(
        name="Cithara Barbarica",
        by="Karoryfer Samples / sfzinstruments",
        licence="CC0 1.0",
        url="https://github.com/sfzinstruments/cithara-barbarica"),
    "erhu": dict(
        name="AliExpress Erhu",
        by="Karoryfer Samples / sfzinstruments",
        licence="CC0 1.0",
        url="https://github.com/sfzinstruments/aliexpress-erhu"),
    "squid": dict(
        name="Squidpipes",
        by="Karoryfer Samples (Karoryfer Lecolds)",
        licence="CC0 1.0",
        url="https://github.com/sfzinstruments/karoryfer.squidpipes"),
    "cello": dict(
        name="Karoryfer x bigcat Cello",
        by="Karoryfer Samples and bigcat Instruments",
        licence="CC0 1.0",
        url="https://github.com/sfzinstruments/karoryfer-bigcat.cello"),
    "meatbass": dict(
        name="Meatbass",
        by="Karoryfer Samples",
        licence="CC0 1.0",
        url="https://github.com/sfzinstruments/karoryfer.meatbass"),
    "shiny": dict(
        name="Shinyguitar",
        by="Karoryfer Samples",
        licence="CC0 1.0",
        url="https://github.com/sfzinstruments/karoryfer.shinyguitar"),
    "ganjo": dict(
        name="Ganjo (SX six-string banjo)",
        by="itsclipping / sfzinstruments",
        licence="CC0 1.0",
        url="https://github.com/sfzinstruments/ganjo"),
    "gm": dict(
        name="Discord SFZ GM Bank: 105 Sitar and 112 Shanai",
        by="Dr. Narayan Bhagawan Raikar (the recordings), the Discord SFZ GM Bank contributors",
        licence="CC0 (stated in each instrument's .sfz)",
        url="https://github.com/sfzinstruments/Discord-SFZ-GM-Bank"),
}


def vcsl(path):
    return ("vcsl", VCSL + path)


def sfz(lib, repo, path):
    return (lib, SFZ + repo + "/" + path)


def folk(n):
    return vcsl(f"Chordophones/Composite Chordophones/Folk Harp/EWHarp_Normal_{n}_v3_RR1.wav")


def concert(n):
    return vcsl(f"Chordophones/Composite Chordophones/Concert Harp/KSHarp_{n}.wav")


def psal(n, rr):
    return vcsl(f"Chordophones/Zithers/Psaltery, Bowed and Plucked/Pluck/BowedPsaltery_{n}_Main_Pluck_rr{rr}.wav")


def organ(n, near):
    return vcsl(f"Aerophones/Edge-blown Aerophones/Renaissance Organ/8'/RenOrgan_8foot_Room_{n}_rr1.wav") + (near,)


def tranh(n):
    return vcsl(f"Chordophones/Zithers/Dan Tranh/Normal/{n}_ff_1.wav")


def cith(n):
    return sfz("cithara", "cithara-barbarica/main", f"Samples/finger/cithara_{n}_finger_rr1.wav")


def erhu(n, near):
    return sfz("erhu", "aliexpress-erhu/main", f"Samples/sus/erhu_{n}_sus_rr1.wav") + (near,)


def squid(n, near):
    return sfz("squid", "karoryfer.squidpipes/master", f"Samples/long_clean/{n}_long_clean.wav") + (near,)


def cello(n, near):
    return sfz("cello", "karoryfer-bigcat.cello/master", f"Samples/sus/{n}_mf_d.wav") + (near,)


def arco(n, near):
    return sfz("meatbass", "karoryfer.meatbass/master", f"Samples/arco_looped/{n}_vl2_down.wav") + (near,)


def pizz(n):
    return sfz("meatbass", "karoryfer.meatbass/master", f"Samples/pizz/{n}_vl3_rr1.wav")


def shiny(n, vl):
    return sfz("shiny", "karoryfer.shinyguitar/master", f"Samples/acoustic/{n}_vl{vl}_rr1_1.wav")


def ganjo(n):
    return sfz("ganjo", "ganjo/main", f"Common/Banjo_Common - {n}.wav")


def sitar(n):
    return sfz("gm", "Discord-SFZ-GM-Bank/master", f"Discord GM/Melodic/105-Sitar/Str{n}.flac")


def shanai(n, near):
    return sfz("gm", "Discord-SFZ-GM-Bank/master", f"Discord GM/Melodic/112-Shanai/Shn{n}.flac") + (near,)


# A bank: (C name, kind, what it is in h1, options, [sources]).
#   kind "pluck": the first moments of a plucked note, with the string taken back out of them, to be fed
#                 into the engine's own string. Options: ms (how much is kept).
#   kind "loop":  the start of a held note and a stretch of it that repeats. Options: attack_ms, loop_ms,
#                 rate (what it is stored at; 22050 unless the recording is dull enough for less). Each
#                 source names the MIDI note the recording is near, which settles its octave.
_TW = os.environ.get("TW_SAMPLES", "/home/user/tw_samples/")
_NOTE = {"A1": 33, "E2": 40, "A2": 45, "D3": 50, "E3": 52, "A3": 57, "D4": 62, "E4": 64, "A4": 69, "D5": 74, "E5": 76, "A5": 81}


def hc(stem, notes):
    """恆春: a pluck, at the pitches the Mac made of it (the first in the station's folder, the rest in 其他音高/)."""
    out = []
    for i, n in enumerate(notes):
        out.append(("hengchun", _TW + ("恆春/" if i == 0 else "恆春/其他音高/") + f"{stem}_{n}.wav"))
    return out


def yl(stem, note, held):
    f = _TW + f"宜蘭/{stem}_{'loop' if held else 'shot'}_{note}.wav"
    return [("yilan", f, _NOTE[note])] if held else [("yilan", f)]


# (台灣之聲) 恆春 TWANG and 宜蘭 BARD: every bank is our own, cut from what was made on the Mac.
BANKS = [
    ("HC_MOON", "pluck", "恆春 MOON: the moon lute, plain", dict(ms=100), hc("hc01_moonlute", ["A3", "E3", "E4", "A4", "E5"])),
    ("HC_SOFT", "pluck", "恆春 SOFT: the moon lute, played softly", dict(ms=100), hc("hc02_moonlute_soft", ["A3", "E3", "D4", "A4", "D5"])),
    ("HC_DOUBLE", "pluck", "恆春 DOUBLE: two strings plucked at once", dict(ms=100), hc("hc03_double", ["A3", "D3", "D4", "A4", "D5"])),
    ("HC_BUZZ", "pluck", "恆春 BUZZ: a string that buzzes", dict(ms=110), hc("hc04_buzz", ["A3", "E3", "E4", "A4", "E5"])),
    ("HC_BRIGHT", "pluck", "恆春 BRIGHT: high and hard", dict(ms=90), hc("hc05_bright", ["A4", "D5", "E5", "A5"])),
    ("HC_ZHENG", "pluck", "恆春 ZHENG: a zither", dict(ms=100), hc("hc06_zheng", ["A3", "E3", "E4", "A4", "E5"])),
    ("HC_BASS", "pluck", "恆春 BASS: the low strings", dict(ms=120), hc("hc07_bass", ["A2", "A1", "E2", "E3", "A3"])),
    ("HC_SONG", "pluck", "恆春 SONG: the moon lute for Su-siong-khi", dict(ms=100), hc("hc08_sixiangqi", ["A3", "D3", "E3", "D4", "E4", "A4"])),
    ("YL_YUEQIN", "pluck", "宜蘭 YUEQIN: the opera band's moon lute", dict(ms=100), yl("yl01_yueqin", "A3", False)),
    ("YL_YANGQIN", "pluck", "宜蘭 YANGQIN: the hammered dulcimer", dict(ms=100), yl("yl02_yangqin", "A4", False)),
    ("YL_SANXIAN", "pluck", "宜蘭 SANXIAN: the three-string lute", dict(ms=110), yl("yl08_sanxian", "D3", False)),
    ("YL_DAGUANG", "loop", "宜蘭 DAGUANG: the big low fiddle", dict(attack_ms=60, loop_ms=150), yl("yl04_daguangxian", "A3", True)),
    ("YL_KEXIAN", "loop", "宜蘭 KEXIAN: the coconut fiddle", dict(attack_ms=60, loop_ms=150), yl("yl03_kexian", "A4", True)),
    ("YL_SUONA", "loop", "宜蘭 SUONA: the shawm", dict(attack_ms=50, loop_ms=130), yl("yl06_suona", "A4", True)),
    ("YL_DIZI", "loop", "宜蘭 DIZI: the side-blown flute", dict(attack_ms=35, loop_ms=110), yl("yl05_dizi", "D5", True)),
    ("YL_XIAO", "loop", "宜蘭 XIAO: the end-blown flute", dict(attack_ms=50, loop_ms=130), yl("yl07_dongxiao", "D4", True)),
]


# PLUNK's hits: (C name, what it is, options, source). One recording each, kept short, stored as 4-bit ADPCM
# by tools/samples/drums.py. Options: rate (Hz it is stored at: as low as the recording's top allows),
# ms (how much of the hit is kept), loop_ms (a ringing thing: a stretch after that which repeats, while the
# player lets it die away), ring (seconds that takes), f0 (a pitched ring's note in Hz, so the stretch is
# whole periods).
def perc(folder, name):
    return vcsl(f"{folder}/{name}.wav")


_ID = "Idiophones/Struck Idiophones/"
_ME = "Membranophones/Struck Membranophones/"

_OD = os.environ.get("OLD_DIGGA_GENLIB", "/home/user/old-digga/assets/genlib/")
_MZ = os.environ.get("TW_MAZU_HITS", "/home/user/tw_samples/媽祖/K01_base/")
DRUMS = [
    ("COWBELL", "a cowbell", dict(rate=16000, ms=90), perc(_ID + "Cowbells", "Cowbell2_Normal_v3_rr1_Mid")),
    ("TIMP", "a kettledrum", dict(rate=11025, ms=120, loop_ms=56, ring=1.6, f0=212.6), perc(_ME + "Timpani 1/Hit", "Timpani3_Hit_v3_rr2_Sum")),
    ("CYMBAL", "a suspended cymbal", dict(rate=16000, ms=140, loop_ms=90, ring=1.8), perc(_ID + "Suspended Cymbal 1", "susCymb1_hit_fff1")),
    # (台灣之聲) REAL TALK's two sampled kits, from OLD DIGGA's own library (assets/genlib, see genlib.json for each kit's sources)
    ("MZDRUM", "temple kit: the big drum", dict(rate=8000, ms=260), ("mazu", _MZ + "mazu_01_bigdrum.wav")),
    ("MZBAN", "temple kit: the clapper", dict(rate=22050, ms=60), ("mazu", _MZ + "mazu_02_ban.wav")),
    ("MZPOP1", "temple kit: firecrackers", dict(rate=16000, ms=220), ("mazu", _MZ + "mazu_03_pop1.wav")),
    ("MZPOP2", "temple kit: more firecrackers", dict(rate=16000, ms=220), ("mazu", _MZ + "mazu_04_pop2.wav")),
    ("MZTONGL", "temple kit: tong drum, low", dict(rate=8000, ms=220), ("mazu", _MZ + "mazu_05_tong_low.wav")),
    ("MZTONGM", "temple kit: tong drum, middle", dict(rate=8000, ms=200), ("mazu", _MZ + "mazu_06_tong_mid.wav")),
    ("MZCYMM", "temple kit: small cymbals, choked", dict(rate=22050, ms=120), ("mazu", _MZ + "mazu_07_cym_mute.wav")),
    ("MZTONGH", "temple kit: tong drum, high", dict(rate=11025, ms=180), ("mazu", _MZ + "mazu_08_tong_high.wav")),
    ("MZBELL", "temple kit: bells", dict(rate=22050, ms=160), ("mazu", _MZ + "mazu_09_bell.wav")),
    ("MZGONGS", "temple kit: the small gong", dict(rate=16000, ms=170, loop_ms=120, ring=1.4), ("mazu", _MZ + "mazu_10_gong_small.wav")),
    ("MZCYMO", "temple kit: cymbals, open", dict(rate=22050, ms=140, loop_ms=90, ring=1.8), ("mazu", _MZ + "mazu_11_cym_open.wav")),
    ("MZGONGB", "temple kit: the great gong", dict(rate=11025, ms=200, loop_ms=150, ring=2.8), ("mazu", _MZ + "mazu_12_gong_big.wav")),
    ("BBKICK", "OLD DIGGA BOOM BAP: kick", dict(rate=11025, ms=260), ("odbb", _OD + "d_boombap_kick.flac")),
    ("BBRIM", "OLD DIGGA BOOM BAP: rim", dict(rate=22050, ms=60), ("odbb", _OD + "d_boombap_rim.flac")),
    ("BBSNARE", "OLD DIGGA BOOM BAP: snare", dict(rate=22050, ms=170), ("odbb", _OD + "d_boombap_snare.flac")),
    ("BBCLAP", "OLD DIGGA BOOM BAP: clap", dict(rate=16000, ms=150), ("odbb", _OD + "d_boombap_clap.flac")),
    ("BBHAT", "OLD DIGGA BOOM BAP: closed hat", dict(rate=22050, ms=70), ("odbb", _OD + "d_boombap_chat.flac")),
    ("BBSHK", "OLD DIGGA BOOM BAP: shaker", dict(rate=22050, ms=100), ("odbb", _OD + "d_boombap_shk.flac")),
    ("BBOHAT", "OLD DIGGA BOOM BAP: open hat", dict(rate=22050, ms=240), ("odbb", _OD + "d_boombap_ohat.flac")),
    ("DUKICK", "OLD DIGGA DUSTY: kick", dict(rate=11025, ms=260), ("oddu", _OD + "d_dusty_kick.flac")),
    ("DURIM", "OLD DIGGA DUSTY: rim", dict(rate=22050, ms=60), ("oddu", _OD + "d_dusty_rim.flac")),
    ("DUSNARE", "OLD DIGGA DUSTY: snare", dict(rate=22050, ms=170), ("oddu", _OD + "d_dusty_snare.flac")),
    ("DUCLAP", "OLD DIGGA DUSTY: clap", dict(rate=16000, ms=150), ("oddu", _OD + "d_dusty_clap.flac")),
    ("DUHAT", "OLD DIGGA DUSTY: closed hat", dict(rate=22050, ms=70), ("oddu", _OD + "d_dusty_chat.flac")),
    ("DUSHK", "OLD DIGGA DUSTY: shaker", dict(rate=22050, ms=100), ("oddu", _OD + "d_dusty_shk.flac")),
    ("DUOHAT", "OLD DIGGA DUSTY: open hat", dict(rate=22050, ms=240), ("oddu", _OD + "d_dusty_ohat.flac")),
]

# 媽祖's other seven kits: the same twelve slots, made over in Ableton (取樣素材/媽祖/K02..K08). Each slot is cut
# as K01's is; the night kit's tails are longer.
_MZK = [("FAR", "far"), ("DRY", "dry"), ("BIG", "bigdrum"), ("CYM", "cymgong"), ("FIRE", "firecracker"),
        ("ELEC", "electro"), ("NIGHT", "night")]
_MZ_ROOT = os.environ.get("TW_MAZU_ROOT", "/home/user/tw_samples/媽祖/")


def _mz_kits():
    base = [d for d in DRUMS if d[0].startswith("MZ") and d[0][2:] in
            ("DRUM", "BAN", "POP1", "POP2", "TONGL", "TONGM", "CYMM", "TONGH", "BELL", "GONGS", "CYMO", "GONGB")]
    out = []
    for k, (tag, folder) in enumerate(_MZK):
        d = _MZ_ROOT + f"K0{k + 2}_{folder}/"
        files = sorted(f for f in os.listdir(d) if f.endswith(".wav")) if os.path.isdir(d) else []
        for i, f in enumerate(files[:12]):
            name, what, opt, _ = base[i]
            opt = dict(opt)
            if tag == "NIGHT":
                opt["ms"] = int(opt["ms"] * 1.3)
            out.append((f"M{tag}{i + 1:02d}", f"temple kit {tag.lower()}: " + f[len(f"mazu_K0{k + 2}_{folder}_") + 3:-4].replace("_", " "),
                        opt, ("mazu", d + f)))
    return out


DRUMS += _mz_kits()
