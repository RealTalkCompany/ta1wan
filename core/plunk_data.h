/* h1 - PLUNK's hits. Written by tools/samples/drums.py: do not edit. */
#pragma once
#include <stdint.h>

enum {
    VZ_COWBELL,    /* a cowbell */
    VZ_TIMP,       /* a kettledrum */
    VZ_CYMBAL,     /* a suspended cymbal */
    VZ_MZDRUM,     /* temple kit: the big drum */
    VZ_MZBAN,      /* temple kit: the clapper */
    VZ_MZPOP1,     /* temple kit: firecrackers */
    VZ_MZPOP2,     /* temple kit: more firecrackers */
    VZ_MZTONGL,    /* temple kit: tong drum, low */
    VZ_MZTONGM,    /* temple kit: tong drum, middle */
    VZ_MZCYMM,     /* temple kit: small cymbals, choked */
    VZ_MZTONGH,    /* temple kit: tong drum, high */
    VZ_MZBELL,     /* temple kit: bells */
    VZ_MZGONGS,    /* temple kit: the small gong */
    VZ_MZCYMO,     /* temple kit: cymbals, open */
    VZ_MZGONGB,    /* temple kit: the great gong */
    VZ_BBKICK,     /* OLD DIGGA BOOM BAP: kick */
    VZ_BBRIM,      /* OLD DIGGA BOOM BAP: rim */
    VZ_BBSNARE,    /* OLD DIGGA BOOM BAP: snare */
    VZ_BBCLAP,     /* OLD DIGGA BOOM BAP: clap */
    VZ_BBHAT,      /* OLD DIGGA BOOM BAP: closed hat */
    VZ_BBSHK,      /* OLD DIGGA BOOM BAP: shaker */
    VZ_BBOHAT,     /* OLD DIGGA BOOM BAP: open hat */
    VZ_DUKICK,     /* OLD DIGGA DUSTY: kick */
    VZ_DURIM,      /* OLD DIGGA DUSTY: rim */
    VZ_DUSNARE,    /* OLD DIGGA DUSTY: snare */
    VZ_DUCLAP,     /* OLD DIGGA DUSTY: clap */
    VZ_DUHAT,      /* OLD DIGGA DUSTY: closed hat */
    VZ_DUSHK,      /* OLD DIGGA DUSTY: shaker */
    VZ_DUOHAT,     /* OLD DIGGA DUSTY: open hat */
    VZ_MFAR01,     /* temple kit far: bigdrum */
    VZ_MFAR02,     /* temple kit far: ban */
    VZ_MFAR03,     /* temple kit far: pop1 */
    VZ_MFAR04,     /* temple kit far: pop2 */
    VZ_MFAR05,     /* temple kit far: tong low */
    VZ_MFAR06,     /* temple kit far: tong mid */
    VZ_MFAR07,     /* temple kit far: cym mute */
    VZ_MFAR08,     /* temple kit far: tong high */
    VZ_MFAR09,     /* temple kit far: bell */
    VZ_MFAR10,     /* temple kit far: gong small */
    VZ_MFAR11,     /* temple kit far: cym open */
    VZ_MFAR12,     /* temple kit far: gong big */
    VZ_MDRY01,     /* temple kit dry: bigdrum */
    VZ_MDRY02,     /* temple kit dry: ban */
    VZ_MDRY03,     /* temple kit dry: pop1 */
    VZ_MDRY04,     /* temple kit dry: pop2 */
    VZ_MDRY05,     /* temple kit dry: tong low */
    VZ_MDRY06,     /* temple kit dry: tong mid */
    VZ_MDRY07,     /* temple kit dry: cym mute */
    VZ_MDRY08,     /* temple kit dry: tong high */
    VZ_MDRY09,     /* temple kit dry: bell */
    VZ_MDRY10,     /* temple kit dry: gong small */
    VZ_MDRY11,     /* temple kit dry: cym open */
    VZ_MDRY12,     /* temple kit dry: gong big */
    VZ_MBIG01,     /* temple kit big: bigdrum */
    VZ_MBIG02,     /* temple kit big: ban */
    VZ_MBIG03,     /* temple kit big: bigdrum soft */
    VZ_MBIG04,     /* temple kit big: bigdrum mute */
    VZ_MBIG05,     /* temple kit big: tong low */
    VZ_MBIG06,     /* temple kit big: tong mid */
    VZ_MBIG07,     /* temple kit big: cym mute */
    VZ_MBIG08,     /* temple kit big: tong high */
    VZ_MBIG09,     /* temple kit big: bigdrum rim */
    VZ_MBIG10,     /* temple kit big: gong small */
    VZ_MBIG11,     /* temple kit big: cym open */
    VZ_MBIG12,     /* temple kit big: gong big */
    VZ_MCYM01,     /* temple kit cym: bigdrum */
    VZ_MCYM02,     /* temple kit cym: ban */
    VZ_MCYM03,     /* temple kit cym: cym choke */
    VZ_MCYM04,     /* temple kit cym: cym small */
    VZ_MCYM05,     /* temple kit cym: gong small low */
    VZ_MCYM06,     /* temple kit cym: gong small mid */
    VZ_MCYM07,     /* temple kit cym: cym mute */
    VZ_MCYM08,     /* temple kit cym: gong small high */
    VZ_MCYM09,     /* temple kit cym: bell */
    VZ_MCYM10,     /* temple kit cym: gong small */
    VZ_MCYM11,     /* temple kit cym: cym open */
    VZ_MCYM12,     /* temple kit cym: gong mid */
    VZ_MFIRE01,    /* temple kit fire: bigdrum */
    VZ_MFIRE02,    /* temple kit fire: ban */
    VZ_MFIRE03,    /* temple kit fire: pop1 */
    VZ_MFIRE04,    /* temple kit fire: pop2 */
    VZ_MFIRE05,    /* temple kit fire: tong low */
    VZ_MFIRE06,    /* temple kit fire: tong mid */
    VZ_MFIRE07,    /* temple kit fire: cym mute */
    VZ_MFIRE08,    /* temple kit fire: tong high */
    VZ_MFIRE09,    /* temple kit fire: bell */
    VZ_MFIRE10,    /* temple kit fire: gong small */
    VZ_MFIRE11,    /* temple kit fire: cym open */
    VZ_MFIRE12,    /* temple kit fire: gong big */
    VZ_MELEC01,    /* temple kit elec: bigdrum */
    VZ_MELEC02,    /* temple kit elec: ban */
    VZ_MELEC03,    /* temple kit elec: pop1 */
    VZ_MELEC04,    /* temple kit elec: pop2 */
    VZ_MELEC05,    /* temple kit elec: tong low */
    VZ_MELEC06,    /* temple kit elec: tong mid */
    VZ_MELEC07,    /* temple kit elec: cym mute */
    VZ_MELEC08,    /* temple kit elec: tong high */
    VZ_MELEC09,    /* temple kit elec: bell */
    VZ_MELEC10,    /* temple kit elec: gong small */
    VZ_MELEC11,    /* temple kit elec: cym open */
    VZ_MELEC12,    /* temple kit elec: gong big */
    VZ_MNIGHT01,   /* temple kit night: bigdrum */
    VZ_MNIGHT02,   /* temple kit night: ban */
    VZ_MNIGHT03,   /* temple kit night: pop1 */
    VZ_MNIGHT04,   /* temple kit night: pop2 */
    VZ_MNIGHT05,   /* temple kit night: tong low */
    VZ_MNIGHT06,   /* temple kit night: tong mid */
    VZ_MNIGHT07,   /* temple kit night: cym mute */
    VZ_MNIGHT08,   /* temple kit night: tong high */
    VZ_MNIGHT09,   /* temple kit night: bell */
    VZ_MNIGHT10,   /* temple kit night: gong small */
    VZ_MNIGHT11,   /* temple kit night: cym open */
    VZ_MNIGHT12,   /* temple kit night: gong big */
    VZ_N
};

typedef struct PlunkZone {
    uint32_t off;                /* into plunk_data: two samples to a byte, the low four bits first */
    uint16_t len, loop;          /* samples; a ringing hit goes round from loop to the end, another has loop == len */
    uint16_t rate;               /* Hz it is stored at */
    int16_t lpred;               /* the decoder as it was at loop, to go round with */
    uint8_t idx0, lidx;          /* its step at the start, and at loop */
    float tau;                   /* seconds: how it dies away, which was taken out of what is stored */
    float gain;                  /* makes every hit as loud as the next */
} PlunkZone;

extern const PlunkZone plunk_zones[VZ_N];
extern const uint8_t plunk_data[];
extern const uint16_t plunk_steps[89];
