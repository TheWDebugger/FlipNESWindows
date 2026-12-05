// Included by nes_core.cpp after core_gmap2.inl: the second batch of generic-engine mappers (slot rebuild gUpd3, writes gWr3, low reads gRd3).
namespace nes {

static void gUpd3() {
    Gs& g = gs; int* r = g.r;
    switch (mapper) {
    case 28: {                                           // Action 53: r0 CHR, r1 inner PRG, r2 mode, r3 outer PRG
        int pm = r[2] >> 2 & 3, mask = (2 << (r[2] >> 4 & 3)) - 1, base = (r[3] << 1) & ~mask, in = r[1];
        if (pm < 2) { int b = base | ((in << 1) & mask); gp16(0, b); gp16(2, b | 1); }
        else if (pm == 2) { gp16(0, base); gp16(2, base | (in & mask)); }
        else { gp16(0, base | (in & mask)); gp16(2, base | mask); }
        gc8(r[0] & 3); break; }
    case 29: gp16(0, r[0] >> 2 & 31); gp16(2, -1); gc8(r[0] & 3); break;
    case 39: gp32(r[0]); break;
    case 41: gp32(r[0] & 7); gc8(r[1]); gmir(r[0] & 0x20 ? 1 : 0); break;
    case 59: { int a = r[0]; gc8(a & 7); if (a & 0x80) { gp16(0, a >> 4 & 7); gp16(2, a >> 4 & 7); } else gp32(a >> 5 & 3); gmir(a & 8 ? 1 : 0); break; }
    case 81: gp16(0, r[0] >> 2 & 3); gp16(2, -1); gc8(r[0] & 3); break;
    case 91: gp8(0, r[4] & 15); gp8(1, r[5] & 15); gp8(2, -2); gp8(3, -1); for (int i = 0; i < 4; i++) gc2(i * 2, r[i]); break;
    case 117: for (int i = 0; i < 4; i++) gp8(i, r[i]); for (int i = 0; i < 8; i++) gc1(i, r[4 + i]); gmir(r[12] & 1 ? 1 : 0); break;
    case 149: gc8(r[0] >> 7); break;
    case 156:
        gp16(0, r[16]); gp16(2, -1); for (int i = 0; i < 8; i++) gc1(i, r[i] | r[8 + i] << 8);
        if (r[18]) gmir(r[17] & 1 ? 1 : 0);
        break;
    case 171: gc4(0, r[0]); gc4(4, r[1]); break;
    case 193: gc4(0, r[0] >> 2); gc2(4, r[1] >> 1); gc2(6, r[2] >> 1); gp8(0, r[3]); gp8(1, -3); gp8(2, -2); gp8(3, -1); break;
    case 216: gp32(r[0] & 1); gc8(r[0] >> 1 & 7); break;
    case 227: {
        int a = r[0], S = a & 1, p = (a >> 2 & 31) + ((a & 0x100) >> 3), L = a >> 9 & 1;
        if (a & 0x80) { if (S) gp32(p >> 1); else { gp16(0, p); gp16(2, p); } }
        else { gp16(0, S ? p & 0x3e : p); gp16(2, L ? p | 7 : p & 0x38); }
        gmir(a & 2 ? 1 : 0); break; }
    case 228: {
        int a = r[0], page = a >> 7 & 63; if ((page & 0x30) == 0x30) page -= 0x10;
        if (a & 0x20) { int p = page << 1 | (a >> 6 & 1); gp16(0, p); gp16(2, p); } else gp32(page);
        gc8((a & 15) << 2 | (r[1] & 3)); gmir(a & 0x2000 ? 1 : 0); break; }
    case 231: gp16(0, r[0] & 0x1e); gp16(2, (r[0] & 0x1e) | (r[0] >> 5 & 1)); gmir(r[0] & 0x80 ? 1 : 0); break;
    case 6: gp16(0, r[0] >> 2 & 15); gp16(2, 7); gc8(r[0] & 3); break;
    case 8: gp16(0, r[0] >> 3); gp16(2, 1); gc8(r[0] & 7); break;
    case 17: for (int i = 0; i < 4; i++) gp8(i, r[i]); for (int i = 0; i < 8; i++) gc1(i, r[4 + i]); break;
    case 15: {
        int a = r[0], b = r[1] & 0x3f, s = r[1] >> 7;
        switch (a & 3) {
        case 0: { int b8 = (b & 0x3e) << 1; gp8(0, b8 + (0 ^ s)); gp8(1, b8 + (1 ^ s)); gp8(2, b8 + (2 ^ s)); gp8(3, b8 + (3 ^ s)); break; }
        case 1: gp8(0, (b << 1) + (0 ^ s)); gp8(1, (b << 1) + (1 ^ s)); gp8(2, ((b | 7) << 1) + (0 ^ s)); gp8(3, ((b | 7) << 1) + (1 ^ s)); break;
        case 2: for (int i = 0; i < 4; i++) gp8(i, (b << 1) + s); break;
        default: gp8(0, (b << 1) + (0 ^ s)); gp8(1, (b << 1) + (1 ^ s)); gp8(2, (b << 1) + (0 ^ s)); gp8(3, (b << 1) + (1 ^ s)); break;
        }
        gmir(r[1] & 0x40 ? 1 : 0); break; }
    case 60: gp16(0, r[0]); gp16(2, r[0]); gc8(r[0]); break;
    case 108: g.p6 = P4((r[0] & 255) * 2); gp8(0, -4); gp8(1, -3); gp8(2, -2); gp8(3, -1); break;
    case 125: g.p6 = P4((r[0] & 255) * 2); gp8(0, -4); gp8(1, -3); gp8(2, -2); gp8(3, -1); break;
    case 111: {
        gp32(r[0] & 15); gc8(r[0] >> 4 & 1);
        for (int i = 0; i < 4; i++) g.n[i] = 16384 + ((r[0] >> 5 & 1) << 12) + i * 1024;
        break; }
    case 179: gp32(r[0] >> 1); break;
    case 188: { int v = r[0], p = v & 0x10 ? v & 7 : (v & 7) + 8; gp16(0, p); gp16(2, 7); break; }
    case 214: gp16(0, r[0] >> 2 & 3); gp16(2, r[0] >> 2 & 3); gc8(r[0] & 3); break;
    case 230:
        if (r[1]) { gp16(0, r[0] & 7); gp16(2, 7); gmir(0); }
        else { int bk = (r[0] & 31) + 8; if (r[0] & 0x20) { gp16(0, bk); gp16(2, bk); } else gp32(bk >> 1); gmir(r[0] & 0x40 ? 0 : 1); }
        break;
    case 233: {
        int p = (r[0] & 31) | r[1] << 5; if (r[0] & 0x20) { gp16(0, p); gp16(2, p); } else gp32(p >> 1);
        switch (r[0] >> 6 & 3) { case 0: g.n[0] = g.n[1] = g.n[2] = -1; g.n[3] = -2; break; case 1: gmir(0); break; case 2: gmir(1); break; default: gmir(3); }
        break; }
    case 234:
        if (r[0] & 0x40) { gp32((r[0] & 14) | (r[1] & 1)); gc8((r[0] & 14) << 2 | (r[1] >> 4 & 7)); }
        else { gp32(r[0] & 15); gc8((r[0] & 15) << 2 | (r[1] >> 4 & 3)); }
        gmir(r[0] & 0x80 ? 1 : 0); break;
    case 244: gp32(r[0]); gc8(r[1]); break;
    case 246: for (int i = 0; i < 4; i++) gp8(i, r[i]); for (int i = 0; i < 4; i++) gc2(i * 2, r[4 + i]); break;
    }
}
static void g234(int a, int v) {      // Maxi-15: the outer registers latch the ROM byte seen on the bus
    Gs& g = gs; bool ch = false;
    if (a >= 0xff80 && a <= 0xff9f) { if (!(g.r[0] & 0x3f)) { g.r[0] = v; ch = true; } }
    else if (a >= 0xffe8 && a <= 0xfff7) { g.r[1] = v; ch = true; }
    if (ch) gUpd();
}
static void gWr3(int a, int d) {
    Gs& g = gs; int* r = g.r; bool hi = a >= 0x8000;
    switch (mapper) {
    case 28:
        if (a >= 0x5000 && a < 0x6000) { r[4] = d & 0x81; break; }
        if (hi) {
            int rg = r[4];
            if (rg == 0) r[0] = d; else if (rg == 1) r[1] = d; else if (rg == 0x80) r[2] = d; else r[3] = d;
            if (!(r[2] & 2)) { if (rg == 0x80) gmir(2 + (d & 1)); else gmir(2 + (d >> 4 & 1)); }
            else if (rg == 0x80) gmir(d & 1 ? 1 : 0);
            gUpd();
        }
        break;
    case 29: case 39: case 149: if (hi) { r[0] = d; gUpd(); } break;
    case 41:
        if (a >= 0x6000 && a < 0x6800) { r[0] = a; r[1] = (r[1] & 3) | (a >> 1 & 0xc); r[3] = a >> 2 & 1; gUpd(); }
        else if (hi && r[3]) { r[1] = (r[1] & 0xc) | (d & 3); gUpd(); }
        break;
    case 59: case 81: case 216: case 227: case 231: if (hi) { r[0] = a; gUpd(); } break;
    case 228: if (hi) { r[0] = a; r[1] = d; gUpd(); } break;
    case 91:
        if (a >= 0x6000 && a < 0x8000) {
            switch (a & 0xf003) {
                case 0x6000: case 0x6001: case 0x6002: case 0x6003: r[a & 3] = d; break;
                case 0x7000: r[4] = d; break; case 0x7001: r[5] = d; break;
                case 0x7002: men = 0; irq = 0; mcnt = 8; mlat = 8; mrel = 0; break;
                case 0x7003: men = 1; break;
            }
            gUpd();
        }
        break;
    case 117:
        if (hi) {
            switch (a & 0xe000) {
                case 0x8000: r[a & 3] = d; break;
                case 0xa000: r[4 + (a & 7)] = d; break;
                case 0xc000: if ((a & 3) == 1) mlat = d; else if ((a & 3) == 2) irq = 0; else if ((a & 3) == 3) { mcnt = mlat; mrel = 0; men = 1; } break;
                case 0xe000: r[12] = d; break;
            }
            gUpd();
        }
        break;
    case 156:
        if (a >= 0xc000 && a <= 0xc014) {
            if (a < 0xc004) r[a & 3] = d; else if (a < 0xc008) r[4 + (a & 3)] = d;
            else if (a < 0xc00c) r[8 + (a & 3)] = d; else if (a < 0xc010) r[12 + (a & 3)] = d;
            else if (a == 0xc010) r[16] = d; else if (a == 0xc014) { r[17] = d; r[18] = 1; }
            gUpd();
        }
        break;
    case 171: if (hi) { if ((a & 0xf080) == 0xf000) r[0] = d; else if ((a & 0xf080) == 0xf080) r[1] = d; gUpd(); } break;
    case 193: if (a >= 0x6000 && a < 0x8000) { r[a & 3] = d; gUpd(); } break;
    case 246: if (a >= 0x6000 && a < 0x6800) { r[a & 7] = d; gUpd(); } break;
    case 6: case 8: case 17:
        if (mapper != 8) {
            if (a == 0x42fe) { gmir(2 + (d >> 4 & 1)); break; } if (a == 0x42ff) { gmir(d & 0x10 ? 1 : 0); break; }
            if (a == 0x4501) { g.irqEn = 0; irq = 0; break; } if (a == 0x4502) { g.irqCnt = (g.irqCnt & 0xff00) | d; break; }
            if (a == 0x4503) { g.irqCnt = (g.irqCnt & 255) | d << 8; g.irqEn = 1; irq = 0; break; }
        }
        if (mapper == 17) { if (a >= 0x4504 && a <= 0x4507) { r[a - 0x4504] = d; gUpd(); } else if (a >= 0x4510 && a <= 0x4517) { r[4 + a - 0x4510] = d; gUpd(); } }
        else if (hi) { r[0] = d; gUpd(); }
        break;
    case 15: if (hi) { r[0] = a; r[1] = d; gUpd(); } break;
    case 108: if (hi) { r[0] = d; gUpd(); } break;
    case 125: if (a >= 0x6000 && a < 0x8000) { r[0] = d; gUpd(); } break;
    case 111: if ((a >= 0x5000 && a < 0x6000) || (a >= 0x7000 && a < 0x8000)) { r[0] = d; gUpd(); } break;
    case 179: if (a >= 0x5000 && a < 0x6000) { r[0] = d; gUpd(); } else if (hi) gmir(d & 1 ? 1 : 0); break;
    case 188: case 230: case 233: if (hi) { r[0] = d; gUpd(); } break;
    case 214: if (hi) { r[0] = a; gUpd(); } break;
    case 234: if (hi && ((a >= 0xff80 && a <= 0xff9f) || (a >= 0xffe8 && a <= 0xfff7))) g234(a, d); break;
    case 244:
        if (a >= 0x8065 && a <= 0x80e4) {
            static const u8 PP[4][4] = {{0, 1, 2, 3}, {3, 2, 1, 0}, {0, 2, 1, 3}, {3, 1, 2, 0}};
            static const u8 CP[8][8] = {{0, 1, 2, 3, 4, 5, 6, 7}, {0, 2, 1, 3, 4, 6, 5, 7}, {0, 1, 4, 5, 2, 3, 6, 7}, {0, 4, 1, 5, 2, 6, 3, 7}, {0, 4, 2, 6, 1, 5, 3, 7}, {0, 2, 4, 6, 1, 3, 5, 7}, {7, 6, 5, 4, 3, 2, 1, 0}, {7, 6, 5, 4, 3, 2, 1, 0}};
            if (d & 8) r[1] = CP[d >> 4 & 7][d & 7]; else r[0] = PP[d >> 4 & 3][d & 3];
            gUpd();
        }
        break;
    }
}
static void gSoftReset() {          // the console reset button reaches the cartridge: reset-driven multicarts change game here
    Gs& g = gs;
    switch (mapper) {
    case 60: g.r[0] = (g.r[0] + 1) & 3; gUpd(); break;
    case 230: g.r[1] ^= 1; g.r[0] = 0; gUpd(); break;
    case 233: g.r[1] ^= 1; g.r[0] = 0; gUpd(); break;
    case 234: g.r[0] = g.r[1] = 0; gUpd(); break;
    }
}
static int gRd3(int a) {
    if (mapper == 143 && a >= 0x4100 && a < 0x6000 && (a & 0x100)) return (~a & 0x3f) | (bus & 0xc0);
    return -1;
}

} // namespace nes
