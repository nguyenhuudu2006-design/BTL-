/*
 * PROJECT: TRAM QUAN TRAC MOI TRUONG + DONG HO DS1307 + DEN NGAY/DEM
 * Trinh bien dich: MPLAB XC8 v3.10
 * Vi dieu khien: PIC16F877A @ Thach anh 20MHz (HS Mode)
 *
 * PHAN CONG CHAN:
 * - Chan 2  (RA0 / AN0): Quang tro LDR1 (LDR len +5V, R2=10k xuong GND)
 * - Chan 8  (RE0)      : LED bao dong D1 (qua R15 = 220 Ohm)
 * - Chan 9  (RE1)      : Coi bao dong LS1
 * - Chan 18 (RC3 / SCL): I2C SCL -> Chung cho ca OLED (0x78) va DS1307 (0xD0)
 * - Chan 23 (RC4 / SDA): I2C SDA -> Chung cho ca OLED (0x78) va DS1307 (0xD0)
 * - Chan 33 (RB0)      : Cam bien nhiet do - do am DHT11
 *
 * BO CUC MAN HINH OLED (DA GIAN DONG 2-3 PIXEL DE DOC):
 * - Dong 0 (y=0) : == TRAM QUAN TRAC ==
 * - Dong 1 (y=10): 30/11/26    12:51:45
 * - Dong 2 (y=19): Nhiet do: 33 C
 * - Dong 3 (y=28): Do am   : 51 %
 * - Dong 4 (y=37): Anh sang: NGAY (84%)
 * - Dong 5 (y=47): Trang thai / Canh bao Nhiet do (hoac Do am)
 * - Dong 6 (y=56): Canh bao Do am (khi vuot nguong CA nhiet do & do am cung luc)
 */

#pragma config FOSC = HS
#pragma config WDTE = OFF
#pragma config PWRTE = ON
#pragma config BOREN = OFF
#pragma config LVP = OFF
#pragma config CPD = OFF
#pragma config WRT = OFF
#pragma config CP = OFF

#include <xc.h>

#define _XTAL_FREQ 20000000     // 20 MHz

// ==================== CAI DAT GIO BAN DAU CHO DS1307 ====================
#define FORCE_SET_TIME  0
#define INIT_HOUR       13
#define INIT_MIN        40
#define INIT_SEC        00
#define INIT_DATE       02
#define INIT_MONTH      12
#define INIT_YEAR       26

// ==================== DINH NGHIA CHAN & NGUONG ====================
#define MASK_OFF        0x00
#define MASK_LED_BUZZ   0x03

#define DHT_DATA        RB0     // Chan 33 (RB0)
#define DHT_TRIS        TRISB0

// Nguong tren & Nguong duoi cho Nhiet do va Do am
#define TEMP_THRESHOLD_HIGH   40   // > 40 do C -> Canh bao nhiet cao
#define TEMP_THRESHOLD_LOW    15   // < 15 do C -> Canh bao nhiet thap
#define HUMI_THRESHOLD_HIGH   60   // > 60 %    -> Canh bao do am cao
#define HUMI_THRESHOLD_LOW    30   // < 30 %    -> Canh bao do am thap

// Nguong Ngay / Dem cho Quang tro
#define LIGHT_NIGHT_ENTER     25   // <= 25% -> DEM
#define LIGHT_DAY_EXIT        35   // >= 35% -> NGAY

#define OLED_I2C_ADDR   0x78
#define DS1307_ADDR_W   0xD0
#define DS1307_ADDR_R   0xD1
#define RTC_MAGIC_REG   0x08
#define RTC_MAGIC_VAL   0xA6

// ==================== FONT CHU 5x7 ====================
const unsigned char FONT_5x7[][5] = {
    {0x00, 0x00, 0x00, 0x00, 0x00}, // ' ' (32)
    {0x00, 0x00, 0x5F, 0x00, 0x00}, // !
    {0x00, 0x07, 0x00, 0x07, 0x00}, // "
    {0x14, 0x7F, 0x14, 0x7F, 0x14}, // #
    {0x24, 0x2A, 0x7F, 0x2A, 0x12}, // $
    {0x23, 0x13, 0x08, 0x64, 0x62}, // %
    {0x36, 0x49, 0x55, 0x22, 0x50}, // &
    {0x00, 0x05, 0x03, 0x00, 0x00}, // '
    {0x00, 0x1C, 0x22, 0x41, 0x00}, // (
    {0x00, 0x41, 0x22, 0x1C, 0x00}, // )
    {0x08, 0x2A, 0x1C, 0x2A, 0x08}, // *
    {0x08, 0x08, 0x3E, 0x08, 0x08}, // +
    {0x00, 0x50, 0x30, 0x00, 0x00}, // ,
    {0x08, 0x08, 0x08, 0x08, 0x08}, // -
    {0x00, 0x60, 0x60, 0x00, 0x00}, // .
    {0x20, 0x10, 0x08, 0x04, 0x02}, // /
    {0x3E, 0x51, 0x49, 0x45, 0x3E}, // 0
    {0x00, 0x42, 0x7F, 0x40, 0x00}, // 1
    {0x42, 0x61, 0x51, 0x49, 0x46}, // 2
    {0x21, 0x41, 0x45, 0x4B, 0x31}, // 3
    {0x18, 0x14, 0x12, 0x7F, 0x10}, // 4
    {0x27, 0x45, 0x45, 0x45, 0x39}, // 5
    {0x3C, 0x4A, 0x49, 0x49, 0x30}, // 6
    {0x01, 0x71, 0x09, 0x05, 0x03}, // 7
    {0x36, 0x49, 0x49, 0x49, 0x36}, // 8
    {0x06, 0x49, 0x49, 0x29, 0x1E}, // 9
    {0x00, 0x36, 0x36, 0x00, 0x00}, // :
    {0x00, 0x56, 0x36, 0x00, 0x00}, // ;
    {0x08, 0x14, 0x22, 0x41, 0x00}, // <
    {0x14, 0x14, 0x14, 0x14, 0x14}, // =
    {0x00, 0x41, 0x22, 0x14, 0x08}, // >
    {0x02, 0x01, 0x51, 0x09, 0x06}, // ?
    {0x32, 0x49, 0x79, 0x41, 0x3E}, // @
    {0x7E, 0x11, 0x11, 0x11, 0x7E}, // A
    {0x7F, 0x49, 0x49, 0x49, 0x36}, // B
    {0x3E, 0x41, 0x41, 0x41, 0x22}, // C
    {0x7F, 0x41, 0x41, 0x22, 0x1C}, // D
    {0x7F, 0x49, 0x49, 0x49, 0x41}, // E
    {0x7F, 0x09, 0x09, 0x09, 0x01}, // F
    {0x3E, 0x41, 0x49, 0x49, 0x7A}, // G
    {0x7F, 0x08, 0x08, 0x08, 0x7F}, // H
    {0x00, 0x41, 0x7F, 0x41, 0x00}, // I
    {0x20, 0x40, 0x41, 0x3F, 0x01}, // J
    {0x7F, 0x08, 0x14, 0x22, 0x41}, // K
    {0x7F, 0x40, 0x40, 0x40, 0x40}, // L
    {0x7F, 0x02, 0x0C, 0x02, 0x7F}, // M
    {0x7F, 0x04, 0x08, 0x10, 0x7F}, // N
    {0x3E, 0x41, 0x41, 0x41, 0x3E}, // O
    {0x7F, 0x09, 0x09, 0x09, 0x06}, // P
    {0x3E, 0x41, 0x51, 0x21, 0x5E}, // Q
    {0x7F, 0x09, 0x19, 0x29, 0x46}, // R
    {0x46, 0x49, 0x49, 0x49, 0x31}, // S
    {0x01, 0x01, 0x7F, 0x01, 0x01}, // T
    {0x3F, 0x40, 0x40, 0x40, 0x3F}, // U
    {0x1F, 0x20, 0x40, 0x20, 0x1F}, // V
    {0x7F, 0x20, 0x18, 0x20, 0x7F}, // W
    {0x63, 0x14, 0x08, 0x14, 0x63}, // X
    {0x03, 0x04, 0x78, 0x04, 0x03}, // Y
    {0x61, 0x51, 0x49, 0x45, 0x43}, // Z
    {0x00, 0x7F, 0x41, 0x41, 0x00}, // [
    {0x02, 0x04, 0x08, 0x10, 0x20}, // backslash
    {0x00, 0x41, 0x41, 0x7F, 0x00}, // ]
    {0x04, 0x02, 0x01, 0x02, 0x04}, // ^
    {0x40, 0x40, 0x40, 0x40, 0x40}, // _
    {0x00, 0x01, 0x02, 0x04, 0x00}, // `
    {0x20, 0x54, 0x54, 0x54, 0x78}, // a
    {0x7F, 0x48, 0x44, 0x44, 0x38}, // b
    {0x38, 0x44, 0x44, 0x44, 0x20}, // c
    {0x38, 0x44, 0x44, 0x48, 0x7F}, // d
    {0x38, 0x54, 0x54, 0x54, 0x18}, // e
    {0x08, 0x7E, 0x09, 0x01, 0x02}, // f
    {0x0C, 0x52, 0x52, 0x52, 0x3E}, // g
    {0x7F, 0x08, 0x04, 0x04, 0x78}, // h
    {0x00, 0x44, 0x7D, 0x40, 0x00}, // i
    {0x20, 0x40, 0x44, 0x3D, 0x00}, // j
    {0x7F, 0x10, 0x28, 0x44, 0x00}, // k
    {0x00, 0x41, 0x7F, 0x40, 0x00}, // l
    {0x7C, 0x04, 0x18, 0x04, 0x78}, // m
    {0x7C, 0x08, 0x04, 0x04, 0x78}, // n
    {0x38, 0x44, 0x44, 0x44, 0x38}, // o
    {0x7C, 0x14, 0x14, 0x14, 0x08}, // p
    {0x08, 0x14, 0x14, 0x18, 0x7C}, // q
    {0x7C, 0x08, 0x04, 0x04, 0x08}, // r
    {0x48, 0x54, 0x54, 0x54, 0x20}, // s
    {0x04, 0x3F, 0x44, 0x40, 0x20}, // t
    {0x3C, 0x40, 0x40, 0x20, 0x7C}, // u
    {0x1C, 0x20, 0x40, 0x20, 0x1C}, // v
    {0x3C, 0x40, 0x30, 0x40, 0x3C}, // w
    {0x44, 0x28, 0x10, 0x28, 0x44}, // x
    {0x0C, 0x50, 0x50, 0x50, 0x3C}, // y
    {0x44, 0x64, 0x54, 0x4C, 0x44}  // z (122)
};

// ==================== BO DEM NOI DUNG CAC DONG (CHIA THEO BANK) ====================
char line_dt[22] = "--/--/--    --:--:--";
char line_t[22]  = "Nhiet do: -- C";
char line_h[22]  = "Do am   : -- %";
char line_l[22]  = "Anh sang: --";
char line_a1[22] = "Trang thai: CHO...";
char line_a2[22] = "";

// ==================== I2C DRIVER (DUNG CHUNG OLED & DS1307) ====================
void I2C_Master_Init(void) {
    TRISC3 = 1;
    TRISC4 = 1;
    SSPCON = 0x28;
    SSPCON2 = 0x00;
    SSPSTAT = 0x80;
    SSPADD = 49;                // 100kHz @ 20MHz
}

void I2C_Wait(void) {
    unsigned int timeout = 2000;
    while (((SSPCON2 & 0x1F) || (SSPSTAT & 0x04)) && (--timeout > 0));
}

void I2C_Start(void)   { I2C_Wait(); SEN = 1; }
void I2C_Restart(void) { I2C_Wait(); RSEN = 1; }
void I2C_Stop(void)    { I2C_Wait(); PEN = 1; }

void I2C_Write(unsigned char d) {
    I2C_Wait();
    SSPBUF = d;
}

unsigned char I2C_Read(unsigned char send_ack) {
    unsigned char d;
    I2C_Wait(); RCEN = 1;
    I2C_Wait(); d = SSPBUF;
    I2C_Wait();
    ACKDT = (send_ack) ? 0 : 1;
    ACKEN = 1;
    return d;
}

// ==================== DS1307 REAL-TIME CLOCK ====================
unsigned char dec_to_bcd(unsigned char d) {
    return (unsigned char)(((d / 10) << 4) | (d % 10));
}

unsigned char bcd_to_dec(unsigned char b) {
    return (unsigned char)(((b >> 4) * 10) + (b & 0x0F));
}

unsigned char DS1307_ReadReg(unsigned char reg) {
    unsigned char val;
    I2C_Start();
    I2C_Write(DS1307_ADDR_W);
    I2C_Write(reg);
    I2C_Restart();
    I2C_Write(DS1307_ADDR_R);
    val = I2C_Read(0);
    I2C_Stop();
    return val;
}

void DS1307_WriteReg(unsigned char reg, unsigned char val) {
    I2C_Start();
    I2C_Write(DS1307_ADDR_W);
    I2C_Write(reg);
    I2C_Write(val);
    I2C_Stop();
}

void DS1307_SetDateTime(unsigned char h, unsigned char m, unsigned char s,
                        unsigned char day, unsigned char mon, unsigned char yr) {
    I2C_Start();
    I2C_Write(DS1307_ADDR_W);
    I2C_Write(0x00);
    I2C_Write(dec_to_bcd(s) & 0x7F);
    I2C_Write(dec_to_bcd(m));
    I2C_Write(dec_to_bcd(h) & 0x3F);
    I2C_Write(0x01);
    I2C_Write(dec_to_bcd(day));
    I2C_Write(dec_to_bcd(mon));
    I2C_Write(dec_to_bcd(yr));
    I2C_Stop();
}

void DS1307_Init(void) {
    unsigned char sec_reg;
    if (FORCE_SET_TIME || (DS1307_ReadReg(RTC_MAGIC_REG) != RTC_MAGIC_VAL)) {
        DS1307_SetDateTime(INIT_HOUR, INIT_MIN, INIT_SEC, INIT_DATE, INIT_MONTH, INIT_YEAR);
        DS1307_WriteReg(RTC_MAGIC_REG, RTC_MAGIC_VAL);
    } else {
        sec_reg = DS1307_ReadReg(0x00);
        if (sec_reg & 0x80) {
            DS1307_WriteReg(0x00, sec_reg & 0x7F);
        }
    }
}

void DS1307_ReadDateTime(unsigned char *h, unsigned char *m, unsigned char *s,
                         unsigned char *day, unsigned char *mon, unsigned char *yr) {
    I2C_Start();
    I2C_Write(DS1307_ADDR_W);
    I2C_Write(0x00);
    I2C_Restart();
    I2C_Write(DS1307_ADDR_R);
    *s   = bcd_to_dec(I2C_Read(1) & 0x7F);
    *m   = bcd_to_dec(I2C_Read(1) & 0x7F);
    *h   = bcd_to_dec(I2C_Read(1) & 0x3F);
    (void)I2C_Read(1);
    *day = bcd_to_dec(I2C_Read(1) & 0x3F);
    *mon = bcd_to_dec(I2C_Read(1) & 0x1F);
    *yr  = bcd_to_dec(I2C_Read(0));
    I2C_Stop();
}

// ==================== OLED SSD1306 (GIAN DONG TU DO THEO PIXEL) ====================
void OLED_Command(unsigned char cmd) {
    I2C_Start(); I2C_Write(OLED_I2C_ADDR); I2C_Write(0x00); I2C_Write(cmd); I2C_Stop();
}

void OLED_Init(void) {
    __delay_ms(50);
    OLED_Command(0xAE);
    OLED_Command(0xD5); OLED_Command(0x80);
    OLED_Command(0xA8); OLED_Command(0x3F);
    OLED_Command(0xD3); OLED_Command(0x00);
    OLED_Command(0x40);
    OLED_Command(0x8D); OLED_Command(0x14);
    OLED_Command(0x20); OLED_Command(0x02);
    OLED_Command(0xA1);
    OLED_Command(0xC8);
    OLED_Command(0xDA); OLED_Command(0x12);
    OLED_Command(0x81); OLED_Command(0xCF);
    OLED_Command(0xD9); OLED_Command(0xF1);
    OLED_Command(0xDB); OLED_Command(0x40);
    OLED_Command(0xA4);
    OLED_Command(0xA6);
    OLED_Command(0xAF);
}

void OLED_SetCursor(unsigned char page, unsigned char col) {
    OLED_Command(0xB0 + page);
    OLED_Command(0x00 + (col & 0x0F));
    OLED_Command(0x10 + ((col >> 4) & 0x0F));
}

void OLED_Clear(void) {
    unsigned char p, c;
    for (p = 0; p < 8; p++) {
        OLED_SetCursor(p, 0);
        I2C_Start(); I2C_Write(OLED_I2C_ADDR); I2C_Write(0x40);
        for (c = 0; c < 128; c++) I2C_Write(0x00);
        I2C_Stop();
    }
}

void OLED_PrintPage0(const char *str, unsigned char col) {
    unsigned char i, idx;
    OLED_SetCursor(0, col);
    I2C_Start(); I2C_Write(OLED_I2C_ADDR); I2C_Write(0x40);
    while (*str) {
        char ch = *str++;
        if (ch < 32 || ch > 122) ch = ' ';
        idx = (unsigned char)(ch - 32);
        for (i = 0; i < 5; i++) I2C_Write(FONT_5x7[idx][i]);
        I2C_Write(0x00);
    }
    I2C_Stop();
}

// Lay du lieu 1 cot pixel (0..127) cua mot chuoi ky tu
unsigned char GetCharColByte(const char *str, unsigned char ch_idx, unsigned char g_col) {
    unsigned char i, ch;
    if (g_col >= 5) return 0x00;
    for (i = 0; i < ch_idx; i++) {
        if (str[i] == '\0') return 0x00;
    }
    ch = (unsigned char)str[ch_idx];
    if (ch == '\0') return 0x00;
    if (ch < 32 || ch > 122) ch = ' ';
    return FONT_5x7[ch - 32][g_col];
}

// Cap nhat toan bo Page 1..7 voi khoang cach gian dong 2-3 pixel giua cac hang
void OLED_RenderBodyPages(void) {
    unsigned char p, x, ch_idx, g_col;
    unsigned char b;

    for (p = 1; p < 8; p++) {
        OLED_SetCursor(p, 0);
        I2C_Start();
        I2C_Write(OLED_I2C_ADDR);
        I2C_Write(0x40);

        ch_idx = 0;
        g_col = 0;
        for (x = 0; x < 128; x++) {
            b = 0x00;
            switch (p) {
                case 1: // line_dt (y=10)
                    b = (unsigned char)(GetCharColByte(line_dt, ch_idx, g_col) << 2);
                    break;
                case 2: // line_dt (y=10) + line_t (y=19)
                    b = (unsigned char)((GetCharColByte(line_dt, ch_idx, g_col) >> 6) |
                                        (GetCharColByte(line_t,  ch_idx, g_col) << 3));
                    break;
                case 3: // line_t (y=19) + line_h (y=28)
                    b = (unsigned char)((GetCharColByte(line_t,  ch_idx, g_col) >> 5) |
                                        (GetCharColByte(line_h,  ch_idx, g_col) << 4));
                    break;
                case 4: // line_h (y=28) + line_l (y=37)
                    b = (unsigned char)((GetCharColByte(line_h,  ch_idx, g_col) >> 4) |
                                        (GetCharColByte(line_l,  ch_idx, g_col) << 5));
                    break;
                case 5: // line_l (y=37) + line_a1 (y=47)
                    b = (unsigned char)((GetCharColByte(line_l,  ch_idx, g_col) >> 3) |
                                        (GetCharColByte(line_a1, ch_idx, g_col) << 7));
                    break;
                case 6: // line_a1 (y=47)
                    b = (unsigned char)(GetCharColByte(line_a1, ch_idx, g_col) >> 1);
                    break;
                case 7: // line_a2 (y=56)
                    b = GetCharColByte(line_a2, ch_idx, g_col);
                    break;
            }
            I2C_Write(b);

            if (++g_col >= 6) {
                g_col = 0;
                ch_idx++;
            }
        }
        I2C_Stop();
    }
}

// ==================== HAM DINH DANG CHUOI ====================
void put_2digits(char *dst, unsigned char val) {
    dst[0] = (char)('0' + ((val / 10) % 10));
    dst[1] = (char)('0' + (val % 10));
}

void CopyStr(char *dst, const char *src) {
    while (*src) *dst++ = *src++;
    *dst = '\0';
}

void FormatDateTime(unsigned char h, unsigned char m, unsigned char s,
                    unsigned char day, unsigned char mon, unsigned char yr) {
    put_2digits(&line_dt[0], day); line_dt[2] = '/';
    put_2digits(&line_dt[3], mon); line_dt[5] = '/';
    put_2digits(&line_dt[6], yr);
    line_dt[8] = ' '; line_dt[9] = ' '; line_dt[10] = ' '; line_dt[11] = ' ';
    put_2digits(&line_dt[12], h);  line_dt[14] = ':';
    put_2digits(&line_dt[15], m);  line_dt[17] = ':';
    put_2digits(&line_dt[18], s);
    line_dt[20] = '\0';
}

void FormatTemp(unsigned char dht_ok, unsigned char temp) {
    CopyStr(line_t, "Nhiet do: ");
    if (dht_ok) {
        put_2digits(&line_t[10], temp);
        line_t[12] = ' '; line_t[13] = 'C'; line_t[14] = '\0';
    } else {
        CopyStr(&line_t[10], "ERR");
    }
}

void FormatHumi(unsigned char dht_ok, unsigned char humi) {
    CopyStr(line_h, "Do am   : ");
    if (dht_ok) {
        put_2digits(&line_h[10], humi);
        line_h[12] = ' '; line_h[13] = '%'; line_h[14] = '\0';
    } else {
        CopyStr(&line_h[10], "ERR");
    }
}

void FormatLight(unsigned char is_dark, unsigned char pct) {
    CopyStr(line_l, "Anh sang: ");
    if (is_dark) {
        CopyStr(&line_l[10], "TOI ");
    } else {
        CopyStr(&line_l[10], "SANG");
    }
    if (pct >= 100) {
        CopyStr(&line_l[14], "(100%)");
    } else {
        line_l[14] = ' ';
        line_l[15] = '(';
        line_l[16] = (pct >= 10) ? (char)('0' + (pct / 10)) : ' ';
        line_l[17] = (char)('0' + (pct % 10));
        line_l[18] = '%';
        line_l[19] = ')';
        line_l[20] = '\0';
    }
}

// ==================== ADC & DHT11 ====================
void ADC_Init(void) {
    TRISA0 = 1;
    ADCON0 = 0x81;
    ADCON1 = 0x8E;
}

unsigned int ADC_Read(void) {
    __delay_us(40);
    GO_nDONE = 1;
    while (GO_nDONE);
    return ((unsigned int)((ADRESH << 8) | ADRESL));
}

unsigned char DHT11_Read(unsigned char *temp, unsigned char *humi) {
    unsigned char data[5] = {0, 0, 0, 0, 0};
    unsigned char i, j, timeout;

    DHT_TRIS = 0; DHT_DATA = 0; __delay_ms(18);
    DHT_DATA = 1; __delay_us(30); DHT_TRIS = 1;

    timeout = 150; while (DHT_DATA == 1) { __delay_us(1); if (--timeout == 0) return 0; }
    timeout = 150; while (DHT_DATA == 0) { __delay_us(1); if (--timeout == 0) return 0; }
    timeout = 150; while (DHT_DATA == 1) { __delay_us(1); if (--timeout == 0) return 0; }

    for (i = 0; i < 5; i++) {
        for (j = 0; j < 8; j++) {
            timeout = 150; while (DHT_DATA == 0) { __delay_us(1); if (--timeout == 0) return 0; }
            __delay_us(35);
            if (DHT_DATA == 1) {
                data[i] |= (1 << (7 - j));
                timeout = 150; while (DHT_DATA == 1) { __delay_us(1); if (--timeout == 0) return 0; }
            }
        }
    }

    if ((unsigned char)(data[0] + data[1] + data[2] + data[3]) == data[4]) {
        *humi = data[0];
        *temp = data[2];
        return 1;
    }
    return 0;
}

// ==================== CHUONG TRINH CHINH ====================
void main(void) {
    unsigned char temperature = 0, humidity = 0;
    unsigned char hour = 0, min = 0, sec = 0, day = 0, mon = 0, yr = 0;
    unsigned int adc_val = 0;
    unsigned char light_pct = 0;
    unsigned char dht_ok = 0;
    unsigned char alert_flags = 0;
    unsigned char dht_tick = 3;
    unsigned char is_dark = 0, prev_is_dark = 0, first_ldr_read = 1;
    unsigned char is_clock_night = 0;

    // 1. Khoi tao ADC va PORT E (LED & Coi bao dong)
    ADC_Init();
    TRISE = 0x00;
    PORTE = MASK_OFF;

    // 2. Khoi tao I2C, DS1307 va Man hinh OLED
    I2C_Master_Init();
    DS1307_Init();
    OLED_Init();
    OLED_Clear();

    OLED_PrintPage0("== TRAM QUAN TRAC ==", 4);
    OLED_RenderBodyPages();

    __delay_ms(1000);

    while (1) {
        // --- A. DOC NGAY GIO TU DS1307 -> XAC DINH NGAY / DEM THEO GIO THUC ---
        DS1307_ReadDateTime(&hour, &min, &sec, &day, &mon, &yr);
        FormatDateTime(hour, min, sec, day, mon, yr);
        is_clock_night = (hour >= 18 || hour < 6) ? 1 : 0; // 18h-05h59: DEM, 06h-17h59: NGAY

        // --- B. DOC QUANG TRO LDR (RA0) -> SANG / TOI ---
        adc_val = ADC_Read();
        light_pct = (unsigned char)((adc_val * 100UL) / 1023UL);

        if (light_pct <= LIGHT_NIGHT_ENTER) {
            is_dark = 1;
        } else if (light_pct >= LIGHT_DAY_EXIT) {
            is_dark = 0;
        }

        if (first_ldr_read) {
            first_ldr_read = 0;
            prev_is_dark = is_dark;
        }

        FormatLight(is_dark, light_pct);

        // --- C. DOC CAM BIEN DHT11 (RB0) MOI ~1.2 GIAY ---
        if (++dht_tick >= 3) {
            dht_tick = 0;
            dht_ok = DHT11_Read(&temperature, &humidity);
            FormatTemp(dht_ok, temperature);
            FormatHumi(dht_ok, humidity);
        }

        // --- D. KIEM TRA NGUONG TREN & NGUONG DUOI ---
        alert_flags = 0;
        if (dht_ok) {
            if (temperature > TEMP_THRESHOLD_HIGH) alert_flags |= 0x01; // Nhiet > 40C
            if (temperature < TEMP_THRESHOLD_LOW)  alert_flags |= 0x02; // Nhiet < 15C
            if (humidity > HUMI_THRESHOLD_HIGH)    alert_flags |= 0x04; // Am > 60%
            if (humidity < HUMI_THRESHOLD_LOW)     alert_flags |= 0x08; // Am < 30%
        }

        // --- E. CHIA 2 HANG CANH BAO RIENG BIET KHI VUOT CA NHIET DO VA DO AM ---
        if (alert_flags != 0) {
            if ((alert_flags & 0x03) && (alert_flags & 0x0C)) {
                // Vuot CA nhiet do va do am -> Chia thanh 2 hang rieng!
                CopyStr(line_a1, (alert_flags & 0x01) ? "CANH BAO: NHIET CAO!" : "CANH BAO: NHIET THAP!");
                CopyStr(line_a2, (alert_flags & 0x04) ? "CANH BAO: DO AM CAO!" : "CANH BAO: DO AM THAP!");
            } else {
                // Chi vuot 1 yeu to -> Hien o dong tren (line_a1), xoa trang dong duoi (line_a2)
                if (alert_flags & 0x01)      CopyStr(line_a1, "CANH BAO: NHIET CAO!");
                else if (alert_flags & 0x02) CopyStr(line_a1, "CANH BAO: NHIET THAP!");
                else if (alert_flags & 0x04) CopyStr(line_a1, "CANH BAO: DO AM CAO!");
                else                         CopyStr(line_a1, "CANH BAO: DO AM THAP!");
                line_a2[0] = '\0';
            }

            OLED_RenderBodyPages();
            prev_is_dark = is_dark;

            // Bao dong: Coi va Den LED nhap nhay lien tuc
            PORTE = MASK_LED_BUZZ;
            __delay_ms(200);
            PORTE = MASK_OFF;
            __delay_ms(60);
        } else {
            // Ket hop DS1307 (NGAY/DEM) + Quang tro LDR (SANG/TOI)
            if (is_clock_night) {
                CopyStr(line_a1, is_dark ? "TT: DEM - TOI (OK)" : "TT: DEM - CO DEN SANG");
            } else {
                CopyStr(line_a1, is_dark ? "TT: NGAY - THIEU SANG" : "TT: NGAY - SANG (OK)");
            }
            line_a2[0] = '\0';

            OLED_RenderBodyPages();

            if (is_dark != prev_is_dark) {
                prev_is_dark = is_dark;
                PORTE = MASK_LED_BUZZ;  // Bao 1 nhip coi khi doi SANG <-> TOI
                __delay_ms(250);
                PORTE = MASK_OFF;
                __delay_ms(100);
            } else {
                PORTE = MASK_OFF;
                __delay_ms(250);
            }
        }
    }
}