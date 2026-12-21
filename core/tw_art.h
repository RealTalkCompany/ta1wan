/* OLD DIGGA / 台灣之聲: our own pictures (tw_art*.c) */
#ifndef TW_ART_H
#define TW_ART_H
#include "internal.h"
void tw_pingxi_draw(const Vis *vis);
void tw_greenisland_draw(const Vis *vis);
void tw_yilan_draw(const Vis *vis);
void tw_hsinchu_draw(const Vis *vis);
void tw_alishan_draw(const Vis *vis);
void tw_liuqiu_draw(const Vis *vis);
void tw_taitung_draw(const Vis *vis);
void tw_jiufen_draw(const Vis *vis);
void tw_keelung_draw(const Vis *vis);
void tw_taichung_draw(const Vis *vis);
void tw_hengchun_draw(const Vis *vis);
void tw_kaohsiung_draw(const Vis *vis);
void tw_truck_draw(const Vis *vis);
void tw_realtalk_draw(const Vis *vis);
/* small drawing helpers the pictures share */
void tw_pfill(const f32 *xy, int n, f32 fill);
void tw_shape(const f32 *xy, int n, int closed, f32 fill, f32 w, f32 a);
void tw_wide(f32 y0, f32 y1, f32 w, f32 a);
void tw_prect(f32 x, f32 y, f32 w, f32 h, f32 a);
void tw_pdisc(f32 x, f32 y, f32 r, f32 a);
void tw_pell(f32 x, f32 y, f32 rx, f32 ry, f32 a);
void tw_l1(f32 x0, f32 y0, f32 x1, f32 y1, f32 a);
void tw_hl(f32 x0, f32 x1, f32 y, f32 w, f32 a);
void tw_vl(f32 x, f32 y0, f32 y1, f32 w, f32 a);
#endif
