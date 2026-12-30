// The basket, rope, arrows, meat, ladders and the fall at $2436.
// ROM $20D4-$2777
#include "pamiec.h"
#include "procedury.h"

#define X(f)		(f_##f[xi])
#define Y(f)		(f_##f[yi])

#define pocisk_trafienie_s0		MEM(0x8D1B)
#define pociski_wskaznik_hi_bajt	MEM(0x8F01)

// Rope and winch
void mama_synchronizuj_czesci(void)	// $23D7  Copy the basket's A coordinate to the other three pieces.
{
	xi = OB_MAMA;
	u8 a = f_a[0];
	f_a[3] = a;			// Fourth piece at $8acc.
	a -= 0x10;
	f_a[2] = a;			// Third piece at $8ab4.
	f_a[1] = (u8)(a + 0x0A);	// Second piece at $8a9c.
}

static void lina_skroc_krok(void)	// $23EC  Shorten the rope by one tile phase every other call.
{
	lina_licznik_polowek++;
	if (lina_licznik_polowek & 1)
		return;
	u16 hl = MEM16(A_lina_wskaznik_kafla);
	u8 *p = ZAPIS(hl);
	if (*p == 0x34)
	{
		*p = 0x10;
		hl--;
	}
	else
		(*p)--;
	MEM(A_lina_wskaznik_kafla) = (u8)hl;
	MEM(A_lina_wskaznik_kafla + 1) = (u8)(hl >> 8);
}

void lina_wydluz_krok(void)		// $2405  Extend the rope every other call. After $37, start the next cell at $34.
{
	lina_licznik_polowek++;
	if (!(lina_licznik_polowek & 1))
		return;
	u16 hl = MEM16(A_lina_wskaznik_kafla);
	u8 *p = ZAPIS(hl);
	if (*p >= 0x37)
	{
		hl++;
		*ZAPIS(hl) = 0x34;
	}
	else
		(*p)++;
	MEM(A_lina_wskaznik_kafla) = (u8)hl;
	MEM(A_lina_wskaznik_kafla + 1) = (u8)(hl >> 8);
}

static void kolowrotek_rysuj(void)	// $23AD  Three 2 by 2 blocks. The winch phase selects the first two patterns.
{
	u8 f = kolowrotek_faza & 3;
	kolowrotek_faza = f;
	u16 de = SLOWOK(26F6, f + f);
	kafle_rysuj_2x2(de, 0x8425);
	kafle_rysuj_2x2(de, 0x8465);
	kafle_rysuj_2x2((kolowrotek_faza & 1) ? 0x270A : 0x270E, 0x84A5);
}

void kolowrotek_faza_wstecz(void)	// $23A1  Count pixels modulo eight and reverse the winch one phase on wrap.
{
	lina_licznik_pikseli = (lina_licznik_pikseli - 1) & 7;
	if (lina_licznik_pikseli)
		return;
	kolowrotek_faza--;
	kolowrotek_rysuj();
}

void winda_ruch(void)			// $2329  Bits 2 and 3 move the basket within $41 through $c0.
{
	if (X(typ) & 4)
	{
		X(a)--;
		if (X(a) < 0x41)
			X(a) = 0x41;
		mama_synchronizuj_czesci();
		u16 hl = MEM16(A_lina_wskaznik_kafla);
		if ((u8)hl == 0xE6 && *ZAPIS(hl) < 0x35)
		{
			u8 k;
			for (k = 0; k < 7; k++)		// $2351  Seven zero bytes at $89e7 prevent shortening the rope.
				if (MEM(0x89E7 + k))
					break;
			if (k == 7)
				return;
		}
		lina_skroc_krok();
		lina_licznik_pikseli = (lina_licznik_pikseli + 1) & 7;
		if (lina_licznik_pikseli)
			return;
		kolowrotek_faza++;
		kolowrotek_rysuj();
		return;
	}
	if (!(X(typ) & 8))
		return;
	X(a)++;
	if (X(a) >= 0xC0)
		X(a) = 0xC0;
	mama_synchronizuj_czesci();
	if ((u8)MEM16(A_lina_wskaznik_kafla) == 0xF6)
	{
		if (!((MEM(0x8343) + MEM(0x8083)) & 0x0F))	// $2387-$239D  The three flags at $8a38 stay clear.
			return;
	}
	lina_wydluz_krok();
	kolowrotek_faza_wstecz();
}

// Animation
void mama_animacja_czesc(void)		// $22E6  Each step supplies an attribute, sprite code and duration.
{
	if (X(anim_licz))
	{
		X(anim_licz)--;
		return;
	}
	u16 hl = MEM16(A_mama_anim_wskaznik);
	const u8 *p = ROMW(hl);
	if (p[0] == 0xFF)			// $230A  The next script pointer follows the end marker.
	{
		MEM(A_mama_anim_wskaznik) = p[1];
		pociski_wskaznik_hi_bajt = p[2];
		hl = MEM16(A_mama_anim_wskaznik);
		p = ROMW(hl);
	}
	X(atr) = p[0];
	X(kod) = p[1];
	X(anim_licz) = p[2];
	hl += 3;
	MEM(A_mama_anim_wskaznik) = (u8)hl;
	pociski_wskaznik_hi_bajt = (u8)(hl >> 8);
}

void mama_animacja_krok(void)		// $22B1  Animate the four parts at $8a80 in steps of $18 until the catch.
{
	if (mama_trafiona)
		return;
	xi = OB_MAMA;
	for (u8 k = 0; k < 4; k++)
	{
		mama_animacja_czesc();
		if (k < 3)
			xi++;
	}
}

// Arrows and meat
static u8 mieso_wczytaj_odcinek_lotu(void)	// $2282  Carry means another flight segment is available.
{
	u8 o = mieso_lot_odcinek;
	mieso_lot_licznik = TABK(2712, o);
	u16 v = SLOWOK(271C, (u8)(o + o));
	mieso_lot_vb = (u8)v;
	MEM(A_mieso_lot_vb + 1) = (u8)(v >> 8);
	v = SLOWOK(2730, (u8)(o + o));
	mieso_lot_va = (u8)v;
	MEM(A_mieso_lot_va + 1) = (u8)(v >> 8);
	o++;
	mieso_lot_odcinek = o;
	if (o != 9)
		return o < 9;
	mieso_lot_odcinek = 8;
	return 0;
}

static void pocisk_usun(void)		// $221E  Clear one 24-byte record.
{
	ob_zeruj(yi, 1);
}

static void mieso_lot(void)		// $2226  Parabolic flight using the tables at $2712, $271c and $2730.
{
	u8 cy = 0;			// SBC uses carry from the segment lookup or the preceding AND.
	if (mieso_lot_licznik == 0)
		cy = mieso_wczytaj_odcinek_lotu();
	u16 de = MEM16(A_mieso_lot_vb);
	u8 hi = (yi != OB_STRZALY);		// Bit 3 of the slot address.
	u16 hl = Y(b_ul) | ((u16)Y(b) << 8);
	if (MEM(0x8D19 + hi) & 1)
		hl += de;
	else
		hl = (u16)(hl - de - cy);
	Y(b_ul) = (u8)hl;
	Y(b) = (u8)(hl >> 8);
	de = MEM16(A_mieso_lot_va);
	hl = Y(a_ul) | ((u16)Y(a) << 8);
	hl += de;
	if ((u8)(hl >> 8) >= 0xE8)
	{
		mieso_lot_licznik = 0;			// $226C  End the throw and return the meat to state 0.
		mieso_lot_odcinek = 0;
		mieso_stan = 0;
		lancuch_trafien = 0;
		mieso_w_locie = 0;
		mieso_wlaczone = 0;
		pocisk_usun();
		return;
	}
	Y(a_ul) = (u8)hl;
	Y(a) = (u8)(hl >> 8);
	mieso_lot_licznik--;
}

void pocisk_krok(void)			// $21CF  Advance the projectile in yi by one tick.
{
	if (Y(typ) & 1)			// Handle a hit.
	{
		if (Y(zawieszony) < 1)
			return;
		if (Y(zawieszony) == 1)
		{
			Y(kod) = 0x1B;
			Y(zawieszony)++;
		}
		Y(a) += 4;
		if (Y(a) < 0xE8)
			return;
		pocisk_usun();
		return;
	}
	if (Y(z18) == 0)
	{
		Y(z18)++;
		zagraj_efekt_01();
	}
	if (Y(aktywny) & 2)
	{
		mieso_lot();
		return;
	}
	u8 hi = (yi != OB_STRZALY);
	if (MEM(0x8D1B + hi))		// Clear the hit flag and release the arrow.
	{
		MEM(0x8D1B + hi) = 0;
		pocisk_usun();
		return;
	}
	u8 b = Y(b);
	if (b < 4)			// Off screen.
	{
		pocisk_usun();
		return;
	}
	Y(b) = (u8)(b - 4);
}

void pociski_aktualizuj_wszystkie(void)	// $2157  Update both projectiles before animation or releasing the trigger lock.
{
	yi = OB_STRZALY;
	u8 a = 2;
	do
	{
		pociski_licznik_petli = a;
		if (Y(aktywny) & 1)
			pocisk_krok();
		yi++;
		a = pociski_licznik_petli - 1;
	} while (a);
	if ((u8)((u8)MEM(A_mama_anim_wskaznik) - 0x0C - 0xC9) != 0)	// Low byte of script A at $26c9.
		mama_animacja_krok();
	else
		strzal_blokada = 0;
}

static void strzal_utworz(void)		// $2184  Launch from xi into the free slot yi.
{
	Y(aktywny) |= 1;
	Y(a) = (u8)(X(a) - 3);
	Y(b) = (u8)(X(b) + 4);
	if (Y(aktywny) & 2)		// Meat.
	{
		Y(kod) = 0x10;
		Y(atr) = 0x40;
		mieso_w_locie = 1;
		ob_zeruj(1, 1);		// $21B6  Clear the held item at $8a98.
	}
	else
	{
		Y(kod) = 0x14;
		Y(atr) = 0x40;
	}
	u16 adr = 0x8D19 + (yi != OB_STRZALY);
	MEM(adr) = 0;			// Meat uses $8d19 and $8d1a. Arrows use $8d1b and $8d1c.
	MEM(adr + 2) = 0;
	mama_animacja_krok();
}

void strzal_obsluga_przycisku(void)	// $210B  Check Fire in bit 4 and apply the trigger lock.
{
	xi = OB_MAMA;
	u8 w = X(typ);
	X(typ) = 0;
	if (!(w & 0x10))
		return;
	if (strzal_blokada)
		return;
	strzal_blokada++;
	yi = OB_STRZALY;
	if (mieso_stan >= 2 && f_aktywny[OB_STRZALY + 1] == 2 && f_aktywny[OB_STRZALY] == 0)
	{
		f_aktywny[OB_STRZALY + 1] = 0;		// Move the meat to the first slot.
		f_aktywny[OB_STRZALY] |= 2;
	}
	for (u8 n = 2; n; n--)
	{
		if (!(Y(aktywny) & 1))
		{
			strzal_utworz();
			return;
		}
		yi++;
	}
}

void pociski_krok_klatki(void)		// $2101  Update the projectiles even during the death sequence.
{
	mieso_automat();
	strzal_obsluga_przycisku();
	pociski_aktualizuj_wszystkie();
}

// Scenery and ladder
void scenografia_animuj(void)		// $2563  Alternate the house and pen tiles every thirteen ticks.
{
	if (faza_bonusu)
		return;
	if (scenografia_odliczanie)
	{
		scenografia_odliczanie--;
		return;
	}
	scenografia_odliczanie = 0x0C;
	MEM(0x8F07)++;
	u8 f = MEM(0x8F07) & 1;
	u16 hl, de;
	if (numer_rundy & 1)
	{
		hl = 0x87BB;
		de = f ? 0x2750 : 0x274C;
	}
	else
	{
		hl = 0x84BB;
		de = f ? 0x2748 : 0x2744;
	}
	hl = kafle_rysuj_2x2(de, hl);
	hl += 0xFFA0;
	kafle_rysuj_2x2(de, hl);
}

static void drabina_rysuj_bloki(u16 wzor, u8 b)	// $2678  Draw B blocks upwards at a stride of -$40.
{
	u16 ix = MEM16(A_drabina_wskaznik_videoram);
	u8 *z = ZAPIS(ix);
	const u8 *p = ROMW(wzor);
	u8 n = b;
	for (; n; n--)
	{
		z[0] = p[0];
		z[1] = p[1];
		z[0x20] = p[2];
		z[0x21] = p[3];
		z -= 0x40;
	}
	if (wilki_atak_wskazniki == 0)		// Omit the 3 by 3 cap while a wolf attacks.
	{
		u16 hl = kafle_rysuj_3x3((drabina_faza & 1) ? 0x275E : 0x2754, (u16)(ix - ((u16)b << 6) - 0x21));
		*ZAPIS(hl) = 0x10;
	}
	drabina_faza++;
}

void faza_logika_klatki(void)		// $25A6  Alternate the boulder and ladder phases.
{
	if (!(numer_rundy & 1))
	{
		skala_wejscie_fazy_parzystej();
		return;
	}
	drabina_licznik_klatek--;
	if (drabina_licznik_klatek)
		return;
	drabina_licznik_klatek = 0x10;
	u8 c = wilki_na_klifie;
	if (c == 0)
		return;
	u8 b;
	if (wilki_atak_wskazniki)		// $2635  Recolour the ladder during an attack.
	{
		u16 wzor = (drabina_faza & 1) ? 0x2774 : 0x2770;
		u16 iy = MEM16(A_drabina_wskaznik_videoram);
		iy -= 0x0400;			// Subtract four from IYH to reach colour RAM.
		b = 7;
		if (*ZAPIS(iy) != 0x80)
		{
			for (u8 n = 7; n; n--)
			{
				u8 *z = ZAPIS(iy);
				z[0] = 0x80;
				z[1] = 0x80;
				iy -= 0x40;
			}
			zagraj_efekt_14();
		}
		drabina_rysuj_bloki(wzor, b);
		return;
	}
	if (c == drabina_wysokosc || drabina_przyrost_flaga)
	{
		if (drabina_przyrost_flaga && (u8)MEM16(A_drabina_wskaznik_videoram) == 0xA3)	// Ladder complete.
		{
			drabina_przyrost_flaga = 0;
			blokada_ikony_stosu = 0;
		}
	}
	else
	{
		drabina_wysokosc++;
		drabina_przyrost_flaga = 1;
		MEM(A_drabina_wskaznik_videoram) = 0xE3;		// Bottom tile at $86e3.
		MEM(A_drabina_wskaznik_videoram + 1) = 0x86;
	}
	b = drabina_wysokosc;
	if (b >= 7)
	{
		if ((u8)MEM16(A_drabina_wskaznik_videoram) == 0xC3)
			drabina_gotowa = 1;
		b = 7;
	}
	if (drabina_przyrost_flaga == 0)
	{
		drabina_rysuj_bloki((drabina_faza & 1) ? 0x276C : 0x2768, b);
		return;
	}
	drabina_licznik_klatek = 0x1C;		// Grow every 28 ticks.
	u16 ix = MEM16(A_drabina_wskaznik_videoram) + 0xFFE0;
	MEM(A_drabina_wskaznik_videoram) = (u8)ix;
	MEM(A_drabina_wskaznik_videoram + 1) = (u8)(ix >> 8);
	u16 wzor = (MEM(0x8F0A) & 1) ? 0x276C : 0x2768;
	u8 *z = ZAPIS(ix);
	z[0x40] = 0x10;
	z[0x41] = 0x10;
	zagraj_efekt_0e();
	zagraj_efekt_0c();
	drabina_rysuj_bloki(wzor, b);
}

// Round reset and sprite codes
u8 runda_zeruj_stan(u8 e)		// $2527  Return the fill byte in A.
{
	kolejka_wstaw(0x08, e);
	u8 a = 0;
	if (wilki_na_klifie >= 7)
	{
		a = zabezp_atrakcja_suma_zla;
		wilki_na_klifie = 4;
		drabina_wysokosc = 4;
		wypelnij_bajtami(a, 0x20, 0x8920);	// The fill covers $8934, overwriting the initial ladder height of 4.
	}
	wypelnij_bajtami(a, 0x4F, A_mama_anim_wskaznik);
	wypelnij_bajtami(a, 0x04, 0x8F57);
	wypelnij_bajtami(a, 0x03, 0x8D30);
	ram_8A82 = a;
	obiekty_pociski_gracza = a;
	ram_8CA8 = a;
	licznik_trafien_bonusu = a;
	blokada_ikony_stosu = a;
	return a;
}

void mama_ustaw_sprajty_petla(u8 b, u16 de, u16 hl)	// $2514  Load B sprite codes, stepping IX by DE and HL by one.
{
	const u8 *p = ROMW(hl);
	s8 krok = (de == 0x0018) ? 1 : -1;	// DE is either +$18 or -$18.
	for (u8 k = 0; k < b; k++)
	{
		X(kod) = p[k];
		xi += krok;
	}
	// $251D-$2524  Both arcade checksum flags stay clear.
}

void mama_ustaw_cztery_sprajty(u16 hl)	// $250F  Read four consecutive sprite codes at HL.
{
	mama_ustaw_sprajty_petla(4, 0x0018, hl);
}

// Death sequence ($2436)
static void zgon_stan0(void)		// $2442
{
	X(licznik) = 0x10;
	X(stan)++;
	for (u8 p = 0; p < 24; p++)	// Copy the full record to $8a98.
		f_ob[p][1] = f_ob[p][0];
	X(a) -= 0x10;
	mama_ustaw_cztery_sprajty(0x26BD);
	if (mama_schwytana_stan == 0)
		zagraj_utwor_14();
}

static void zgon_stan1(void)		// $2473
{
	X(licznik)--;
	if (X(licznik))
		return;
	X(licznik) = 0x10;
	X(stan)++;
	X(a) += 0x10;
	f_b[1] = 0;			// IX + 30.
	mama_ustaw_cztery_sprajty(0x26C1);
}

static void zgon_stan2(void)		// $2497
{
	X(licznik)--;
	if (X(licznik))
		return;
	X(stan)++;
	mama_ustaw_cztery_sprajty(0x26C5);
	xi = OB_MAMA;
	X(a) += 4;
	X(b) -= 6;
}

static void zgon_stan3(void)		// $24B9  Fall.
{
	X(b_ul)++;
	if (!(X(b_ul) & 1))
		X(b)--;
	X(a) += 2;
	if (X(a) < 0xDC)
		return;
	zagraj_stop15_efekt_10();
	X(licznik) = 2;
	X(stan)++;
}

static void zgon_stan4(void)		// $24DB  Impact.
{
	X(licznik)--;
	if (X(licznik))
		return;
	X(a) += 4;
	X(b) -= 8;
	X(kod) = 0x1A;
	X(licznik) = 0x30;
	X(stan)++;
}

static void zgon_stan5(void)		// $24FB  End the animation.
{
	X(licznik)--;
	if (X(licznik))
		return;
	if (akumulator_monet1)
		akumulator_monet1 = 7;
	else
		podstan_gry = 7;		// Lose one life.
}

static void mama_zgon_automat(void)		// $241E  Update shots, level and wolves before dispatching on the low three state bits.
{
	pociski_krok_klatki();
	faza_logika_klatki();
	wilki_atak_koordynator();
	xi = OB_MAMA;
	switch (X(stan) & 7)
	{
	case 0:
		zgon_stan0();
		break;
	case 1:
		zgon_stan1();
		break;
	case 2:
		zgon_stan2();
		break;
	case 3:
		zgon_stan3();
		break;
	case 4:
		zgon_stan4();
		break;
	case 5:
		zgon_stan5();
		break;
	}
}

u8 mama_krok_klatki(void)		// $20D4  Advance the player in both regular and bonus rounds.
{
	u8 zabrana;
	if (faza_bonusu == 0)
		zabrana = mama_trafiona;
	else
	{
		mama_trafiona = 0;		// Normal hits are harmless during the bonus and its introduction.
		zabrana = 0;			// $20E0-$20E5  Flags at $8df8 and $8df9 stay clear.
	}
	if (zabrana)
	{
		mama_zgon_automat();
		return 0;
	}
	xi = OB_MAMA;
	winda_ruch();
	pociski_krok_klatki();
	scenografia_animuj();
	faza_logika_klatki();
	wilki_atak_koordynator();
	return 0;
}
