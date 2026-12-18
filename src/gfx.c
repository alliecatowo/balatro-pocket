#include "ui.h"
#include <gb/cgb.h>
#include <string.h>

/* Each 8x8 block is native Game Boy 2bpp data, ready to upload. */
static uint8_t pixels[18][20][16];
static uint8_t attributes[18][20];
static const palette_color_t colors[] = {
    RGB(2,5,6), RGB(4,11,10), RGB(13,21,16), RGB(31,30,25),
    RGB(4,5,6), RGB(12,10,8), RGB(30,21,8), RGB(31,30,25),
    RGB(5,4,6), RGB(14,7,9), RGB(31,13,12), RGB(31,30,25),
    RGB(2,4,8), RGB(6,10,16), RGB(12,22,29), RGB(30,30,26),
    RGB(3,5,7), RGB(8,12,13), RGB(22,23,18), RGB(31,30,25),
    RGB(5,4,6), RGB(19,4,8), RGB(28,17,15), RGB(31,30,25),
    RGB(4,4,8), RGB(10,8,16), RGB(24,16,29), RGB(31,30,25),
    RGB(2,5,6), RGB(5,12,11), RGB(13,26,21), RGB(31,30,25)
};

/* Top addresses for each scanline, in native tile order. */
#define LINE_ROW(r) &pixels[r][0][0], &pixels[r][0][2], &pixels[r][0][4], &pixels[r][0][6], \
                    &pixels[r][0][8], &pixels[r][0][10], &pixels[r][0][12], &pixels[r][0][14]
static uint8_t *const scanline[] = {
    LINE_ROW(0),LINE_ROW(1),LINE_ROW(2),LINE_ROW(3),LINE_ROW(4),LINE_ROW(5),
    LINE_ROW(6),LINE_ROW(7),LINE_ROW(8),LINE_ROW(9),LINE_ROW(10),LINE_ROW(11),
    LINE_ROW(12),LINE_ROW(13),LINE_ROW(14),LINE_ROW(15),LINE_ROW(16),LINE_ROW(17)
};

static const uint8_t start_mask[] = {255,127,63,31,15,7,3,1};
static const uint8_t end_mask[] = {128,192,224,240,248,252,254,255};
static const uint8_t onebit[] = {128,64,32,16,8,4,2,1};
static const uint8_t lo[] = {0,255,0,255};
static const uint8_t hi[] = {0,0,255,255};

/* The rasterizer is single-threaded. Vblank code handles input and audio. */
static uint8_t pen_low, pen_high, span_rows, glyph_break, glyph_rows;

/* Blend one identically masked stripe into a tile. GBDK passes the
   destination in DE and the mask in A. Each iteration paints one pixel row. */
static void stripe(uint8_t *dst, uint8_t mask) __naked {
    dst; mask;
    __asm
        ld h,d
        ld l,e
        ld c,a
        cpl
        ld b,a
        ld a,(_pen_low)
        and c
        ld d,a
        ld a,(_pen_high)
        and c
        ld e,a
        ld a,(_span_rows)
        ld c,a
00310$:
        ld a,(hl)
        and b
        or d
        ld (hl+),a
        ld a,(hl)
        and b
        or e
        ld (hl+),a
        dec c
        jr nz,00310$
        ret
    __endasm;
}
static void pen(uint8_t ink) {
    pen_low=lo[ink]; pen_high=hi[ink];
}
void gfx_clear(uint8_t ink, uint8_t palette) {
    uint8_t *p;
    uint16_t i;
    memset(attributes, palette, sizeof(attributes));
    if (ink == 0 || ink == 3) {
        memset(pixels, lo[ink], sizeof(pixels));
    } else {
        p = &pixels[0][0][0];
        for (i=0; i!=sizeof(pixels)/2; ++i) {
            *p++ = lo[ink]; *p++ = hi[ink];
        }
    }
}

void pal(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t palette) {
    uint8_t left, right, bottom;
    if (x >= 160 || y >= 144 || !w || !h) return;
    if (w > 160-x) w=160-x;
    if (h > 144-y) h=144-y;
    left=x>>3; right=(x+w-1)>>3; bottom=(y+h-1)>>3;
    for (y>>=3; y<=bottom; ++y) memset(&attributes[y][left],palette,right-left+1);
}

void dot(uint8_t x, uint8_t y, uint8_t ink) {
    if (x>=160 || y>=144) return;
    pen(ink); span_rows=1;
    stripe(scanline[y]+((uint16_t)(x & 0xf8u)<<1),onebit[x&7]);
}
void rect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t ink) {
    uint8_t x1, first, last, left, right, cols, run;
    uint8_t *p;
    if (x>=160 || y>=144 || !w || !h) return;
    if (w>(uint8_t)(160-x)) w=160-x;
    if (h>(uint8_t)(144-y)) h=144-y;
    pen(ink);
    x1=x+w-1; first=x>>3; last=x1>>3;
    left=start_mask[x&7]; right=end_mask[x1&7];
    if(first==last) left&=right;
    while(h) {
        run=8-(y&7);
        if(run>h) run=h;
        span_rows=run;
        p=scanline[y]+((uint16_t)first<<4);
        stripe(p,left);
        cols=last-first;
        while(cols) {
            p+=16;
            stripe(p,cols==1 ? right : 255u);
            --cols;
        }
        y+=run; h-=run;
    }
}
void frame(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t ink) {
    if(!w || !h) return;
    rect(x,y,w,1,ink); rect(x,y+h-1,w,1,ink);
    rect(x,y,1,h,ink); rect(x+w-1,y,1,h,ink);
}

/* One or two six-row strips per glyph, already shifted into tile position. */
#include "font_masks.h"
static void glyph_strip(uint8_t *dst, const uint8_t *mask) __naked {
    dst; mask;
    __asm
        ld h,d
        ld l,e
        ld d,b
        ld e,c
        ld a,(_glyph_break)
        ld b,a
        ld a,#6
        ld (_glyph_rows),a
00320$:
        ld a,(de)
        inc de
        ld c,a
        ld a,(_pen_low)
        xor (hl)
        and c
        xor (hl)
        ld (hl+),a
        ld a,(_pen_high)
        xor (hl)
        and c
        xor (hl)
        ld (hl+),a
        dec b
        jr nz,00321$
        ; Skip the other nineteen tile columns at the tile-row boundary.
        ld a,l
        add #0x30
        ld l,a
        ld a,h
        adc #1
        ld h,a
00321$:
        ld a,(_glyph_rows)
        dec a
        ld (_glyph_rows),a
        jr nz,00320$
        ret
    __endasm;
}
void txt(uint8_t x,uint8_t y,const char *s,uint8_t ink) {
    uint8_t c,shift;
    uint16_t offset;
    uint8_t *dst,*line;
    const uint8_t *g;
    if(y>138) return;
    pen(ink); line=scanline[y]; glyph_break=8-(y&7);
    while (*s && x<157) {
        c=*s++;
        if(c>='a' && c<='z') c-=32;
        if(c<32 || c>95) c='?';
        if(c!=32) {
            shift=x&7; offset=(uint16_t)(c-32)*6u;
            if(shift>4) offset<<=1;
            g=font_tables[shift]+offset;
            dst=line+((uint16_t)(x&0xf8u)<<1);
            glyph_strip(dst,g);
            if(shift>4) glyph_strip(dst+16,g+6);
        }
        x+=5;
    }
}
uint8_t textw(const char *s) {
    uint8_t len=0;
    while(*s++) { if(len==250) break; len+=5; }
    return len ? len-1 : 0;
}
void center(uint8_t y,const char *s,uint8_t ink) {
    uint8_t w=textw(s);
    txt(w<160 ? (160-w)>>1 : 0,y,s,ink);
}
void num(uint8_t x,uint8_t y,uint16_t n,uint8_t ink) {
    char digits[6]; uint8_t at=5;
    digits[5]=0;
    do { digits[--at]='0'+(n%10); n/=10; } while(n);
    txt(x,y,digits+at,ink);
}

/* Unsigned tile indices on the upper twelve rows, signed below. Tiles
   240..255 are common to both modes, providing a scanline timing margin. */
static void split_lcd(void) { LCDC_REG &= ~LCDCF_BG8000; }
static void restore_lcd(void) { LCDC_REG |= LCDCF_BG8000; }

void video_init(void) {
    uint8_t x,y,n=0,line[20];
    DISPLAY_OFF;
    HIDE_SPRITES; HIDE_WIN;
    move_bkg(0,0);
    LCDC_REG = LCDCF_BG8000 | LCDCF_BGON;
    BGP_REG = 0x1B;
    if (_cpu==CGB_TYPE) {
        cpu_fast();
        VBK_REG=0;
        set_bkg_palette(0,8,colors);
    }
    for(y=0;y<18;++y) {
        for(x=0;x<20;++x) line[x]=n++;
        set_bkg_tiles(0,y,20,1,line);
    }
    LYC_REG=96;
    CRITICAL {
        STAT_REG=STATF_LYC;
        add_LCD(split_lcd);
        add_LCD(nowait_int_handler);
        add_VBL(restore_lcd);
    }
    set_interrupts(VBL_IFLAG|LCD_IFLAG);
}

/* A short critical section prevents a vblank/scanline IRQ between
   GBDK's VRAM accessibility check and the actual write. Two tiles
   leave enough time to service the split-screen interrupt. */
void video_patch(uint8_t tx,uint8_t ty,uint8_t tw,uint8_t th) {
    uint8_t row, count, chunk;
    uint8_t *dst;
    const uint8_t *src;
    for(row=ty;row<ty+th;++row) {
        src=&pixels[row][tx][0];
        dst=(uint8_t *)0x8000+(src-&pixels[0][0][0]);
        count=tw;
        while(count) {
            chunk=count>1 ? 2 : 1;
            CRITICAL { set_data(dst,src,(uint8_t)(chunk<<4)); }
            count-=chunk;
            src+=(uint8_t)(chunk<<4); dst+=(uint8_t)(chunk<<4);
        }
        if(_cpu==CGB_TYPE) {
            CRITICAL { set_bkg_attributes(tx,row,tw,1,&attributes[row][tx]); }
        }
    }
}
void video_present(void) {
    video_patch(0,0,20,18);
    DISPLAY_ON;
}
