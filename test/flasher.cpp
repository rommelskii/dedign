#include <Arduino.h>
#include <EEPROM.h>
#include <Wire.h>
#include <stdio.h>
#include <string.h>
#include <RtcDS1302.h>
#define MAX_ITEMS 11
#define SIZES 2
#define MAX_ADDONS 4

#define COMMON_STOCK_ITEMS 3
#define TEA 0
#define FRUC 1
#define CREAM 2
#define DEF_TEA 10000
#define DEF_CREAM 3000
#define DEF_FRUC 2000
#define DEF_POW 10000
#define DEF_POW_MISC 3000

#define ROM_OFFSET_HEADER 0x0000
#define ROM_OFFSET_DEFCOM 0x0080
#define ROM_OFFSET_DEFPOW 0x0088
#define ROM_OFFSET_CURCOM 0x00A8
#define ROM_OFFSET_CURPOW 0x00B0
#define ROM_OFFSET_CONCOM 0x00D0
#define ROM_OFFSET_CONPOW 0x00F0
#define ROM_OFFSET_STROID 0x00F8
#define ROM_OFFSET_STRADD 0x0148
#define ROM_OFFSET_STRSIZ 0x0160
#define ROM_OFFSET_STRCOM 0x016C
#define ROM_OFFSET_STRGUI 0x017C
#define ROM_OFFSET_RTCDAT 0x01BC
#define ROM_LIMIT 0x0400
#define HI(w) ((unsigned char)((w) >> 8))
#define LO(w) ((unsigned char)((w) & 0xff))
// Offsets

char bin[0x400];

const char header[0x80] = {
    0x41, 0x6D, 0x69, 0x4D,
    0x61, 0x6E, 0x7A, 0x61,
    0x6E, 0x65, 0x72, 0x6F,
    0x52, 0x6F, 0x6E, 0x64,
    0x75, 0x65, 0x6E, 0x56,
    0x69, 0x6C, 0x6C, 0x61,
    0x76, 0x65, 0x72, 0x64,
    0x65, 0x00, 0x00, 0x00, // AmiManzaneroRonduenVillaverde
    0x41, 0x54, 0x6D, 0x65,
    0x67, 0x61, 0x33, 0x32,
    0x38, 0x50, 0x62, 0x61,
    0x73, 0x65, 0x64, 0x43,
    0x61, 0x66, 0x65, 0x4F,
    0x72, 0x64, 0x65, 0x72,
    0x69, 0x6E, 0x67, 0x4B,
    0x69, 0x6F, 0x73, 0x6B,
    0x77, 0x69, 0x74, 0x68,
    0x49, 0x6E, 0x76, 0x65,
    0x6E, 0x74, 0x6F, 0x72,
    0x79, 0x61, 0x6E, 0x64,
    0x42, 0x65, 0x76, 0x65,
    0x72, 0x61, 0x67, 0x65,
    0x41, 0x76, 0x61, 0x69,
    0x6C, 0x61, 0x62, 0x69,
    0x6C, 0x69, 0x74, 0x79,
    0x4D, 0x6F, 0x6E, 0x69,
    0x74, 0x6F, 0x72, 0x69,
    0x6E, 0x67, 0x00, 0x00, // ATmega328PbasedCafeOrderingKioskwithInventoryandBeverageAvailabilityMonitoring
    0x4D, 0x61, 0x70, 0x75,
    0x61, 0x55, 0x6E, 0x69,
    0x76, 0x65, 0x72, 0x73,
    0x69, 0x74, 0x79, 0x00 // MapuaUniversity
};

// change these using EEPROM implementation
unsigned short common_stock[COMMON_STOCK_ITEMS + 1] = {DEF_TEA, DEF_FRUC, DEF_CREAM, 0};
unsigned short powder_stock[MAX_ITEMS + 5] = {
    10000, 10000, 3000, 3000,
    3000, 3000, 3000, 3000,
    3000, 3000, 3000, 0,
    0, 0, 0, 0};

unsigned short availability_stock[MAX_ITEMS] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

const char *items[MAX_ITEMS + 5] = {
    "WNTR", "OKNW", "DCHO", "DBCH",
    "MCHA", "TARO", "CRML", "COCR",
    "HOKK", "STBR", "BLBR", "\0\0\0\0",
    "\0\0\0\0", "\0\0\0\0", "\0\0\0\0", "\0\0\0\0"};

const unsigned short tea_consumption[SIZES + 2] = {250, 350, 0, 0};
const unsigned short fruc_consumption[SIZES + 2] = {39, 53, 0, 0};
const unsigned short cream_consumption[SIZES + 2] = {23, 34, 0, 0};
const unsigned short extra_consumption[SIZES + 2] = {0, 0, 0, 0};
const unsigned short powder_consumption[SIZES + 2] = {24, 36, 0, 0};

const char *addons[MAX_ADDONS + 4] = {
    "PL", "NT", "CJ", "CC",
    "\0\0", "\0\0", "\0\0", "\0\0"};

const char *sizes[4] = {"L\0", "M\0", "\0\0", "\0\0"};

const char *commons[4] = {"TEA", "FRU", "CRM", "\0\0\0"};

const char gui[0x40] = "Done.\0START\0Orders: %01d\0(FULL)\0%s %s %s %01d %01d\0\0\0\0\0\0\0\0\0\0\0\0\0";
void create_rom()
{
  memcpy(bin, header, ROM_OFFSET_DEFCOM);
  memcpy(&bin[ROM_OFFSET_DEFCOM], common_stock, ROM_OFFSET_DEFPOW - ROM_OFFSET_DEFCOM);
  memcpy(&bin[ROM_OFFSET_DEFPOW], powder_stock, ROM_OFFSET_CURCOM - ROM_OFFSET_DEFPOW);
  memcpy(&bin[ROM_OFFSET_CURCOM], common_stock, ROM_OFFSET_CURPOW - ROM_OFFSET_CURCOM);
  memcpy(&bin[ROM_OFFSET_CURPOW], powder_stock, ROM_OFFSET_CONCOM - ROM_OFFSET_CURPOW);

  for (unsigned int i = ROM_OFFSET_CONCOM, j = 0; i != ROM_OFFSET_CONPOW; i += 8, j++)
  {
    bin[i] = LO(tea_consumption[j]);
    bin[i + 1] = HI(tea_consumption[j]);
    bin[i + 2] = LO(fruc_consumption[j]);
    bin[i + 3] = HI(fruc_consumption[j]);
    bin[i + 4] = LO(cream_consumption[j]);
    bin[i + 5] = HI(cream_consumption[j]);
    bin[i + 6] = LO(extra_consumption[j]);
    bin[i + 7] = HI(extra_consumption[j]);
  }

  memcpy(&bin[ROM_OFFSET_CONPOW], powder_consumption, ROM_OFFSET_STROID - ROM_OFFSET_CONPOW);

  for (unsigned int i = ROM_OFFSET_STROID, j = 0; i != ROM_OFFSET_STRADD; i += 5, j++)
  {
    memcpy(&bin[i], items[j], 5);
  }
  for (unsigned int i = ROM_OFFSET_STRADD, j = 0; i != ROM_OFFSET_STRSIZ; i += 3, j++)
  {
    memcpy(&bin[i], addons[j], 3);
  }
  for (unsigned int i = ROM_OFFSET_STRSIZ, j = 0; i != ROM_OFFSET_STRCOM; i += 3, j++)
  {
    memcpy(&bin[i], sizes[j], 3);
  }
  for (unsigned int i = ROM_OFFSET_STRCOM, j = 0; i != ROM_OFFSET_STRGUI; i += 4, j++)
  {
    memcpy(&bin[i], commons[j], 4);
  }
  memcpy(&bin[ROM_OFFSET_STRGUI], gui, ROM_OFFSET_RTCDAT - ROM_OFFSET_STRGUI);
  memset(bin + ROM_OFFSET_RTCDAT, 0xFF, ROM_LIMIT - ROM_OFFSET_RTCDAT);
}

void flash_rom()
{
  FILE *infile = fopen("initialeeprom2.bin", "w");
  fwrite(bin, 1, ROM_LIMIT, infile);
}

void setup()
{
  Serial.begin(9600);
  RtcDateTime placeholderDate(5000);
  create_rom();
  for (unsigned int i = 0; i != ROM_LIMIT; i++)
  {
    EEPROM.write(i, bin[i]);
  }
  EEPROM.put(ROM_OFFSET_RTCDAT, placeholderDate);
  Serial.println("DONE");
}

void loop() {}

