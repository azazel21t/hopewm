/*
 * hopewm adaptive effects governor: watches system state (battery,
 * CPU load) and temporarily degrades expensive window effects (blur,
 * shadows) while the system is under pressure.
 */
#ifndef HOPEWM_ADAPTIVE_H
#define HOPEWM_ADAPTIVE_H

void adaptive_init(void);
void adaptive_finish(void);
/* true while effects are degraded (battery / load pressure) */
bool adaptive_is_economy(void);

#endif /* HOPEWM_ADAPTIVE_H */
