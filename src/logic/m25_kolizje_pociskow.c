// Arrow and meat collisions, enemy shots and wolf reactions.
// ROM $5AE4-$64FA
#include "pamiec.h"
#include "procedury.h"

// End each search at the next pool. This keeps the first shot out of the balloon list ($615b) and
// includes the last wolf ($61b4).
#define KONIEC_BALONOW_MIESO OB_POCISKI
#define KONIEC_WILKOW_WARIANT OB_BALONY

#define OB(f, i)	(f_##f[i])

// Byte names for the hit flags
#define pocisk_trafienie_mieso_s0	MEM(0x8D19)
#define pocisk_trafienie_mieso_s1	MEM(0x8D1A)
#define pocisk_trafienie_s0		MEM(0x8D1B)
#define pocisk_wskaznik_tmp_lo		MEM(0x8D65)
#define pocisk_wskaznik_tmp_hi		MEM(0x8D66)

// Each sprite at $8840 has four bytes. Read offsets 0 and 2 for position. Slot 0 holds the basket
// and slots 2 and 3 hold player shots.
#define SPR_X(k)	TABR(0x8840, k)
#define SPR_Y(k)	TABR(0x8842, k)
#define SPR_MAMA	0x00
#define SPR_STRZALY	0x08
#define SPR_WILKI	0x10
#define SPR_BALONY	0x28
#define SPR_POCISKI	0x3C
#define SPR_SPECJALNE	0x48
#define SPR_RZUCANE	0x4C
#define SPR_CZESC_MAMY	0x5C

static __zeropage u8 sl;		// Arrow index 0 or 1.
static __zeropage u8 sx, sy8;	// Sprite X and Y + 8.
static u8 strz_x[2], strz_y8[2];	// Cache both positions once per tick. Collision code never writes the sprite buffer.
static __zeropage u8 kor_cel;		// X correction for balloons and targets at $8c30.
static __zeropage u8 kor_wilk;		// X correction for wolves.
static __zeropage u8 kor_pocisk;		// X correction for shots and bonus targets.
static __zeropage u8 fx, fy, lx, ly;	// Window for the quick rejection test.
static u8 dzw;			// Sound command.
static u8 kol_d, kol_e;		// RST $38 arguments.
static u16 wsk;			// DE after a table lookup.

#define USTAW_ANIM(i, adr)	{ OB(anim_lo, i) = (u8)((adr) & 0xFF); OB(anim_hi, i) = (u8)((adr) >> 8); OB(anim_licz, i) = 0; }	// $381E, $5C75
// The Z80 subtracts bytes and negates on borrow. A wrapping distance test can admit extra
// candidates near the edges. The exact test follows.
#define DALEKO(p, q, w)	((u8)((p) - (q) + ((w) - 1)) > 2 * ((w) - 1))
#define ROZNICA(r, p, q)	{ r = (u8)((p) - (q)); if ((p) < (q)) r = (u8)(0 - r); }

// Reject a whole group only if none of its positions lies inside the shot window. This first pass
// ignores object states.
#define SITO_OKNO(kor, w, h)	fx = (u8)(sx - (kor) + ((w) - 1)); lx = 2 * (w) - 1; fy = (u8)(sy8 - 8 + ((h) - 1)); ly = 2 * (h) - 1;
#define SITO(s)		((u8)(fx - MEM(0x8840 + 4 * (s))) < lx && (u8)(fy - MEM(0x8842 + 4 * (s))) < ly)
#define SITO_X(s, e, w)	((u8)(MEM(0x8840 + 4 * (s)) - (e) + ((w) - 1)) < 2 * (w) - 1)

void anim_ustaw_obiekt_iy(u16 de)		// $5C75  Set the animation at DE and restart the record timer.
{
	USTAW_ANIM(yi, de)
}

static inline void strzala_wybierz(void)	// Select the arrow at $8848 or $884c.
{
	sx = strz_x[sl];
	sy8 = strz_y8[sl];
}

static inline void strzaly_odczytaj(void)
{
	strz_x[0] = MEM(0x8848);
	strz_y8[0] = (u8)(MEM(0x884A) + 8);
	strz_x[1] = MEM(0x884C);
	strz_y8[1] = (u8)(MEM(0x884E) + 8);
}

static void strzala_flaga_trafienia(void)	// $8D1B  Mark one of the two arrow hit flags.
{
	if (sl)
		trafienie_strzaly_slot1 = 1;
	else
		pocisk_trafienie_s0 = 1;
}

static void wilk_trafiony(void)			// The wolf in yi was hit. The caller ends its search.
{
	if (OB(aktywny, yi) & 1)
	{
		if (!(numer_rundy & 1) && pocisk_typ_biezacy == 3)
		{
			// $6151  Detach the balloon with the matching pair ID.
			u8 id = OB(z20, yi);
			for (u8 j = OB_BALONY; j < KONIEC_BALONOW_MIESO; j++)
				if (OB(z20, j) == id)
				{
					OB(flagi, j) = 1;		// $6190  Release the balloon.
					OB(pred_minus, j) = 0xD0;
					break;
				}
		}
		OB(aktywny, yi) = 0;			// $6166  Kill the wolf.
		OB(zawieszony, yi) = 1;
		OB(stan, yi) = 8;
		OB(z22, yi) = 7;
		OB(z23, yi) = 5;			// $6176
		OB(z20, yi) = 0;
		OB(z19, yi) = 0;
		if (pocisk_typ_biezacy == 3)
		{
			dzw = 0x08;
			dzwiek_kolejka_wstaw_gra(dzw);
		}
		else
		{
			dzw = 0x05;
			dzwiek_kolejka_wstaw(dzw);
		}
	}
	pocisk_typ_biezacy = 0;				// $618A  Finish the hit.
}

static u8 balon_trafiony(void)			// xi selects the balloon. Return 1 to stop, or 2 if there was no matching wolf.
{
	strzala_flaga_trafienia();
	OB(aktywny, xi) = 0;				// $619F  Set the burst state with DE=$0404.
	OB(zawieszony, xi) = 1;
	OB(stan, xi) = 8;
	OB(z18, xi) = 0xFF;
	OB(z22, xi) = 4;
	OB(z23, xi) = 4;
	u8 id = OB(z20, xi);				// $611F  Look up the wolf by pair ID.
	for (yi = OB_WILKI; yi < OB_WILKI + 6; yi++)
		if (OB(z20, yi) == id)
		{
			wilk_trafiony();
			return 1;
		}
	if (pocisk_typ_biezacy != 3)
	{
		dzw = 0x05;
		dzwiek_kolejka_wstaw(dzw);
	}
	// $6133-$613C  Each new shot must reload its own position. An unsuccessful wolf search leaves
	// IY at $8b70.
	return 2;
}

static void strzala_usun_po_trafieniu(void)	// $6274  Release all 24 bytes of the arrow and play effect 5.
{
	u8 p = OB_STRZALY + sl;
	ob_zeruj(p, 1);
	dzw = 0x05;
	dzwiek_kolejka_wstaw(dzw);
}

static void wilk_po_id_balonu(void)		// $6248  Search six wolf slots by balloon ID. A miss reaches $8b70 ($62da).
{
	u8 id = OB(z20, xi);
	for (yi = OB_WILKI; yi < OB_WILKI + 6; yi++)
		if (OB(z20, yi) == id)
			break;
}

// Player shots against special objects at $8c30
static void strzala_vs_kule_c30(void)		// $5E98
{
	u8 p = OB_STRZALY + sl, k = SPR_SPECJALNE, d, e, r;
	if (!(OB(aktywny, p) & 1))
		return;
	pocisk_wskaznik_tmp_lo = ob_adr_lo[p];
	pocisk_wskaznik_tmp_hi = ob_adr_hi[p];
	SITO_OKNO(kor_cel, 0x0A, 0x09)
	if (!SITO(18) && !SITO(19) && !SITO(20) && !SITO(21))
		return;
	if (!(OB(aktywny, p) & 2))
	{
		for (xi = OB_SPECJALNE; xi < OB_SPECJALNE + 4; xi++, k += 4)	// $5EBD  Arrow.
		{
			if (!OB(aktywny, xi) || OB(stan, xi) >= 4)
				continue;
			e = (u8)(SPR_X(k) + kor_cel);
			if (DALEKO(sx, e, 0x0A))
				continue;
			d = (u8)(SPR_Y(k) + 8);			// $5F53  Adjust the target position.
			if (d >= 0xE0)
				continue;
			ROZNICA(r, sx, e);
			if (r >= 0x0A)
				continue;
			ROZNICA(r, sy8, d);
			if (r >= 0x09)
				continue;
			OB(aktywny, xi) = 0;
			OB(zawieszony, xi) = 1;
			OB(stan, xi) = 8;
			if (!(OB(typ, p) & 1))
			{
				for (u8 q = 0; q < 23; q++)	// $5EFC  Clear the first 23 bytes.
					f_ob[q][p] = 0;
			}
			dzw = 0x05;
			dzwiek_kolejka_wstaw(dzw);
			return;
		}
		return;
	}
	for (xi = OB_SPECJALNE; xi < OB_SPECJALNE + 4; xi++, k += 4)		// $5F11  Meat.
	{
		if (!OB(aktywny, xi) || OB(aktywny, xi) == 3)
			continue;
		d = (u8)(SPR_Y(k) + 8);
		if (d >= 0xE0)
			continue;
		e = (u8)(SPR_X(k) + kor_cel);
		ROZNICA(r, sx, e);
		if (r >= 0x07)
			continue;
		ROZNICA(r, sy8, d);
		if (r >= 0x06)
			continue;
		OB(aktywny, xi) = 3;
		if (sl)
			pocisk_trafienie_mieso_s1 = 1;
		else
			pocisk_trafienie_mieso_s0 = 1;
		dzw = 0x05;
		dzwiek_kolejka_wstaw(dzw);
		return;
	}
}

// Player shots against wolves
static u8 strzala_vs_wilki(void)		// $5F83
{
	u8 p = OB_STRZALY + sl, c = OB(aktywny, p), k = SPR_WILKI, d, e, r;
	if (!c)
		return 0;
	pocisk_typ_biezacy = c;
	if (c == 3)
	{
		SITO_OKNO(kor_wilk, 0x10, 0x12)
	}
	else
	{
		SITO_OKNO(kor_wilk, 0x08, 0x08)
	}
	if (!SITO(4) && !SITO(5) && !SITO(6) && !SITO(7) && !SITO(8) && !SITO(9))
		return 0;
	for (xi = OB_WILKI; xi < OB_WILKI + 6; xi++, k += 4)
	{
		if (!OB(aktywny, xi) || OB(stan, xi) != 5)
			continue;
		e = (u8)(SPR_X(k) + kor_wilk);
		if (DALEKO(sx, e, 0x10))
			continue;
		d = (u8)(SPR_Y(k) + 8);
		ROZNICA(r, sx, e);
		if (c == 3)
		{
			if (r >= 0x10)
				continue;
			ROZNICA(r, sy8, d);
			if (r >= 0x12)
				continue;
			yi = xi;			// $6025  Wolf hit by meat.
			lancuch_trafien++;
			wilk_trafiony();
			return 1;
		}
		if (r >= 0x08)
			continue;
		ROZNICA(r, sy8, d);
		if (r >= 0x08)
			continue;
		OB(zawieszony, p) = 1;			// $600B  The wolf stopped the arrow.
		OB(typ, p) = 1;
		dzw = 0x09;
		dzwiek_kolejka_wstaw(dzw);
		return 1;
	}
	return 0;
}

// Player shots against balloons
static u8 strzala_vs_balony(void)		// $6048
{
	u8 p = OB_STRZALY + sl, t = OB(aktywny, p), k = SPR_BALONY, d, e, rx, ry, wariant, dx;
	if (!t || t == 3)
		return 0;
	pocisk_typ_biezacy = t;			// $605D
	SITO_OKNO(kor_cel, 0x09, 0x08)
	if (!SITO(10) && !SITO(11) && !SITO(12) && !SITO(13) && !SITO(14))
		return 0;
	for (xi = OB_BALONY; xi < OB_BALONY + 5; xi++, k += 4)
	{
		if (!OB(aktywny, xi) || OB(stan, xi) != 5)
			continue;
		e = (u8)(SPR_X(k) + kor_cel);
		if (DALEKO(sx, e, 0x09))		// Test the largest window before looking up the wolf. The lookup changes no object data.
			continue;
		wariant = 0;
		if (numer_rundy & 1)			// $61B4  Choose a variant from the matching wolf.
		{
			u8 id = OB(z20, xi);
			for (yi = OB_WILKI; yi < KONIEC_WILKOW_WARIANT; yi++)
				if (OB(z20, yi) == id)
				{
					if (!OB(spec, yi))
						wariant = OB(z22, yi) & 0xF0;
					break;
				}
		}
		d = (u8)(SPR_Y(k) + 8);
		ROZNICA(rx, sx, e);
		ROZNICA(ry, sy8, d);
		if (wariant == 0)			// $6080  Standard window of 9 by 8.
		{
			if (rx >= 0x09 || ry >= 0x08)
				continue;
			wilk_po_id_balonu();		// $60B3
			if (yi < OB_WILKI + 6 && (OB(z22, yi) & 2) && pocisk_typ_biezacy != 3)
			{
				OB(zawieszony, p) = 1;	// $60FF  Arrow stopped.
				OB(typ, p) = 1;
				dzw = 0x09;
				dzwiek_kolejka_wstaw(dzw);
				return 1;
			}
			return balon_trafiony();
		}
		if (wariant == 0x50 || wariant == 0xD0)	// Window of 6 by 7.
		{
			if (rx >= 0x06 || ry >= 0x07)
				continue;
			if (wariant == 0x50)
				return balon_trafiony();
			USTAW_ANIM(xi, 0x6349)
			dx = TABK(6360, (numer_rundy & 7) >> 1);
			OB(pred_minus, xi) += dx;
			wilk_po_id_balonu();
			OB(pred_minus, yi) += dx;
			OB(z22, yi) |= 0x20;
			USTAW_ANIM(yi, 0x634F)
			strzala_usun_po_trafieniu();
			return 1;
		}
		if (wariant == 0xF0)			// Window of 5 by 5.
		{
			if (rx >= 0x05 || ry >= 0x05)
				continue;
			return balon_trafiony();
		}
		if (rx >= 0x09 || ry >= 0x08)		// $61FC  First hit on a resistant wolf.
			continue;
		USTAW_ANIM(xi, 0x6343)
		dx = TABK(6358, (numer_rundy & 7) >> 1);
		OB(pred_minus, xi) += dx;
		wilk_po_id_balonu();
		OB(pred_minus, yi) += dx;
		OB(z22, yi) |= 0x10;
		strzala_usun_po_trafieniu();
		return 1;
	}
	return 0;
}

// Player shots against enemy shots
static u8 strzala_vs_pociski(void)		// $6381
{
	u8 k = SPR_POCISKI, d, e, r;
	SITO_OKNO(kor_pocisk, 0x06, 0x06)
	if (!SITO(15) && !SITO(16) && !SITO(17))
		return 0;
	for (xi = OB_POCISKI; xi < OB_POCISKI + 3; xi++, k += 4)
	{
		if (!OB(aktywny, xi))
			continue;
		e = (u8)(SPR_X(k) + kor_pocisk);
		if (DALEKO(sx, e, 0x06))
			continue;
		d = (u8)(SPR_Y(k) + 8);
		ROZNICA(r, sx, e);
		if (r >= 0x06)
			continue;
		ROZNICA(r, sy8, d);
		if (r >= 0x06)
			continue;
		OB(aktywny, xi) = 0;
		OB(zawieszony, xi) = 1;
		OB(stan, xi) = 2;
		OB(licznik, xi) = 0x28;
		strzala_flaga_trafienia();
		USTAW_ANIM(xi, 0x63FB)
		dzw = 0x07;
		dzwiek_kolejka_wstaw_gra(dzw);
		kol_d = 0x03;				// Award $15 through event 3.
		kol_e = 0x15;
		kolejka_wstaw(kol_d, kol_e);
		return 1;
	}
	return 0;
}

// Enemy shots against the basket
static void mama_vs_pociski(void)		// $5DF7
{
	u8 k = SPR_POCISKI, d, e, r, a;
	if (mama_trafiona || (wilki_atak_stan | mama_schwytana_stan))
		return;
	if (odwroc_ekran_flaga)
	{
		e = (u8)(SPR_X(SPR_MAMA) + 0x09);
		d = SPR_Y(SPR_MAMA);
	}
	else
	{
		e = (u8)(SPR_X(SPR_MAMA) + 0xF7);
		d = (u8)(SPR_Y(SPR_MAMA) + 0x10);
	}
	if (!SITO_X(15, e, 0x02) && !SITO_X(16, e, 0x02) && !SITO_X(17, e, 0x02))
		return;
	for (xi = OB_POCISKI; xi < OB_POCISKI + 3; xi++, k += 4)
	{
		a = OB(aktywny, xi);
		if (!a || a == 5)
			continue;
		a = SPR_X(k);
		if (DALEKO(a, e, 0x02))
			continue;
		ROZNICA(r, a, e);
		if (r >= 0x02)
			continue;
		a = (u8)(SPR_Y(k) + 8);
		ROZNICA(r, a, d);
		if (r >= 0x09)
			continue;
		mama_trafiona = 1;
		USTAW_ANIM(xi, 0x40B4)
		OB(licznik, xi) = 0x0A;
		OB(aktywny, xi) = 0;
		OB(zawieszony, xi) = 1;
		OB(stan, xi) = 2;
		dzw = 0x0D;
		dzwiek_kolejka_wstaw_gra(dzw);
		return;					// Stop after the first hit.
	}
}

// Enemy shots against the basket piece at $889c
static void pociski_odbicie_od_czesci_mamy(void)	// $5D4D
{
	u8 k = SPR_POCISKI, d, e, r, a;
	if (odwroc_ekran_flaga)
	{
		e = (u8)(SPR_X(SPR_CZESC_MAMY) + 0xFC);
		d = SPR_Y(SPR_CZESC_MAMY);
	}
	else
	{
		e = (u8)(SPR_X(SPR_CZESC_MAMY) + 0x05);
		d = (u8)(SPR_Y(SPR_CZESC_MAMY) + 0x10);
	}
	if (!SITO_X(15, e, 0x04) && !SITO_X(16, e, 0x04) && !SITO_X(17, e, 0x04))
		return;
	for (xi = OB_POCISKI; xi < OB_POCISKI + 3; xi++, k += 4)
	{
		a = OB(aktywny, xi);
		if (!a || a == 5)
			continue;
		a = SPR_X(k);
		if (DALEKO(a, e, 0x04))
			continue;
		ROZNICA(r, a, e);
		if (r >= 0x04)
			continue;
		a = (u8)(SPR_Y(k) + 8);
		ROZNICA(r, a, d);
		if (r < 0x09 || r >= 0x0F)
			continue;
		OB(aktywny, xi) = 0;
		OB(zawieszony, xi) = 1;
		OB(stan, xi) = 0x0C;
		OB(typ, xi) = 1;
		OB(z19, xi) = 0x5D;			// Trajectory at $5dc2.
		OB(z18, xi) = 0xC2;
		dzw = 0x11;
		dzwiek_kolejka_wstaw_gra(dzw);
		return;
	}
}

// Wolf reaction to a passing arrow
static u8 wilk_reakcja_na_strzale(void)		// xi selects the wolf.
{
	u8 a, r;
	if (!(OB(spec, xi) & 1) && (numer_rundy & 1))
		return 0;
	if (!(OB(aktywny, xi) & 1) || !(OB(z22, xi) & 1) || OB(stan, xi) != 5)
		return 0;
	u8 wb = (u8)((OB(b, xi) << 3) | (OB(b_ul, xi) >> 5));	// High byte of the fixed-point B coordinate multiplied by eight.
	if (odwroc_ekran_flaga)
		wb += 0x10;
	else
		wb += 0x08;
	for (yi = OB_STRZALY; yi < OB_STRZALY + 2; yi++)
	{
		if ((OB(aktywny, yi) & 3) != 1)
			continue;
		a = OB(b, yi);
		if (DALEKO(wb, a, 0x10))
			continue;
		ROZNICA(r, wb, a);
		if (r >= 0x10)
			continue;
		a = (u8)((OB(a, xi) << 3) | (OB(a_ul, xi) >> 5));
		if (numer_rundy & 1)
			a -= 0x16;
		else
			a -= 0x12;
		ROZNICA(r, a, OB(a, yi));
		if (r >= 0x09)
			continue;
		if (OB(typ, xi) & 2)
			USTAW_ANIM(xi, 0x5C89)
		else
			USTAW_ANIM(xi, 0x5C80)
		OB(z18, xi) = 0x10;
		OB(z22, xi) = 2;
		a = OB(z20, xi);
		for (yi = OB_BALONY; yi < OB_BALONY + 5; yi++)
			if (OB(z20, yi) == a)
			{
				wsk = SLOWOK(5C92, (u8)((OB(typ, xi) & 0xF0) >> 3));	// $5C54  Change the balloon animation.
				if (OB(spec, yi) & 1)
					wsk = 0x5CF9;
				OB(z22, yi) = 2;
				OB(anim_lo, yi) = (u8)wsk;
				OB(anim_hi, yi) = (u8)(wsk >> 8);
				OB(anim_licz, yi) = 0;
				break;
			}
		return 1;
	}
	return 0;
}

// Ignore inactive arrows. Reject distant wolves on the B axis, allowing for the fractional byte.
static __zeropage u8 rc0, rc1;
#define REAKCJA_BLISKO	((u8)(w8 - rc0) < 38 || (u8)(w8 - rc1) < 38)
static void wilki_reakcje(void)			// $5B86  Check for approaching arrows.
{
	u8 k0 = (OB(aktywny, OB_STRZALY) & 3) == 1, k1 = (OB(aktywny, OB_STRZALY + 1) & 3) == 1, w8;
	if (!(k0 | k1))
		return;
	u8 p = odwroc_ekran_flaga ? 0x10 + 22 : 0x08 + 22;
	rc0 = OB(b, OB_STRZALY) - p;
	rc1 = OB(b, OB_STRZALY + 1) - p;
	if (!k0)
		rc0 = rc1;
	if (!k1)
		rc1 = rc0;
#ifndef HOST
#pragma unroll(full)
#endif
	for (u8 i = OB_WILKI; i < OB_WILKI + 6; i++)
	{
		if (!(OB(z22, i) & 1))			// Reject before calling the state routine.
			continue;
		w8 = OB(b, i) << 3;
		if (REAKCJA_BLISKO)
		{
			xi = i;
			if (wilk_reakcja_na_strzale())
				break;
		}
	}
}

// Bonus targets at $8c48 or $8be8
static u8 strzala_vs_cele(void)			// $6435
{
	u8 k = SPR_RZUCANE, d, e, r;
	xi = OB_RZUCANE;
	SITO_OKNO(kor_pocisk, 0x07, 0x07)
	if (!faza_bonusu)
	{
		if (!SITO(19) && !SITO(20) && !SITO(21))
			return 0;
	}
	else
	{
		if (!SITO(15) && !SITO(16) && !SITO(17))
			return 0;
		k = SPR_POCISKI;
		xi = OB_POCISKI;
	}
	for (u8 n = 3; n; n--, xi++, k += 4)
	{
		if (!OB(aktywny, xi))
			continue;
		e = (u8)(SPR_X(k) + kor_pocisk);
		if (DALEKO(sx, e, 0x07))
			continue;
		d = (u8)(SPR_Y(k) + 8);
		ROZNICA(r, sx, e);
		if (r >= 0x07)
			continue;
		ROZNICA(r, sy8, d);
		if (r >= 0x07)
			continue;
		OB(aktywny, xi) = 0;
		OB(zawieszony, xi) = 1;
		OB(stan, xi) = 2;
		OB(licznik, xi) = 0x20;
		strzala_flaga_trafienia();
		USTAW_ANIM(xi, 0x64DF)
		dzw = 0x06;
		dzwiek_kolejka_wstaw_gra(dzw);
		if (!faza_bonusu)
		{
			kol_d = 0x03;
			kol_e = 0x15;
			kolejka_wstaw(kol_d, kol_e);
		}
		licznik_trafien_bonusu++;
		// $64B8-$64CD  Arcade checksum from $0bc2.
		return 1;
	}
	return 0;
}

void strzaly_vs_cele(void)			// $6404  Stop after one hit in a bonus or the even phase.
{
	if (!faza_bonusu && (numer_rundy & 1))
		return;
	kor_pocisk = odwroc_ekran_flaga ? 0x05 : 0xFE;
	strzaly_odczytaj();
	for (sl = 0; sl < 2; sl++)
	{
		// A released slot can still have a sprite in the buffer.
		if (!OB(aktywny, OB_STRZALY + sl))
			continue;
		strzala_wybierz();
		if (strzala_vs_cele())
			break;
	}
}

// Count down wolf reactions
#ifndef HOST
__noinline
#endif
static void wilk_zanik_reakcji(u8 i)
{
	u8 a;
	if (!(OB(spec, i) & 1) && (numer_rundy & 1))
		return;
	if (!(OB(aktywny, i) & 1))
		return;
	if (--OB(z18, i))
		return;
	a = OB(z19, i) & 3;
	if (a)
	{
		OB(z19, i) = a - 1;
		OB(z22, i) = 1;
	}
	else
		OB(z22, i) = 0;
}

static void wilki_zanik_reakcji(void)		// $5D0B
{
#ifndef HOST
#pragma unroll(full)
#endif
	for (u8 i = OB_WILKI; i < OB_WILKI + 6; i++)
		if (OB(z22, i) & 2)			// Reject the rare case first.
			wilk_zanik_reakcji(i);
	xi = OB_WILKI + 6;
}

// Launch a pack's shots
static void wilki_rzut_grupy(void)		// $5B2C
{
	if (!wilk_grupa_aktywna || fala_wilki_wstawione)
		return;
	if (!mieso_w_locie)
	{
		u8 c = 0x13, i;
		if (numer_rundy & 1)
			c = 0x0B;
		for (i = OB_WILKI; i < OB_WILKI + 6; i++)
			if (OB(a, i) == c)
				break;
		if (i == OB_WILKI + 6)
			return;
	}
	for (xi = OB_WILKI; xi < OB_WILKI + 6; xi++)	// $5B57  All wolves.
		if (OB(stan, xi) == 5 && (OB(typ, xi) & 4) && OB(b, xi) < 0x11)
			wilk_wystrzel_pocisk();
	wilk_grupa_aktywna = 0;
	mieso_wyzwolone = 0;
}

// Collision pass
#ifndef HOST
// When a frame runs long, skip alternate checks for wolves, balloons and bonus targets. At four
// pixels per tick an arrow cannot cross a 13-pixel window in two ticks. Rocks have a narrower
// window and are checked every tick.
static u8 strzaly_pomin;
#endif
void kolizje_krok(void)				// $5AE4
{
#ifndef HOST
	strzaly_pomin = tlok & (strzaly_pomin ^ 1);
#endif
	strzaly_odczytaj();
	if (odwroc_ekran_flaga)
	{
		kor_cel = 0x06;
		kor_wilk = 0x06;
		kor_pocisk = 0x05;
	}
	else
	{
		kor_cel = 0xFE;
		kor_wilk = 0xFB;
		kor_pocisk = 0xFE;
	}
	if (numer_rundy & 1)				// $5E78  Shots against the special pool.
		for (sl = 0; sl < 2; sl++)
		{
			if (!OB(aktywny, OB_STRZALY + sl))	// Empty slot.
				continue;
			strzala_wybierz();
			strzala_vs_kule_c30();
		}
#ifndef HOST
	if (!strzaly_pomin)
	{
#endif
	for (sl = 0; sl < 2; sl++)			// $5F6A  Shots against wolves.
	{
		if (!OB(aktywny, OB_STRZALY + sl))
			continue;
		strzala_wybierz();
		if (strzala_vs_wilki())
			break;
	}
	for (sl = 0; sl < 2; sl++)			// $602F  Shots against balloons.
	{
		u8 w;
		if (!OB(aktywny, OB_STRZALY + sl))
			continue;
		strzala_wybierz();
		w = strzala_vs_balony();
		if (w == 1)
			break;
	}
#ifndef HOST
	}
#endif
	if (f_aktywny[OB_POCISKI] | f_aktywny[OB_POCISKI + 1] | f_aktywny[OB_POCISKI + 2])
	{
		for (sl = 0; sl < 2; sl++)			// $6368  Shots against enemy projectiles.
		{
			// Ignore stale sprites in released slots.
			if (!OB(aktywny, OB_STRZALY + sl))
				continue;
			strzala_wybierz();
			if (strzala_vs_pociski())
				break;
		}
		mama_vs_pociski();				// $5DF7
		pociski_odbicie_od_czesci_mamy();		// $5D4D
	}
	wilki_reakcje();
#ifndef HOST
	if (!strzaly_pomin)
#endif
	strzaly_vs_cele();				// $6404
	wilki_zanik_reakcji();				// $5D0B
	wilki_rzut_grupy();				// $5B2C
}

void przerywnik_a_krok(void)			// $64E2  Even phase intermission.
{
	scenografia_animuj_przerywnik();
	xi = OB_RZUCANE + 2;				// IX points to $8c78.
	przerywnik_a_swinki_automat();
	xi = OB_WILKI;					// IX points to $8ae0.
	yi = OB_RZUCANE + 2;				// IY points to $8c78.
	przerywnik_a_wilki_krok();
	przerywnik_a_oh_boy_automat();
}
