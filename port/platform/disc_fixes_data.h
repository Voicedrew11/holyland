/* Made by tools/make_disc_fixes.py: do not edit. The data fixes of port/platform/disc_fixes.c, from
   SLPS_250.57 KF4.DAT
   SLES_509.20 KF4_ENG.DAT
   SLES_509.20 KF4_FRA.DAT
   SLES_509.20 KF4_GER.DAT
   SLES_509.20 KF4_ITA.DAT
   SLES_509.20 KF4_SPA.DAT
   Each turns a release's archive member into the USA release's (its name fields kept where it has names). */

static const unsigned char fix0_write0[] = {0xFE};
static const DiscFixStep fix0_steps[] = {
    {0u, 5102654u, NULL},
    {0u, 1u, fix0_write0},
    {5102655u, 848993u, NULL},
};

static const unsigned char fix1_write0[] = {0xEF};
static const unsigned char fix1_write1[] = {0xEF};
static const DiscFixStep fix1_steps[] = {
    {0u, 3461706u, NULL},
    {0u, 1u, fix1_write0},
    {3461707u, 3055u, NULL},
    {0u, 1u, fix1_write1},
    {3464763u, 583413u, NULL},
};

static const unsigned char fix2_write0[] = {0xEF};
static const unsigned char fix2_write1[] = {0xEF};
static const unsigned char fix2_write2[] = {0xEF};
static const unsigned char fix2_write3[] = {0xEF};
static const DiscFixStep fix2_steps[] = {
    {0u, 3461706u, NULL},
    {0u, 1u, fix2_write0},
    {3461707u, 3055u, NULL},
    {0u, 1u, fix2_write1},
    {3464763u, 511u, NULL},
    {0u, 1u, fix2_write2},
    {3465275u, 2985u, NULL},
    {0u, 1u, fix2_write3},
    {3468261u, 579915u, NULL},
};

static const unsigned char fix3_write0[] = {0xEF};
static const DiscFixStep fix3_steps[] = {
    {0u, 3471812u, NULL},
    {0u, 1u, fix3_write0},
    {3471813u, 329611u, NULL},
};

static const unsigned char fix4_write0[] = {0xEF};
static const DiscFixStep fix4_steps[] = {
    {0u, 2996148u, NULL},
    {0u, 1u, fix4_write0},
    {2996149u, 1666603u, NULL},
};

static const unsigned char fix5_write0[] = {0xEF};
static const DiscFixStep fix5_steps[] = {
    {0u, 3373190u, NULL},
    {0u, 1u, fix5_write0},
    {3373191u, 1123353u, NULL},
};

static const unsigned char fix6_write0[] = {0xFB};
static const DiscFixStep fix6_steps[] = {
    {0u, 2702394u, NULL},
    {0u, 1u, fix6_write0},
    {2702395u, 1873045u, NULL},
};

static const unsigned char fix7_write0[] = {0xEF};
static const DiscFixStep fix7_steps[] = {
    {0u, 2669672u, NULL},
    {0u, 1u, fix7_write0},
    {2669673u, 100567u, NULL},
};

static const unsigned char fix8_write0[] = {0x20, 0x8C, 0x31, 0x00, 0x20};
static const unsigned char fix8_write1[] = {0x10};
static const unsigned char fix8_write2[] = {0xEF};
static const unsigned char fix8_write3[] = {0xEF};
static const unsigned char fix8_write4[] = {0x52};
static const unsigned char fix8_write5[] = {0xFB};
static const unsigned char fix8_write6[] = {0xB6, 0x00, 0x97, 0x01, 0x00, 0x01, 0x92, 0x01, 0x3E};
static const unsigned char fix8_write7[] = {0x05, 0x00, 0x96, 0x01, 0x01, 0x0D, 0x04, 0x00, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x00, 0xD2, 0x04, 0x00, 0x00, 0xFF, 0x00, 0x00, 0x00};
static const unsigned char fix8_write8[] = {0x00, 0x00, 0x00, 0x00};
static const DiscFixStep fix8_steps[] = {
    {0u, 36u, NULL},
    {0u, 5u, fix8_write0},
    {41u, 1677123u, NULL},
    {0u, 1u, fix8_write1},
    {1677165u, 64735u, NULL},
    {0u, 1u, fix8_write2},
    {1741901u, 799u, NULL},
    {0u, 1u, fix8_write3},
    {1742701u, 1493555u, NULL},
    {0u, 1u, fix8_write4},
    {3236257u, 363u, NULL},
    {0u, 1u, fix8_write5},
    {3236621u, 275u, NULL},
    {0u, 9u, fix8_write6},
    {3236905u, 243u, NULL},
    {0u, 24u, fix8_write7},
    {3237148u, 9956u, NULL},
    {0u, 4u, fix8_write8},
    {3247100u, 1311972u, NULL},
    {4559104u, 205872u, NULL},
};

static const unsigned char fix9_write0[] = {0xEF};
static const DiscFixStep fix9_steps[] = {
    {0u, 4252342u, NULL},
    {0u, 1u, fix9_write0},
    {4252343u, 804425u, NULL},
};

static const unsigned char fix10_write0[] = {0x20, 0x69};
static const unsigned char fix10_write1[] = {0x80, 0x60, 0x2E, 0x00, 0x10, 0x64};
static const unsigned char fix10_write2[] = {0x01};
static const unsigned char fix10_write3[] = {0x01, 0x00, 0x76, 0x00, 0x00, 0x00, 0x04, 0x00, 0x69, 0x00, 0x00, 0x00, 0x00, 0x01, 0x92, 0x01, 0x15, 0x00, 0x00, 0x00};
static const unsigned char fix10_write4[] = {0x05, 0x00, 0x96, 0x01, 0x01, 0x0E, 0x06, 0x00, 0x28, 0x00, 0x00, 0x00, 0x02, 0x00, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFF, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00, 0x00, 0x00, 0x04, 0x00, 0x01, 0x00, 0x00, 0x00, 0xE4, 0xFF, 0x97, 0x01};
static const unsigned char fix10_write5[] = {0x00, 0x00};
static const unsigned char fix10_write6[] = {0x00, 0x65, 0x3C, 0x00, 0x60, 0xFC, 0x02, 0x00, 0xC0};
static const DiscFixStep fix10_steps[] = {
    {0u, 2u, fix10_write0},
    {2u, 34u, NULL},
    {0u, 6u, fix10_write1},
    {42u, 18716u, NULL},
    {0u, 1u, fix10_write2},
    {18759u, 3018829u, NULL},
    {0u, 20u, fix10_write3},
    {3037596u, 64u, NULL},
    {0u, 40u, fix10_write4},
    {3037676u, 1636u, NULL},
    {0u, 2u, fix10_write5},
    {3039314u, 10u, NULL},
    {3039312u, 918420u, NULL},
    {0u, 9u, fix10_write6},
    {3957741u, 211u, NULL},
    {3957936u, 197680u, NULL},
};

static const unsigned char fix11_write0[] = {0x20, 0x5B};
static const unsigned char fix11_write1[] = {0x80, 0xC9, 0x1A, 0x00, 0x10, 0x4D};
static const unsigned char fix11_write2[] = {0x52};
static const unsigned char fix11_write3[] = {0x0C, 0x00, 0x97, 0x01, 0x04, 0x00, 0xE9, 0x00, 0x00, 0x00, 0x04, 0x00, 0x0A, 0x00, 0x00, 0x00};
static const unsigned char fix11_write4[] = {0xB5};
static const unsigned char fix11_write5[] = {0xD3};
static const unsigned char fix11_write6[] = {0x00, 0x4E, 0x2C, 0x00, 0x60, 0x04, 0x03, 0x00, 0xC0};
static const DiscFixStep fix11_steps[] = {
    {0u, 2u, fix11_write0},
    {2u, 34u, NULL},
    {0u, 6u, fix11_write1},
    {42u, 1753566u, NULL},
    {0u, 1u, fix11_write2},
    {1753609u, 1411u, NULL},
    {0u, 16u, fix11_write3},
    {1753536u, 40u, NULL},
    {1755024u, 444u, NULL},
    {1755472u, 141001u, NULL},
    {0u, 1u, fix11_write4},
    {1896474u, 489725u, NULL},
    {0u, 1u, fix11_write5},
    {2386200u, 517068u, NULL},
    {0u, 9u, fix11_write6},
    {2903277u, 211u, NULL},
    {2903472u, 199984u, NULL},
};

static const unsigned char fix12_write0[] = {0xEF};
static const DiscFixStep fix12_steps[] = {
    {0u, 1658424u, NULL},
    {0u, 1u, fix12_write0},
    {1658425u, 411047u, NULL},
};

static const unsigned char fix13_write0[] = {0xEF};
static const DiscFixStep fix13_steps[] = {
    {0u, 1447580u, NULL},
    {0u, 1u, fix13_write0},
    {1447581u, 743795u, NULL},
};

static const unsigned char fix14_write0[] = {0xEF};
static const unsigned char fix14_write1[] = {0xEF};
static const DiscFixStep fix14_steps[] = {
    {0u, 1410392u, NULL},
    {0u, 1u, fix14_write0},
    {1410393u, 37187u, NULL},
    {0u, 1u, fix14_write1},
    {1447581u, 743795u, NULL},
};

static const unsigned char fix15_write0[] = {0x9F};
static const unsigned char fix15_write1[] = {0xFF};
static const DiscFixStep fix15_steps[] = {
    {0u, 3197596u, NULL},
    {0u, 1u, fix15_write0},
    {3197597u, 35395u, NULL},
    {0u, 1u, fix15_write1},
    {3232993u, 776351u, NULL},
};

static const unsigned char fix16_write0[] = {0xEF};
static const DiscFixStep fix16_steps[] = {
    {0u, 2561968u, NULL},
    {0u, 1u, fix16_write0},
    {2561969u, 885039u, NULL},
};

static const unsigned char fix17_write0[] = {0xEF};
static const unsigned char fix17_write1[] = {0xEF};
static const DiscFixStep fix17_steps[] = {
    {0u, 884212u, NULL},
    {0u, 1u, fix17_write0},
    {884213u, 839643u, NULL},
    {0u, 1u, fix17_write1},
    {1723857u, 835135u, NULL},
};

static const unsigned char fix18_write0[] = {0xEF};
static const DiscFixStep fix18_steps[] = {
    {0u, 1723856u, NULL},
    {0u, 1u, fix18_write0},
    {1723857u, 835135u, NULL},
};

static const unsigned char fix19_write0[] = {0xF3};
static const DiscFixStep fix19_steps[] = {
    {0u, 3402125u, NULL},
    {0u, 1u, fix19_write0},
    {3402126u, 1188306u, NULL},
};

static const unsigned char fix20_write0[] = {0xFF};
static const DiscFixStep fix20_steps[] = {
    {0u, 3031500u, NULL},
    {0u, 1u, fix20_write0},
    {3031501u, 1468867u, NULL},
};

static const unsigned char fix21_write0[] = {0xEF};
static const unsigned char fix21_write1[] = {0xEF};
static const DiscFixStep fix21_steps[] = {
    {0u, 1751956u, NULL},
    {0u, 1u, fix21_write0},
    {1751957u, 863u, NULL},
    {0u, 1u, fix21_write1},
    {1752821u, 1158523u, NULL},
};

static const unsigned char fix22_write0[] = {0xEF};
static const unsigned char fix22_write1[] = {0xEF};
static const DiscFixStep fix22_steps[] = {
    {0u, 1582454u, NULL},
    {0u, 1u, fix22_write0},
    {1582455u, 1877263u, NULL},
    {0u, 1u, fix22_write1},
    {3459719u, 1042121u, NULL},
};

static const unsigned char fix23_write0[] = {0xEF};
static const DiscFixStep fix23_steps[] = {
    {0u, 1582454u, NULL},
    {0u, 1u, fix23_write0},
    {1582455u, 2919385u, NULL},
};

static const unsigned char fix24_write0[] = {0x1E};
static const DiscFixStep fix24_steps[] = {
    {0u, 3696666u, NULL},
    {0u, 1u, fix24_write0},
    {3696667u, 6565u, NULL},
};

static const unsigned char fix25_write0[] = {0xFF};
static const DiscFixStep fix25_steps[] = {
    {0u, 375498u, NULL},
    {0u, 1u, fix25_write0},
    {375499u, 65317u, NULL},
};

static const unsigned char fix26_write0[] = {0x54};
static const unsigned char fix26_write1[] = {0xEF};
static const DiscFixStep fix26_steps[] = {
    {0u, 323210u, NULL},
    {0u, 1u, fix26_write0},
    {323211u, 65535u, NULL},
    {0u, 1u, fix26_write1},
    {388747u, 68117u, NULL},
};

static const unsigned char fix27_write0[] = {0xEF};
static const DiscFixStep fix27_steps[] = {
    {0u, 419384u, NULL},
    {0u, 1u, fix27_write0},
    {419385u, 44647u, NULL},
};

static const unsigned char fix28_write0[] = {0xC2};
static const unsigned char fix28_write1[] = {0xEF};
static const DiscFixStep fix28_steps[] = {
    {0u, 339448u, NULL},
    {0u, 1u, fix28_write0},
    {339449u, 65535u, NULL},
    {0u, 1u, fix28_write1},
    {404985u, 40167u, NULL},
};

static const unsigned char fix29_write0[] = {0xFF};
static const DiscFixStep fix29_steps[] = {
    {0u, 455288u, NULL},
    {0u, 1u, fix29_write0},
    {455289u, 47863u, NULL},
};

static const unsigned char fix30_write0[] = {0xEE};
static const unsigned char fix30_write1[] = {0xEF};
static const DiscFixStep fix30_steps[] = {
    {0u, 775604u, NULL},
    {0u, 1u, fix30_write0},
    {775605u, 27167u, NULL},
    {0u, 1u, fix30_write1},
    {802773u, 198139u, NULL},
};

static const unsigned char fix31_write0[] = {0x30};
static const unsigned char fix31_write1[] = {0xEE};
static const DiscFixStep fix31_steps[] = {
    {0u, 483096u, NULL},
    {0u, 1u, fix31_write0},
    {483097u, 65535u, NULL},
    {0u, 1u, fix31_write1},
    {548633u, 231u, NULL},
};

static const unsigned char fix32_write0[] = {0xEF};
static const unsigned char fix32_write1[] = {0xEF};
static const DiscFixStep fix32_steps[] = {
    {0u, 333158u, NULL},
    {0u, 1u, fix32_write0},
    {333159u, 455u, NULL},
    {0u, 1u, fix32_write1},
    {333615u, 5889u, NULL},
};

static const unsigned char fix33_write0[] = {0xEF};
static const DiscFixStep fix33_steps[] = {
    {0u, 388536u, NULL},
    {0u, 1u, fix33_write0},
    {388537u, 54775u, NULL},
};

static const unsigned char fix34_write0[] = {0x30};
static const DiscFixStep fix34_steps[] = {
    {0u, 5317u, NULL},
    {0u, 1u, fix34_write0},
    {5318u, 3904u, NULL},
};

static const unsigned char fix35_write0[] = {0x39, 0x39, 0x39};
static const unsigned char fix35_write1[] = {0x20, 0x20, 0x3B, 0x4D, 0x50, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x28, 0x30, 0x81, 0x60, 0x39, 0x39, 0x39, 0x29, 0x0D, 0x0A, 0x70, 0x6F, 0x77, 0x65, 0x72, 0x3D, 0x39, 0x39, 0x39};
static const unsigned char fix35_write2[] = {0x20, 0x20, 0x20, 0x20, 0x3B, 0x91, 0xCC, 0x97, 0xCD, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x28, 0x30, 0x81, 0x60, 0x39, 0x39, 0x39, 0x29, 0x0D, 0x0A, 0x6D, 0x61, 0x67, 0x69, 0x63, 0x3D, 0x39, 0x39, 0x39};
static const unsigned char fix35_write3[] = {0x20};
static const unsigned char fix35_write4[] = {0x33};
static const unsigned char fix35_write5[] = {0x33};
static const unsigned char fix35_write6[] = {0x33};
static const unsigned char fix35_write7[] = {0x33};
static const unsigned char fix35_write8[] = {0x33};
static const unsigned char fix35_write9[] = {0x33};
static const unsigned char fix35_write10[] = {0x33};
static const unsigned char fix35_write11[] = {0x33};
static const unsigned char fix35_write12[] = {0x33};
static const unsigned char fix35_write13[] = {0x33};
static const unsigned char fix35_write14[] = {0x33};
static const unsigned char fix35_write15[] = {0x33};
static const unsigned char fix35_write16[] = {0x33};
static const unsigned char fix35_write17[] = {0x33};
static const unsigned char fix35_write18[] = {0x33};
static const unsigned char fix35_write19[] = {0x33};
static const unsigned char fix35_write20[] = {0x33};
static const unsigned char fix35_write21[] = {0x33};
static const unsigned char fix35_write22[] = {0x33};
static const unsigned char fix35_write23[] = {0x33};
static const unsigned char fix35_write24[] = {0x33};
static const unsigned char fix35_write25[] = {0x33};
static const unsigned char fix35_write26[] = {0x33};
static const unsigned char fix35_write27[] = {0x33};
static const unsigned char fix35_write28[] = {0x33};
static const unsigned char fix35_write29[] = {0x33};
static const unsigned char fix35_write30[] = {0x33};
static const unsigned char fix35_write31[] = {0x33};
static const unsigned char fix35_write32[] = {0x33};
static const unsigned char fix35_write33[] = {0x33};
static const DiscFixStep fix35_steps[] = {
    {0u, 1205u, NULL},
    {0u, 3u, fix35_write0},
    {1208u, 17u, NULL},
    {0u, 33u, fix35_write1},
    {1258u, 11u, NULL},
    {0u, 35u, fix35_write2},
    {1304u, 9u, NULL},
    {0u, 1u, fix35_write3},
    {1308u, 699u, NULL},
    {0u, 1u, fix35_write4},
    {2008u, 42u, NULL},
    {0u, 1u, fix35_write5},
    {2051u, 44u, NULL},
    {0u, 1u, fix35_write6},
    {2096u, 40u, NULL},
    {0u, 1u, fix35_write7},
    {2137u, 42u, NULL},
    {0u, 1u, fix35_write8},
    {2180u, 43u, NULL},
    {0u, 1u, fix35_write9},
    {2224u, 38u, NULL},
    {0u, 1u, fix35_write10},
    {2263u, 38u, NULL},
    {0u, 1u, fix35_write11},
    {2302u, 40u, NULL},
    {0u, 1u, fix35_write12},
    {2343u, 40u, NULL},
    {0u, 1u, fix35_write13},
    {2384u, 47u, NULL},
    {0u, 1u, fix35_write14},
    {2432u, 42u, NULL},
    {0u, 1u, fix35_write15},
    {2475u, 42u, NULL},
    {0u, 1u, fix35_write16},
    {2518u, 38u, NULL},
    {0u, 1u, fix35_write17},
    {2557u, 36u, NULL},
    {0u, 1u, fix35_write18},
    {2594u, 37u, NULL},
    {0u, 1u, fix35_write19},
    {2632u, 40u, NULL},
    {0u, 1u, fix35_write20},
    {2673u, 44u, NULL},
    {0u, 1u, fix35_write21},
    {2718u, 38u, NULL},
    {0u, 1u, fix35_write22},
    {2757u, 32u, NULL},
    {0u, 1u, fix35_write23},
    {2790u, 41u, NULL},
    {0u, 1u, fix35_write24},
    {2832u, 32u, NULL},
    {0u, 1u, fix35_write25},
    {2865u, 42u, NULL},
    {0u, 1u, fix35_write26},
    {2908u, 44u, NULL},
    {0u, 1u, fix35_write27},
    {2953u, 44u, NULL},
    {0u, 1u, fix35_write28},
    {2998u, 38u, NULL},
    {0u, 1u, fix35_write29},
    {3037u, 34u, NULL},
    {0u, 1u, fix35_write30},
    {3072u, 40u, NULL},
    {0u, 1u, fix35_write31},
    {3113u, 40u, NULL},
    {0u, 1u, fix35_write32},
    {3154u, 42u, NULL},
    {0u, 1u, fix35_write33},
    {3197u, 5522u, NULL},
};

static const unsigned char fix36_write0[] = {0x33, 0x30, 0x36};
static const unsigned char fix36_write1[] = {0x32, 0x36};
static const unsigned char fix36_write2[] = {0x35};
static const unsigned char fix36_write3[] = {0x35};
static const unsigned char fix36_write4[] = {0x32, 0x37};
static const unsigned char fix36_write5[] = {0x31, 0x38};
static const unsigned char fix36_write6[] = {0x31, 0x30, 0x30};
static const unsigned char fix36_write7[] = {0x30};
static const unsigned char fix36_write8[] = {0x30};
static const unsigned char fix36_write9[] = {0x2D, 0x31, 0x20};
static const unsigned char fix36_write10[] = {0x2D, 0x31, 0x20};
static const unsigned char fix36_write11[] = {0x3B, 0x8F, 0x82, 0x0D, 0x0A, 0x65, 0x71, 0x75, 0x69, 0x70, 0x5F, 0x68, 0x65, 0x6C, 0x6D, 0x3D, 0x2D, 0x31, 0x20, 0x20};
static const unsigned char fix36_write12[] = {0x3B, 0x8A, 0x95, 0x0D, 0x0A, 0x65, 0x71, 0x75, 0x69, 0x70, 0x5F, 0x61, 0x72, 0x6D, 0x6F, 0x72, 0x3D, 0x2D, 0x31, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x3B, 0x8A, 0x5A, 0x0D, 0x0A, 0x65, 0x71, 0x75, 0x69, 0x70, 0x5F, 0x67, 0x75, 0x6E, 0x74, 0x6C, 0x65, 0x74, 0x3D, 0x2D, 0x31, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x3B, 0x8F, 0xAC, 0x8E, 0xE8, 0x0D, 0x0A, 0x65, 0x71, 0x75, 0x69, 0x70, 0x5F, 0x62, 0x6F, 0x6F, 0x74, 0x3D, 0x2D};
static const unsigned char fix36_write13[] = {0x30};
static const unsigned char fix36_write14[] = {0x31, 0x30, 0x0D, 0x0A, 0x69, 0x74, 0x65, 0x6D, 0x5F, 0x30, 0x30, 0x37, 0x3D, 0x31, 0x30, 0x0D, 0x0A, 0x69, 0x74, 0x65, 0x6D, 0x5F, 0x30, 0x30, 0x38, 0x3D, 0x30, 0x0D, 0x0A, 0x69, 0x74, 0x65, 0x6D, 0x5F, 0x30, 0x30, 0x39, 0x3D, 0x31, 0x30, 0x0D, 0x0A, 0x0D, 0x0A, 0x69, 0x74, 0x65, 0x6D, 0x5F, 0x30, 0x31, 0x30, 0x3D, 0x31, 0x30, 0x0D, 0x0A};
static const unsigned char fix36_write15[] = {0x30};
static const unsigned char fix36_write16[] = {0x30};
static const unsigned char fix36_write17[] = {0x30};
static const unsigned char fix36_write18[] = {0x35, 0x30, 0x0D, 0x0A, 0x69, 0x74, 0x65, 0x6D, 0x5F, 0x31, 0x34, 0x36, 0x3D, 0x35, 0x30, 0x0D, 0x0A, 0x69, 0x74, 0x65, 0x6D, 0x5F, 0x31, 0x34, 0x37, 0x3D, 0x32, 0x30};
static const unsigned char fix36_write19[] = {0x30};
static const unsigned char fix36_write20[] = {0x30};
static const unsigned char fix36_write21[] = {0x30};
static const DiscFixStep fix36_steps[] = {
    {0u, 1159u, NULL},
    {0u, 3u, fix36_write0},
    {1162u, 43u, NULL},
    {0u, 2u, fix36_write1},
    {1207u, 47u, NULL},
    {0u, 1u, fix36_write2},
    {1255u, 44u, NULL},
    {0u, 1u, fix36_write3},
    {1300u, 44u, NULL},
    {0u, 2u, fix36_write4},
    {1346u, 41u, NULL},
    {0u, 2u, fix36_write5},
    {1388u, 47u, NULL},
    {0u, 3u, fix36_write6},
    {1436u, 575u, NULL},
    {0u, 1u, fix36_write7},
    {2012u, 623u, NULL},
    {0u, 1u, fix36_write8},
    {2636u, 808u, NULL},
    {0u, 3u, fix36_write9},
    {3448u, 58u, NULL},
    {0u, 3u, fix36_write10},
    {3509u, 8u, NULL},
    {0u, 20u, fix36_write11},
    {3537u, 9u, NULL},
    {0u, 77u, fix36_write12},
    {3628u, 483u, NULL},
    {0u, 1u, fix36_write13},
    {4112u, 59u, NULL},
    {0u, 57u, fix36_write14},
    {4224u, 57u, NULL},
    {0u, 1u, fix36_write15},
    {4282u, 1121u, NULL},
    {0u, 1u, fix36_write16},
    {5404u, 329u, NULL},
    {0u, 1u, fix36_write17},
    {5734u, 133u, NULL},
    {0u, 28u, fix36_write18},
    {5892u, 73u, NULL},
    {0u, 1u, fix36_write19},
    {5966u, 535u, NULL},
    {0u, 1u, fix36_write20},
    {6502u, 2001u, NULL},
    {0u, 1u, fix36_write21},
    {8504u, 220u, NULL},
};

static const unsigned char fix37_write0[] = {0x31};
static const DiscFixStep fix37_steps[] = {
    {0u, 5913u, NULL},
    {0u, 1u, fix37_write0},
    {5914u, 2808u, NULL},
};

static const unsigned char fix38_write0[] = {0xEF};
static const DiscFixStep fix38_steps[] = {
    {0u, 23112u, NULL},
    {0u, 1u, fix38_write0},
    {23113u, 15143u, NULL},
};

static const unsigned char fix39_write0[] = {0x64};
static const unsigned char fix39_write1[] = {0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0xC8, 0x41, 0x35, 0xFA, 0x0E, 0x3C, 0x35, 0xFA, 0x0E, 0x3D};
static const unsigned char fix39_write2[] = {0x90};
static const unsigned char fix39_write3[] = {0x0A};
static const unsigned char fix39_write4[] = {0x1E};
static const unsigned char fix39_write5[] = {0x14, 0x05, 0xF4, 0x01, 0x28};
static const unsigned char fix39_write6[] = {0x00, 0x00, 0x80, 0x40, 0x00, 0x00, 0x88, 0x41, 0x50, 0x77, 0xD6, 0x3C, 0x09, 0x98, 0xC4};
static const unsigned char fix39_write7[] = {0x20, 0x03};
static const unsigned char fix39_write8[] = {0x02, 0x00, 0x02, 0x00, 0x01, 0x00, 0x01, 0xBC, 0x02, 0x58, 0x02, 0x7C};
static const unsigned char fix39_write9[] = {0x0C, 0x00, 0x01, 0x00, 0x00, 0xC2, 0x01, 0xC2, 0xB8, 0xB2};
static const unsigned char fix39_write10[] = {0x28};
static const unsigned char fix39_write11[] = {0x1C, 0x00, 0x01, 0x00, 0x00, 0x58, 0x02, 0xC2, 0xB8, 0xB2};
static const unsigned char fix39_write12[] = {0x1E};
static const unsigned char fix39_write13[] = {0x64, 0x00, 0x00, 0x2C, 0x01, 0xE8, 0x03, 0xC2, 0xB8, 0xB2};
static const unsigned char fix39_write14[] = {0xFA, 0x00};
static const DiscFixStep fix39_steps[] = {
    {0u, 174452u, NULL},
    {0u, 1u, fix39_write0},
    {174453u, 59u, NULL},
    {0u, 16u, fix39_write1},
    {174528u, 78u, NULL},
    {0u, 1u, fix39_write2},
    {174607u, 813u, NULL},
    {0u, 1u, fix39_write3},
    {175421u, 13u, NULL},
    {0u, 1u, fix39_write4},
    {175435u, 73u, NULL},
    {0u, 5u, fix39_write5},
    {175513u, 103u, NULL},
    {0u, 15u, fix39_write6},
    {175631u, 37u, NULL},
    {0u, 2u, fix39_write7},
    {175670u, 29u, NULL},
    {0u, 12u, fix39_write8},
    {175711u, 538u, NULL},
    {0u, 10u, fix39_write9},
    {176259u, 39u, NULL},
    {0u, 1u, fix39_write10},
    {176299u, 86u, NULL},
    {0u, 10u, fix39_write11},
    {176395u, 39u, NULL},
    {0u, 1u, fix39_write12},
    {176435u, 86u, NULL},
    {0u, 10u, fix39_write13},
    {176531u, 81u, NULL},
    {0u, 2u, fix39_write14},
    {176614u, 120388u, NULL},
};

static const unsigned char fix40_write0[] = {0x14};
static const unsigned char fix40_write1[] = {0x14};
static const unsigned char fix40_write2[] = {0x14};
static const unsigned char fix40_write3[] = {0x14};
static const DiscFixStep fix40_steps[] = {
    {0u, 10290u, NULL},
    {0u, 1u, fix40_write0},
    {10291u, 3135u, NULL},
    {0u, 1u, fix40_write1},
    {13427u, 1023u, NULL},
    {0u, 1u, fix40_write2},
    {14451u, 895u, NULL},
    {0u, 1u, fix40_write3},
    {15347u, 8973u, NULL},
};

static const unsigned char fix41_write0[] = {0x05, 0x00, 0x1E, 0x00, 0x0E, 0x00, 0x00, 0x00, 0x2D, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43};
static const unsigned char fix41_write1[] = {0x5A};
static const unsigned char fix41_write2[] = {0x28};
static const unsigned char fix41_write3[] = {0x08, 0x00, 0x1E, 0x00, 0x0F, 0x00, 0x00, 0x00, 0x2D, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43};
static const unsigned char fix41_write4[] = {0x5A};
static const unsigned char fix41_write5[] = {0x28};
static const unsigned char fix41_write6[] = {0x2D};
static const unsigned char fix41_write7[] = {0x3C, 0x00};
static const unsigned char fix41_write8[] = {0x0C, 0x00, 0x1E, 0x00, 0x10, 0x00, 0x00, 0x00, 0x2D, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write9[] = {0x0D, 0x00, 0x32, 0x00, 0x1C, 0x00, 0x00, 0x00, 0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static const unsigned char fix41_write10[] = {0x10, 0x00, 0x32, 0x00, 0x1D, 0x00, 0x00, 0x00, 0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static const unsigned char fix41_write11[] = {0x14, 0x00, 0x32, 0x00, 0x1E, 0x00, 0x00, 0x00, 0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static const unsigned char fix41_write12[] = {0x15, 0x00, 0x46, 0x00, 0x5D, 0x01, 0x00, 0x00, 0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write13[] = {0x18, 0x00, 0x46, 0x00, 0x5E, 0x01, 0x00, 0x00, 0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write14[] = {0x1C, 0x00, 0x46, 0x00, 0x5F, 0x01, 0x00, 0x00, 0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write15[] = {0x19, 0x00, 0x46, 0x00, 0xC8, 0x00, 0x00, 0x00, 0x82, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write16[] = {0x1C, 0x00, 0x46, 0x00, 0xC7, 0x00, 0x00, 0x00, 0x82, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write17[] = {0x20, 0x00, 0x46, 0x00, 0xC4, 0x00, 0x00, 0x00, 0x82, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write18[] = {0x20, 0x00, 0x64, 0x00, 0x94, 0x00, 0x00, 0x00, 0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write19[] = {0x23, 0x00, 0x64, 0x00, 0x95, 0x00, 0x00, 0x00, 0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write20[] = {0x27, 0x00, 0x64, 0x00, 0x96, 0x00, 0x00, 0x00, 0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write21[] = {0x0C, 0x00, 0x28, 0x00, 0x10, 0x03, 0x01, 0x00, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static const unsigned char fix41_write22[] = {0x0F, 0x00, 0x28, 0x00, 0x12, 0x03, 0x01, 0x00, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static const unsigned char fix41_write23[] = {0x13, 0x00, 0x28, 0x00, 0x14, 0x03, 0x01, 0x00, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static const unsigned char fix41_write24[] = {0x0F, 0x00, 0x23, 0x00, 0x6A, 0x01, 0x00, 0x00, 0x46, 0x00, 0x00, 0x00, 0x00, 0x00, 0x70, 0x42, 0x00, 0x00, 0x00};
static const unsigned char fix41_write25[] = {0x12, 0x00, 0x23, 0x00, 0x6C, 0x01, 0x00, 0x00, 0x46, 0x00, 0x00, 0x00, 0x00, 0x00, 0x70, 0x42, 0x00, 0x00, 0x00};
static const unsigned char fix41_write26[] = {0x16, 0x00, 0x23, 0x00, 0x6E, 0x01, 0x00, 0x00, 0x46, 0x00, 0x00, 0x00, 0x00, 0x00, 0x70, 0x42, 0x00, 0x00, 0x00};
static const unsigned char fix41_write27[] = {0x14, 0x00, 0x41, 0x00, 0x00, 0x01, 0x00, 0x00, 0x96, 0x00, 0x00, 0x00, 0x00, 0x00, 0x48, 0x42, 0x00, 0x00, 0x00};
static const unsigned char fix41_write28[] = {0x17, 0x00, 0x41, 0x00, 0x02, 0x01, 0x00, 0x00, 0x96, 0x00, 0x00, 0x00, 0x00, 0x00, 0x48, 0x42, 0x00, 0x00, 0x00};
static const unsigned char fix41_write29[] = {0x1B, 0x00, 0x41, 0x00, 0x04, 0x01, 0x00, 0x00, 0x96, 0x00, 0x00, 0x00, 0x00, 0x00, 0x48, 0x42, 0x00, 0x00, 0x00};
static const unsigned char fix41_write30[] = {0x1C, 0x00, 0x46, 0x00, 0x7E, 0x00, 0x00, 0x00, 0x46, 0x00, 0x00, 0x00, 0x00, 0x00, 0xC8, 0x42, 0x00, 0x00, 0x00};
static const unsigned char fix41_write31[] = {0x1F, 0x00, 0x46, 0x00, 0x7D, 0x00, 0x00, 0x00, 0x46, 0x00, 0x00, 0x00, 0x00, 0x00, 0xC8, 0x42, 0x00, 0x00, 0x00};
static const unsigned char fix41_write32[] = {0x23, 0x00, 0x46, 0x00, 0x7C, 0x00, 0x00, 0x00, 0x46, 0x00, 0x00, 0x00, 0x00, 0x00, 0xC8, 0x42, 0x00, 0x00, 0x00};
static const unsigned char fix41_write33[] = {0x23, 0x00, 0x5A, 0x00, 0x3A, 0x00, 0x00, 0x00, 0x46, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write34[] = {0x26, 0x00, 0x5A, 0x00, 0x38, 0x00, 0x00, 0x00, 0x46, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write35[] = {0x2A, 0x00, 0x50, 0x00, 0x34, 0x00, 0x00, 0x00, 0x46, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write36[] = {0x05, 0x00, 0x14, 0x00, 0x54, 0x01, 0x00, 0x00, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write37[] = {0x08, 0x00, 0x14, 0x00, 0x56, 0x01, 0x00, 0x00, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write38[] = {0x0C, 0x00, 0x14, 0x00, 0x58, 0x01, 0x00, 0x00, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write39[] = {0x0A, 0x00, 0x32, 0x00, 0xF1, 0x02, 0x01, 0x00, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static const unsigned char fix41_write40[] = {0x0D, 0x00, 0x32, 0x00, 0xF3, 0x02, 0x01, 0x00, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static const unsigned char fix41_write41[] = {0x11, 0x00, 0x32, 0x00, 0xF5, 0x02, 0x01, 0x00, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static const unsigned char fix41_write42[] = {0x12, 0x00, 0x32, 0x00, 0x0F, 0x01, 0x00, 0x00, 0x2D, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write43[] = {0x15, 0x00, 0x32, 0x00, 0x0E, 0x01, 0x00, 0x00, 0x2D, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write44[] = {0x19, 0x00, 0x32, 0x00, 0x0D, 0x01, 0x00, 0x00, 0x2D, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write45[] = {0x19, 0x00, 0x50, 0x00, 0x71, 0x00, 0x00, 0x00, 0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0xC8, 0x42, 0x00, 0x00, 0x00};
static const unsigned char fix41_write46[] = {0x1C, 0x00, 0x50, 0x00, 0x74, 0x00, 0x00, 0x00, 0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0xC8, 0x42, 0x00, 0x00, 0x00};
static const unsigned char fix41_write47[] = {0x20, 0x00, 0x50, 0x00, 0x77, 0x00, 0x00, 0x00, 0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0xC8, 0x42, 0x00, 0x00, 0x00};
static const unsigned char fix41_write48[] = {0x22, 0x00, 0x64, 0x00, 0x37, 0x01, 0x00, 0x00, 0x41, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write49[] = {0x25, 0x00, 0x64, 0x00, 0x38, 0x01, 0x00, 0x00, 0x41, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write50[] = {0x29, 0x00, 0x64, 0x00, 0x39, 0x01, 0x00, 0x00, 0x41, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write51[] = {0x05, 0x00, 0x1E, 0x00, 0xF8, 0x02, 0x01, 0x00, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static const unsigned char fix41_write52[] = {0x08, 0x00, 0x1E, 0x00, 0xFA, 0x02, 0x01, 0x00, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static const unsigned char fix41_write53[] = {0x0C, 0x00, 0x1E, 0x00, 0xFC, 0x02, 0x01, 0x00, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static const unsigned char fix41_write54[] = {0x0A, 0x00, 0x32, 0x00, 0x18, 0x03, 0x01, 0x00, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static const unsigned char fix41_write55[] = {0x0D, 0x00, 0x32, 0x00, 0x1A, 0x03, 0x01, 0x00, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static const unsigned char fix41_write56[] = {0x11, 0x00, 0x32, 0x00, 0x1C, 0x03, 0x01, 0x00, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static const unsigned char fix41_write57[] = {0x14, 0x00, 0x50, 0x00, 0xF8, 0x00, 0x00, 0x00, 0x37, 0x00, 0x00, 0x00, 0x00, 0x00, 0xC8, 0x42, 0x00, 0x00, 0x00};
static const unsigned char fix41_write58[] = {0x17, 0x00, 0x50, 0x00, 0xF5, 0x00, 0x00, 0x00, 0x37, 0x00, 0x00, 0x00, 0x00, 0x00, 0xC8, 0x42, 0x00, 0x00, 0x00};
static const unsigned char fix41_write59[] = {0x1B, 0x00, 0x50, 0x00, 0xF2, 0x00, 0x00, 0x00, 0x37, 0x00, 0x00, 0x00, 0x00, 0x00, 0xC8, 0x42, 0x00, 0x00, 0x00};
static const unsigned char fix41_write60[] = {0x1B, 0x00, 0x5A, 0x00, 0x06, 0x03, 0x01, 0x00, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static const unsigned char fix41_write61[] = {0x1E, 0x00, 0x5A, 0x00, 0x08, 0x03, 0x01, 0x00, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static const unsigned char fix41_write62[] = {0x22, 0x00, 0x5A, 0x00, 0x0A, 0x03, 0x01, 0x00, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static const unsigned char fix41_write63[] = {0x20, 0x00, 0x64, 0x00, 0x45, 0x01, 0x00, 0x00, 0x4B, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write64[] = {0x23, 0x00, 0x64, 0x00, 0x43, 0x01, 0x00, 0x00, 0x4B, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write65[] = {0x27, 0x00, 0x64, 0x00, 0x41, 0x01, 0x00, 0x00, 0x4B, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write66[] = {0x07, 0x00, 0x1E, 0x00, 0x00, 0x00, 0x01, 0x00, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static const unsigned char fix41_write67[] = {0x0A, 0x00, 0x1E, 0x00, 0x00, 0x00, 0x01, 0x00, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static const unsigned char fix41_write68[] = {0x0E, 0x00, 0x1E, 0x00, 0x00, 0x00, 0x01, 0x00, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static const unsigned char fix41_write69[] = {0x0A, 0x00, 0x3C, 0x00, 0x54, 0x00, 0x00, 0x00, 0x2D, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write70[] = {0x0D, 0x00, 0x3C, 0x00, 0x53, 0x00, 0x00, 0x00, 0x2D, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write71[] = {0x11, 0x00, 0x3C, 0x00, 0x52, 0x00, 0x00, 0x00, 0x2D, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write72[] = {0x15, 0x00, 0x50, 0x00, 0x69, 0x00, 0x00, 0x00, 0x4B, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write73[] = {0x18, 0x00, 0x50, 0x00, 0x67, 0x00, 0x00, 0x00, 0x4B, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write74[] = {0x1C, 0x00, 0x50, 0x00, 0x62, 0x00, 0x00, 0x00, 0x4B, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write75[] = {0x1C, 0x00, 0x5A, 0x00, 0xAD, 0x00, 0x00, 0x00, 0x4B, 0x00, 0x00, 0x00, 0x00, 0x00, 0x70, 0x42, 0x00, 0x00, 0x00};
static const unsigned char fix41_write76[] = {0x1F, 0x00, 0x5A, 0x00, 0xAA, 0x00, 0x00, 0x00, 0x4B, 0x00, 0x00, 0x00, 0x00, 0x00, 0x70, 0x42, 0x00, 0x00, 0x00};
static const unsigned char fix41_write77[] = {0x23, 0x00, 0x5A, 0x00, 0xBA, 0x00, 0x00, 0x00, 0x4B, 0x00, 0x00, 0x00, 0x00, 0x00, 0x70, 0x42, 0x00, 0x00, 0x00};
static const unsigned char fix41_write78[] = {0x25, 0x00, 0x6E, 0x00, 0x4A, 0x00, 0x00, 0x00, 0x37, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write79[] = {0x28, 0x00, 0x6E, 0x00, 0x2D, 0x00, 0x00, 0x00, 0x37, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write80[] = {0x2C, 0x00, 0x6E, 0x00, 0x49, 0x00, 0x00, 0x00, 0x37, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write81[] = {0x08, 0x00, 0x1E, 0x00, 0x00, 0x00, 0x01, 0x00, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static const unsigned char fix41_write82[] = {0x0B, 0x00, 0x1E, 0x00, 0x00, 0x00, 0x01, 0x00, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static const unsigned char fix41_write83[] = {0x0F, 0x00, 0x1E, 0x00, 0x00, 0x00, 0x01, 0x00, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static const unsigned char fix41_write84[] = {0x08, 0x00, 0x1E, 0x00, 0xD3, 0x00, 0x00, 0x00, 0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write85[] = {0x0B, 0x00, 0x1E, 0x00, 0xAD, 0x02, 0x00, 0x00, 0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write86[] = {0x0F, 0x00, 0x1E, 0x00, 0xB2, 0x02, 0x00, 0x00, 0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write87[] = {0x11, 0x00, 0x64, 0x00, 0xFF, 0x02, 0x01, 0x00, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static const unsigned char fix41_write88[] = {0x14, 0x00, 0x64, 0x00, 0x01, 0x03, 0x01, 0x00, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static const unsigned char fix41_write89[] = {0x19, 0x00, 0x64, 0x00, 0x03, 0x03, 0x01, 0x00, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static const unsigned char fix41_write90[] = {0x15, 0x00, 0x5A, 0x00, 0x84, 0x01, 0x00, 0x00, 0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write91[] = {0x18, 0x00, 0x5A, 0x00, 0x87, 0x01, 0x00, 0x00, 0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write92[] = {0x1C, 0x00, 0x5A, 0x00, 0x8A, 0x01, 0x00, 0x00, 0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write93[] = {0x22, 0x00, 0x73, 0x00, 0xE8, 0x00, 0x00, 0x00, 0xA0, 0x00, 0x00, 0x00, 0x00, 0x00, 0xC8, 0x42, 0x00, 0x00, 0x00};
static const unsigned char fix41_write94[] = {0x25, 0x00, 0x73, 0x00, 0xE5, 0x00, 0x00, 0x00, 0xA0, 0x00, 0x00, 0x00, 0x00, 0x00, 0xC8, 0x42, 0x00, 0x00, 0x00};
static const unsigned char fix41_write95[] = {0x29, 0x00, 0x73, 0x00, 0xE2, 0x00, 0x00, 0x00, 0xA0, 0x00, 0x00, 0x00, 0x00, 0x00, 0xC8, 0x42, 0x00, 0x00, 0x00};
static const unsigned char fix41_write96[] = {0x32, 0x00, 0x46, 0x00, 0xD8, 0x02, 0x00, 0x00, 0x41, 0x00, 0x00, 0x00, 0x00, 0x00, 0x48, 0x42, 0x00, 0x00, 0x00};
static const unsigned char fix41_write97[] = {0x37, 0x00, 0x5A, 0x00, 0xEE, 0x02, 0x00, 0x00, 0x4B, 0x00, 0x00, 0x00, 0x00, 0x00, 0x48, 0x42, 0x00, 0x00, 0x00};
static const unsigned char fix41_write98[] = {0x30, 0x00, 0x50, 0x00, 0xB9, 0x02, 0x00, 0x00, 0x69, 0x00, 0x00, 0x00, 0x00, 0x00, 0xC8, 0x42, 0x00, 0x00, 0x00};
static const unsigned char fix41_write99[] = {0x2F, 0x00, 0x3C, 0x00, 0xBC, 0x02, 0x00, 0x00, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0xC8, 0x42, 0x00, 0x00, 0x00};
static const unsigned char fix41_write100[] = {0x03, 0x00, 0x0A, 0x00, 0x9F, 0x02};
static const unsigned char fix41_write101[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write102[] = {0x36, 0x00, 0x50, 0x00, 0xE9, 0x02, 0x00, 0x00, 0x50, 0x00, 0x00, 0x00, 0x00, 0x00, 0xC8, 0x42, 0x00, 0x00, 0x00};
static const unsigned char fix41_write103[] = {0x39, 0x00, 0x64, 0x00, 0x9E, 0x02, 0x00, 0x00, 0x37, 0x00, 0x00, 0x00, 0x00, 0x00, 0xC8, 0x42, 0x00, 0x00, 0x00};
static const unsigned char fix41_write104[] = {0x3B, 0x00, 0x64, 0x00, 0xC1, 0x02, 0x00, 0x00, 0x32, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43};
static const unsigned char fix41_write105[] = {0x0C, 0x03};
static const unsigned char fix41_write106[] = {0x1E, 0x00, 0x32, 0x00, 0x8A, 0x02};
static const unsigned char fix41_write107[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write108[] = {0x1E, 0x00, 0x32, 0x00, 0x8B, 0x02};
static const unsigned char fix41_write109[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write110[] = {0x1E, 0x00, 0x32, 0x00, 0x8C, 0x02};
static const unsigned char fix41_write111[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write112[] = {0x1E, 0x00, 0x32, 0x00, 0x8D, 0x02};
static const unsigned char fix41_write113[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write114[] = {0x1E, 0x00, 0x32, 0x00, 0x8E, 0x02};
static const unsigned char fix41_write115[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write116[] = {0x1E, 0x00, 0x32, 0x00, 0x8F, 0x02};
static const unsigned char fix41_write117[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write118[] = {0x1E, 0x00, 0x32, 0x00, 0x90, 0x02};
static const unsigned char fix41_write119[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write120[] = {0x1E, 0x00, 0x32, 0x00, 0x91, 0x02};
static const unsigned char fix41_write121[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write122[] = {0x1E, 0x00, 0x32, 0x00, 0x92, 0x02};
static const unsigned char fix41_write123[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write124[] = {0x1E, 0x00, 0x32, 0x00, 0x93, 0x02};
static const unsigned char fix41_write125[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write126[] = {0x1E, 0x00, 0x32, 0x00, 0x94, 0x02};
static const unsigned char fix41_write127[] = {0x0C, 0x03};
static const unsigned char fix41_write128[] = {0x14, 0x03};
static const unsigned char fix41_write129[] = {0xD1, 0x01};
static const unsigned char fix41_write130[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write131[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write132[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write133[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write134[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write135[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write136[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write137[] = {0x1E, 0x00, 0x64, 0x00, 0x94, 0x00, 0x00, 0x00, 0x1E, 0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x43, 0x00, 0x00, 0x00};
static const unsigned char fix41_write138[] = {0x32, 0x00, 0x80, 0x02};
static const unsigned char fix41_write139[] = {0x00};
static const unsigned char fix41_write140[] = {0x82, 0x02};
static const unsigned char fix41_write141[] = {0x84, 0x02};
static const unsigned char fix41_write142[] = {0x03, 0x00, 0x14, 0x00, 0xD6, 0x03};
static const unsigned char fix41_write143[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write144[] = {0x03, 0x00, 0x14, 0x00, 0xE1, 0x03};
static const unsigned char fix41_write145[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write146[] = {0x03, 0x00, 0x14, 0x00, 0xF9, 0x03};
static const unsigned char fix41_write147[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write148[] = {0x03, 0x00, 0x14, 0x00, 0xE1, 0x03};
static const unsigned char fix41_write149[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write150[] = {0x03, 0x00, 0x14, 0x00, 0xEE, 0x03};
static const unsigned char fix41_write151[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write152[] = {0x03, 0x00, 0x14, 0x00, 0xEF, 0x03};
static const unsigned char fix41_write153[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write154[] = {0x03, 0x00, 0x14, 0x00, 0xE4, 0x03};
static const unsigned char fix41_write155[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write156[] = {0x03, 0x00, 0x14, 0x00, 0xC2, 0x03};
static const unsigned char fix41_write157[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write158[] = {0x03, 0x00, 0x14, 0x00, 0xE0, 0x03};
static const unsigned char fix41_write159[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write160[] = {0x03, 0x00, 0x14, 0x00, 0xCA, 0x03};
static const unsigned char fix41_write161[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write162[] = {0x03, 0x00, 0x14, 0x00, 0xAA, 0x03};
static const unsigned char fix41_write163[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write164[] = {0x03, 0x00, 0x14, 0x00, 0xAB, 0x03};
static const unsigned char fix41_write165[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write166[] = {0x03, 0x00, 0x14, 0x00, 0xEE, 0x03};
static const unsigned char fix41_write167[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write168[] = {0x03, 0x00, 0x14, 0x00, 0xEE, 0x03};
static const unsigned char fix41_write169[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write170[] = {0x03, 0x00, 0x14, 0x00, 0x7A, 0x03};
static const unsigned char fix41_write171[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write172[] = {0x03, 0x00, 0x14, 0x00, 0xA2, 0x03};
static const unsigned char fix41_write173[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write174[] = {0x03, 0x00, 0x14, 0x00, 0xB9, 0x03};
static const unsigned char fix41_write175[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write176[] = {0x03, 0x00, 0x14, 0x00, 0x45, 0x03};
static const unsigned char fix41_write177[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write178[] = {0x03, 0x00, 0x14, 0x00, 0x99, 0x03};
static const unsigned char fix41_write179[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write180[] = {0x03, 0x00, 0x14, 0x00, 0xB1, 0x03};
static const unsigned char fix41_write181[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write182[] = {0x03, 0x00, 0x14, 0x00, 0xC7, 0x03};
static const unsigned char fix41_write183[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write184[] = {0x03, 0x00, 0x14, 0x00, 0xDD, 0x03};
static const unsigned char fix41_write185[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write186[] = {0x03, 0x00, 0x14, 0x00, 0x84, 0x03};
static const unsigned char fix41_write187[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write188[] = {0x03, 0x00, 0x14, 0x00, 0x7A, 0x03};
static const unsigned char fix41_write189[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write190[] = {0x03, 0x00, 0x14, 0x00, 0x7F, 0x03};
static const unsigned char fix41_write191[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write192[] = {0x03, 0x00, 0x14, 0x00, 0x38, 0x03};
static const unsigned char fix41_write193[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write194[] = {0x03, 0x00, 0x14, 0x00, 0x82, 0x03};
static const unsigned char fix41_write195[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write196[] = {0x03, 0x00, 0x14, 0x00, 0xEB, 0x03};
static const unsigned char fix41_write197[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write198[] = {0x03, 0x00, 0x14, 0x00, 0x7C, 0x03};
static const unsigned char fix41_write199[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write200[] = {0x03, 0x00, 0x14, 0x00, 0xD2, 0x03};
static const unsigned char fix41_write201[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write202[] = {0x03, 0x00, 0x14, 0x00, 0x5D, 0x02};
static const unsigned char fix41_write203[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write204[] = {0x03, 0x00, 0x14, 0x00, 0x70, 0x03};
static const unsigned char fix41_write205[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write206[] = {0x03, 0x00, 0x14, 0x00, 0x54, 0x03};
static const unsigned char fix41_write207[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write208[] = {0x03, 0x00, 0x14, 0x00, 0x10, 0x02};
static const unsigned char fix41_write209[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write210[] = {0x03, 0x00, 0x14, 0x00, 0x64, 0x03};
static const unsigned char fix41_write211[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write212[] = {0x03, 0x00, 0x14, 0x00, 0xE3, 0x03};
static const unsigned char fix41_write213[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write214[] = {0x03, 0x00, 0x14, 0x00, 0x40, 0x02};
static const unsigned char fix41_write215[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write216[] = {0x03, 0x00, 0x14, 0x00, 0x31, 0x02};
static const unsigned char fix41_write217[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write218[] = {0x03, 0x00, 0x14, 0x00, 0x45, 0x02};
static const unsigned char fix41_write219[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write220[] = {0x03, 0x00, 0x14, 0x00, 0x6B, 0x03};
static const unsigned char fix41_write221[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write222[] = {0x03, 0x00, 0x14, 0x00, 0xA8, 0x03};
static const unsigned char fix41_write223[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write224[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write225[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write226[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write227[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write228[] = {0x03, 0x00, 0x14, 0x00, 0x5C, 0x03};
static const unsigned char fix41_write229[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write230[] = {0x03, 0x00, 0x14, 0x00, 0x63, 0x03};
static const unsigned char fix41_write231[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write232[] = {0x03, 0x00, 0x14, 0x00, 0x27, 0x03};
static const unsigned char fix41_write233[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write234[] = {0x03, 0x00, 0x14, 0x00, 0xAE, 0x03};
static const unsigned char fix41_write235[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write236[] = {0x03, 0x00, 0x14, 0x00, 0xAB, 0x03};
static const unsigned char fix41_write237[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write238[] = {0x03, 0x00, 0x14, 0x00, 0x3B, 0x02};
static const unsigned char fix41_write239[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write240[] = {0x03, 0x00, 0x14, 0x00, 0xE2, 0x03};
static const unsigned char fix41_write241[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write242[] = {0x03, 0x00, 0x14, 0x00, 0xCE, 0x02};
static const unsigned char fix41_write243[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write244[] = {0x03, 0x00, 0x14, 0x00, 0x18, 0x02};
static const unsigned char fix41_write245[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write246[] = {0x03, 0x00, 0x14, 0x00, 0xA7, 0x03};
static const unsigned char fix41_write247[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write248[] = {0x03, 0x00, 0x01, 0x00, 0x34, 0x03};
static const unsigned char fix41_write249[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write250[] = {0x03, 0x00, 0x14, 0x00, 0x31, 0x03};
static const unsigned char fix41_write251[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write252[] = {0x03, 0x00, 0x14, 0x00, 0x42, 0x03};
static const unsigned char fix41_write253[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write254[] = {0x03, 0x00, 0x14, 0x00, 0xE3, 0x03};
static const unsigned char fix41_write255[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write256[] = {0x03, 0x00, 0x14, 0x00, 0x5A, 0x03};
static const unsigned char fix41_write257[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write258[] = {0x03, 0x00, 0x14, 0x00, 0xDB, 0x03};
static const unsigned char fix41_write259[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write260[] = {0x03, 0x00, 0x14, 0x00, 0x5F, 0x03};
static const unsigned char fix41_write261[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write262[] = {0x03, 0x00, 0x14, 0x00, 0x58, 0x03};
static const unsigned char fix41_write263[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write264[] = {0x03, 0x00, 0x14, 0x00, 0x63, 0x02};
static const unsigned char fix41_write265[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write266[] = {0x03, 0x00, 0x14, 0x00, 0x65, 0x02};
static const unsigned char fix41_write267[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write268[] = {0x03, 0x00, 0x14, 0x00, 0x6B, 0x03};
static const unsigned char fix41_write269[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write270[] = {0x03, 0x00, 0x14, 0x00, 0x48, 0x03};
static const unsigned char fix41_write271[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write272[] = {0x03, 0x00, 0x14, 0x00, 0x75, 0x03};
static const unsigned char fix41_write273[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write274[] = {0x03, 0x00, 0x14, 0x00, 0x2A, 0x03};
static const unsigned char fix41_write275[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write276[] = {0x03, 0x00, 0x14, 0x00, 0x58, 0x02};
static const unsigned char fix41_write277[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write278[] = {0x03, 0x00, 0x14, 0x00, 0x58, 0x02};
static const unsigned char fix41_write279[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write280[] = {0x03, 0x00, 0x14, 0x00, 0x51, 0x02};
static const unsigned char fix41_write281[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write282[] = {0x81};
static const unsigned char fix41_write283[] = {0x03, 0x00, 0x14, 0x00, 0x24, 0x03};
static const unsigned char fix41_write284[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write285[] = {0x2A, 0x02};
static const unsigned char fix41_write286[] = {0x03, 0x00, 0x14, 0x00, 0x26, 0x02};
static const unsigned char fix41_write287[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write288[] = {0x03, 0x00, 0x14, 0x00, 0x28, 0x02};
static const unsigned char fix41_write289[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write290[] = {0x03, 0x00, 0x14, 0x00, 0xB0, 0x03};
static const unsigned char fix41_write291[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write292[] = {0x03, 0x00, 0x14, 0x00, 0x08, 0x02};
static const unsigned char fix41_write293[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write294[] = {0x03, 0x00, 0x14, 0x00, 0xB6, 0x03};
static const unsigned char fix41_write295[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write296[] = {0x03, 0x00, 0x14, 0x00, 0x37, 0x02};
static const unsigned char fix41_write297[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write298[] = {0x03, 0x00, 0x14, 0x00, 0x98, 0x02};
static const unsigned char fix41_write299[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write300[] = {0x03, 0x00, 0x14, 0x00, 0x9D, 0x03};
static const unsigned char fix41_write301[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write302[] = {0x03, 0x00, 0x14, 0x00, 0x9E, 0x03};
static const unsigned char fix41_write303[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write304[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write305[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write306[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write307[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write308[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write309[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write310[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write311[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write312[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write313[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write314[] = {0xFA, 0x43};
static const unsigned char fix41_write315[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write316[] = {0x03, 0x00, 0x14, 0x00, 0x8C, 0x03};
static const unsigned char fix41_write317[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write318[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write319[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write320[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write321[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write322[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write323[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write324[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write325[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write326[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write327[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write328[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write329[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write330[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write331[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write332[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write333[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write334[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write335[] = {0x03, 0x00, 0x14};
static const unsigned char fix41_write336[] = {0x03, 0x00, 0x14, 0x00, 0xF2, 0x01};
static const unsigned char fix41_write337[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write338[] = {0x03, 0x00, 0x14, 0x00, 0xF7, 0x03};
static const unsigned char fix41_write339[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write340[] = {0x03, 0x00, 0x14, 0x00, 0x9A, 0x02};
static const unsigned char fix41_write341[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write342[] = {0x03, 0x00, 0x14, 0x00, 0x03, 0x02};
static const unsigned char fix41_write343[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write344[] = {0x03, 0x00, 0x14, 0x00, 0x04, 0x02};
static const unsigned char fix41_write345[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write346[] = {0x03, 0x00, 0x14, 0x00, 0xFD, 0x01};
static const unsigned char fix41_write347[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write348[] = {0x03, 0x00, 0x14, 0x00, 0xC1, 0x01};
static const unsigned char fix41_write349[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write350[] = {0x03, 0x00, 0x14, 0x00, 0xB6, 0x01};
static const unsigned char fix41_write351[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write352[] = {0x03, 0x00, 0x14, 0x00, 0xD5, 0x03};
static const unsigned char fix41_write353[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write354[] = {0x03, 0x00, 0x14, 0x00, 0xF2, 0x01};
static const unsigned char fix41_write355[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write356[] = {0x03, 0x00, 0x14, 0x00, 0xFE, 0x01};
static const unsigned char fix41_write357[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write358[] = {0x03, 0x00, 0x14, 0x00, 0xF8, 0x03};
static const unsigned char fix41_write359[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write360[] = {0x03, 0x00, 0x14, 0x00, 0x8B, 0x03};
static const unsigned char fix41_write361[] = {0x00, 0x00, 0x00};
static const unsigned char fix41_write362[] = {0x03, 0x00, 0x14, 0x00, 0xF7, 0x03};
static const unsigned char fix41_write363[] = {0x00, 0x00, 0x00};
static const DiscFixStep fix41_steps[] = {
    {0u, 524u, NULL},
    {0u, 16u, fix41_write0},
    {268u, 62u, NULL},
    {0u, 1u, fix41_write1},
    {331u, 23u, NULL},
    {0u, 1u, fix41_write2},
    {355u, 169u, NULL},
    {0u, 16u, fix41_write3},
    {268u, 62u, NULL},
    {0u, 1u, fix41_write4},
    {331u, 23u, NULL},
    {0u, 1u, fix41_write5},
    {355u, 15u, NULL},
    {0u, 1u, fix41_write6},
    {371u, 23u, NULL},
    {0u, 2u, fix41_write7},
    {940u, 128u, NULL},
    {0u, 19u, fix41_write8},
    {1087u, 253u, NULL},
    {0u, 19u, fix41_write9},
    {1359u, 253u, NULL},
    {0u, 19u, fix41_write10},
    {1631u, 253u, NULL},
    {0u, 19u, fix41_write11},
    {1903u, 253u, NULL},
    {0u, 19u, fix41_write12},
    {2175u, 253u, NULL},
    {0u, 19u, fix41_write13},
    {2447u, 253u, NULL},
    {0u, 19u, fix41_write14},
    {2719u, 253u, NULL},
    {0u, 19u, fix41_write15},
    {2991u, 253u, NULL},
    {0u, 19u, fix41_write16},
    {3263u, 253u, NULL},
    {0u, 19u, fix41_write17},
    {3535u, 253u, NULL},
    {0u, 19u, fix41_write18},
    {3807u, 253u, NULL},
    {0u, 19u, fix41_write19},
    {4079u, 253u, NULL},
    {0u, 19u, fix41_write20},
    {4351u, 253u, NULL},
    {0u, 19u, fix41_write21},
    {4623u, 253u, NULL},
    {0u, 19u, fix41_write22},
    {4895u, 253u, NULL},
    {0u, 19u, fix41_write23},
    {5167u, 253u, NULL},
    {0u, 19u, fix41_write24},
    {5439u, 253u, NULL},
    {0u, 19u, fix41_write25},
    {5711u, 253u, NULL},
    {0u, 19u, fix41_write26},
    {5983u, 253u, NULL},
    {0u, 19u, fix41_write27},
    {6255u, 253u, NULL},
    {0u, 19u, fix41_write28},
    {6527u, 253u, NULL},
    {0u, 19u, fix41_write29},
    {6799u, 253u, NULL},
    {0u, 19u, fix41_write30},
    {7071u, 253u, NULL},
    {0u, 19u, fix41_write31},
    {7343u, 253u, NULL},
    {0u, 19u, fix41_write32},
    {7615u, 253u, NULL},
    {0u, 19u, fix41_write33},
    {7887u, 253u, NULL},
    {0u, 19u, fix41_write34},
    {8159u, 253u, NULL},
    {0u, 19u, fix41_write35},
    {8431u, 253u, NULL},
    {0u, 19u, fix41_write36},
    {8703u, 253u, NULL},
    {0u, 19u, fix41_write37},
    {8975u, 253u, NULL},
    {0u, 19u, fix41_write38},
    {9247u, 253u, NULL},
    {0u, 19u, fix41_write39},
    {9519u, 253u, NULL},
    {0u, 19u, fix41_write40},
    {9791u, 253u, NULL},
    {0u, 19u, fix41_write41},
    {10063u, 253u, NULL},
    {0u, 19u, fix41_write42},
    {10335u, 253u, NULL},
    {0u, 19u, fix41_write43},
    {10607u, 253u, NULL},
    {0u, 19u, fix41_write44},
    {10879u, 253u, NULL},
    {0u, 19u, fix41_write45},
    {11151u, 253u, NULL},
    {0u, 19u, fix41_write46},
    {11423u, 253u, NULL},
    {0u, 19u, fix41_write47},
    {11695u, 253u, NULL},
    {0u, 19u, fix41_write48},
    {11967u, 253u, NULL},
    {0u, 19u, fix41_write49},
    {12239u, 253u, NULL},
    {0u, 19u, fix41_write50},
    {12511u, 253u, NULL},
    {0u, 19u, fix41_write51},
    {12783u, 253u, NULL},
    {0u, 19u, fix41_write52},
    {13055u, 253u, NULL},
    {0u, 19u, fix41_write53},
    {13327u, 253u, NULL},
    {0u, 19u, fix41_write54},
    {13599u, 253u, NULL},
    {0u, 19u, fix41_write55},
    {13871u, 253u, NULL},
    {0u, 19u, fix41_write56},
    {14143u, 253u, NULL},
    {0u, 19u, fix41_write57},
    {14415u, 253u, NULL},
    {0u, 19u, fix41_write58},
    {14687u, 253u, NULL},
    {0u, 19u, fix41_write59},
    {14959u, 253u, NULL},
    {0u, 19u, fix41_write60},
    {15231u, 253u, NULL},
    {0u, 19u, fix41_write61},
    {15503u, 253u, NULL},
    {0u, 19u, fix41_write62},
    {15775u, 253u, NULL},
    {0u, 19u, fix41_write63},
    {16047u, 253u, NULL},
    {0u, 19u, fix41_write64},
    {16319u, 253u, NULL},
    {0u, 19u, fix41_write65},
    {16591u, 253u, NULL},
    {0u, 19u, fix41_write66},
    {16863u, 253u, NULL},
    {0u, 19u, fix41_write67},
    {17135u, 253u, NULL},
    {0u, 19u, fix41_write68},
    {17407u, 253u, NULL},
    {0u, 19u, fix41_write69},
    {17679u, 253u, NULL},
    {0u, 19u, fix41_write70},
    {17951u, 253u, NULL},
    {0u, 19u, fix41_write71},
    {18223u, 253u, NULL},
    {0u, 19u, fix41_write72},
    {18495u, 253u, NULL},
    {0u, 19u, fix41_write73},
    {18767u, 253u, NULL},
    {0u, 19u, fix41_write74},
    {19039u, 253u, NULL},
    {0u, 19u, fix41_write75},
    {19311u, 253u, NULL},
    {0u, 19u, fix41_write76},
    {19583u, 253u, NULL},
    {0u, 19u, fix41_write77},
    {19855u, 253u, NULL},
    {0u, 19u, fix41_write78},
    {20127u, 253u, NULL},
    {0u, 19u, fix41_write79},
    {20399u, 253u, NULL},
    {0u, 19u, fix41_write80},
    {20671u, 253u, NULL},
    {0u, 19u, fix41_write81},
    {20943u, 253u, NULL},
    {0u, 19u, fix41_write82},
    {21215u, 253u, NULL},
    {0u, 19u, fix41_write83},
    {21487u, 253u, NULL},
    {0u, 19u, fix41_write84},
    {21759u, 253u, NULL},
    {0u, 19u, fix41_write85},
    {22031u, 253u, NULL},
    {0u, 19u, fix41_write86},
    {22303u, 253u, NULL},
    {0u, 19u, fix41_write87},
    {22575u, 253u, NULL},
    {0u, 19u, fix41_write88},
    {22847u, 253u, NULL},
    {0u, 19u, fix41_write89},
    {23119u, 253u, NULL},
    {0u, 19u, fix41_write90},
    {23391u, 253u, NULL},
    {0u, 19u, fix41_write91},
    {23663u, 253u, NULL},
    {0u, 19u, fix41_write92},
    {23935u, 253u, NULL},
    {0u, 19u, fix41_write93},
    {24207u, 253u, NULL},
    {0u, 19u, fix41_write94},
    {24479u, 253u, NULL},
    {0u, 19u, fix41_write95},
    {24751u, 253u, NULL},
    {0u, 19u, fix41_write96},
    {25023u, 253u, NULL},
    {0u, 19u, fix41_write97},
    {25295u, 253u, NULL},
    {0u, 19u, fix41_write98},
    {25567u, 253u, NULL},
    {0u, 19u, fix41_write99},
    {25839u, 253u, NULL},
    {0u, 6u, fix41_write100},
    {26098u, 10u, NULL},
    {0u, 3u, fix41_write101},
    {26111u, 253u, NULL},
    {0u, 19u, fix41_write102},
    {26383u, 253u, NULL},
    {0u, 19u, fix41_write103},
    {26655u, 253u, NULL},
    {0u, 16u, fix41_write104},
    {30460u, 260u, NULL},
    {0u, 2u, fix41_write105},
    {30722u, 14u, NULL},
    {27200u, 252u, NULL},
    {0u, 6u, fix41_write106},
    {27458u, 10u, NULL},
    {0u, 3u, fix41_write107},
    {27471u, 253u, NULL},
    {0u, 6u, fix41_write108},
    {27730u, 10u, NULL},
    {0u, 3u, fix41_write109},
    {27743u, 253u, NULL},
    {0u, 6u, fix41_write110},
    {28002u, 10u, NULL},
    {0u, 3u, fix41_write111},
    {28015u, 253u, NULL},
    {0u, 6u, fix41_write112},
    {28274u, 10u, NULL},
    {0u, 3u, fix41_write113},
    {28287u, 253u, NULL},
    {0u, 6u, fix41_write114},
    {28546u, 10u, NULL},
    {0u, 3u, fix41_write115},
    {28559u, 253u, NULL},
    {0u, 6u, fix41_write116},
    {28818u, 10u, NULL},
    {0u, 3u, fix41_write117},
    {28831u, 253u, NULL},
    {0u, 6u, fix41_write118},
    {29090u, 10u, NULL},
    {0u, 3u, fix41_write119},
    {29103u, 253u, NULL},
    {0u, 6u, fix41_write120},
    {29362u, 10u, NULL},
    {0u, 3u, fix41_write121},
    {29375u, 253u, NULL},
    {0u, 6u, fix41_write122},
    {29634u, 10u, NULL},
    {0u, 3u, fix41_write123},
    {29647u, 253u, NULL},
    {0u, 6u, fix41_write124},
    {29906u, 10u, NULL},
    {0u, 3u, fix41_write125},
    {29919u, 253u, NULL},
    {0u, 6u, fix41_write126},
    {30178u, 10u, NULL},
    {30460u, 260u, NULL},
    {0u, 2u, fix41_write127},
    {30722u, 270u, NULL},
    {0u, 2u, fix41_write128},
    {30994u, 270u, NULL},
    {0u, 2u, fix41_write129},
    {31266u, 102u, NULL},
    {48u, 184u, NULL},
    {8u, 40u, NULL},
    {40u, 48u, NULL},
    {1176u, 50u, NULL},
    {17300u, 80u, NULL},
    {48u, 34u, NULL},
    {0u, 3u, fix41_write130},
    {85u, 17u, NULL},
    {8u, 40u, NULL},
    {40u, 48u, NULL},
    {1176u, 50u, NULL},
    {17300u, 80u, NULL},
    {48u, 34u, NULL},
    {0u, 3u, fix41_write131},
    {85u, 17u, NULL},
    {8u, 40u, NULL},
    {40u, 232u, NULL},
    {8u, 40u, NULL},
    {40u, 232u, NULL},
    {8u, 40u, NULL},
    {40u, 212u, NULL},
    {0u, 3u, fix41_write132},
    {255u, 17u, NULL},
    {8u, 40u, NULL},
    {40u, 212u, NULL},
    {0u, 3u, fix41_write133},
    {255u, 17u, NULL},
    {8u, 40u, NULL},
    {40u, 212u, NULL},
    {0u, 3u, fix41_write134},
    {255u, 17u, NULL},
    {8u, 40u, NULL},
    {40u, 48u, NULL},
    {1176u, 50u, NULL},
    {17300u, 80u, NULL},
    {48u, 34u, NULL},
    {0u, 3u, fix41_write135},
    {85u, 17u, NULL},
    {8u, 40u, NULL},
    {40u, 48u, NULL},
    {1176u, 50u, NULL},
    {17300u, 80u, NULL},
    {48u, 34u, NULL},
    {0u, 3u, fix41_write136},
    {85u, 17u, NULL},
    {33728u, 252u, NULL},
    {0u, 19u, fix41_write137},
    {33999u, 255u, NULL},
    {0u, 4u, fix41_write138},
    {34258u, 12u, NULL},
    {0u, 1u, fix41_write139},
    {34271u, 257u, NULL},
    {0u, 2u, fix41_write140},
    {34530u, 270u, NULL},
    {0u, 2u, fix41_write141},
    {34802u, 266u, NULL},
    {0u, 6u, fix41_write142},
    {35074u, 10u, NULL},
    {0u, 3u, fix41_write143},
    {35087u, 253u, NULL},
    {0u, 6u, fix41_write144},
    {35346u, 10u, NULL},
    {0u, 3u, fix41_write145},
    {35359u, 253u, NULL},
    {0u, 6u, fix41_write146},
    {35618u, 10u, NULL},
    {0u, 3u, fix41_write147},
    {35631u, 253u, NULL},
    {0u, 6u, fix41_write148},
    {35890u, 10u, NULL},
    {0u, 3u, fix41_write149},
    {35903u, 253u, NULL},
    {0u, 6u, fix41_write150},
    {36162u, 10u, NULL},
    {0u, 3u, fix41_write151},
    {36175u, 253u, NULL},
    {0u, 6u, fix41_write152},
    {36434u, 10u, NULL},
    {0u, 3u, fix41_write153},
    {36447u, 253u, NULL},
    {0u, 6u, fix41_write154},
    {36706u, 10u, NULL},
    {0u, 3u, fix41_write155},
    {36719u, 253u, NULL},
    {0u, 6u, fix41_write156},
    {36978u, 10u, NULL},
    {0u, 3u, fix41_write157},
    {36991u, 253u, NULL},
    {0u, 6u, fix41_write158},
    {37250u, 10u, NULL},
    {0u, 3u, fix41_write159},
    {37263u, 253u, NULL},
    {0u, 6u, fix41_write160},
    {37522u, 10u, NULL},
    {0u, 3u, fix41_write161},
    {37535u, 253u, NULL},
    {0u, 6u, fix41_write162},
    {37794u, 10u, NULL},
    {0u, 3u, fix41_write163},
    {37807u, 253u, NULL},
    {0u, 6u, fix41_write164},
    {38066u, 10u, NULL},
    {0u, 3u, fix41_write165},
    {38079u, 253u, NULL},
    {0u, 6u, fix41_write166},
    {38338u, 10u, NULL},
    {0u, 3u, fix41_write167},
    {38351u, 253u, NULL},
    {0u, 6u, fix41_write168},
    {38610u, 10u, NULL},
    {0u, 3u, fix41_write169},
    {38623u, 253u, NULL},
    {0u, 6u, fix41_write170},
    {38882u, 10u, NULL},
    {0u, 3u, fix41_write171},
    {38895u, 253u, NULL},
    {0u, 6u, fix41_write172},
    {39154u, 10u, NULL},
    {0u, 3u, fix41_write173},
    {39167u, 253u, NULL},
    {0u, 6u, fix41_write174},
    {39426u, 10u, NULL},
    {0u, 3u, fix41_write175},
    {39439u, 253u, NULL},
    {0u, 6u, fix41_write176},
    {39698u, 10u, NULL},
    {0u, 3u, fix41_write177},
    {39711u, 253u, NULL},
    {0u, 6u, fix41_write178},
    {39970u, 10u, NULL},
    {0u, 3u, fix41_write179},
    {39983u, 253u, NULL},
    {0u, 6u, fix41_write180},
    {40242u, 10u, NULL},
    {0u, 3u, fix41_write181},
    {40255u, 253u, NULL},
    {0u, 6u, fix41_write182},
    {40514u, 10u, NULL},
    {0u, 3u, fix41_write183},
    {40527u, 253u, NULL},
    {0u, 6u, fix41_write184},
    {40786u, 10u, NULL},
    {0u, 3u, fix41_write185},
    {40799u, 253u, NULL},
    {0u, 6u, fix41_write186},
    {41058u, 10u, NULL},
    {0u, 3u, fix41_write187},
    {41071u, 253u, NULL},
    {0u, 6u, fix41_write188},
    {41330u, 10u, NULL},
    {0u, 3u, fix41_write189},
    {41343u, 253u, NULL},
    {0u, 6u, fix41_write190},
    {41602u, 10u, NULL},
    {0u, 3u, fix41_write191},
    {41615u, 253u, NULL},
    {0u, 6u, fix41_write192},
    {41874u, 10u, NULL},
    {0u, 3u, fix41_write193},
    {41887u, 253u, NULL},
    {0u, 6u, fix41_write194},
    {42146u, 10u, NULL},
    {0u, 3u, fix41_write195},
    {42159u, 253u, NULL},
    {0u, 6u, fix41_write196},
    {42418u, 10u, NULL},
    {0u, 3u, fix41_write197},
    {42431u, 253u, NULL},
    {0u, 6u, fix41_write198},
    {42690u, 10u, NULL},
    {0u, 3u, fix41_write199},
    {42703u, 253u, NULL},
    {0u, 6u, fix41_write200},
    {42962u, 10u, NULL},
    {0u, 3u, fix41_write201},
    {42975u, 253u, NULL},
    {0u, 6u, fix41_write202},
    {43234u, 10u, NULL},
    {0u, 3u, fix41_write203},
    {43247u, 253u, NULL},
    {0u, 6u, fix41_write204},
    {43506u, 10u, NULL},
    {0u, 3u, fix41_write205},
    {43519u, 253u, NULL},
    {0u, 6u, fix41_write206},
    {43778u, 10u, NULL},
    {0u, 3u, fix41_write207},
    {43791u, 253u, NULL},
    {0u, 6u, fix41_write208},
    {44050u, 10u, NULL},
    {0u, 3u, fix41_write209},
    {44063u, 253u, NULL},
    {0u, 6u, fix41_write210},
    {44322u, 10u, NULL},
    {0u, 3u, fix41_write211},
    {44335u, 525u, NULL},
    {0u, 6u, fix41_write212},
    {44866u, 10u, NULL},
    {0u, 3u, fix41_write213},
    {44879u, 253u, NULL},
    {0u, 6u, fix41_write214},
    {45138u, 10u, NULL},
    {0u, 3u, fix41_write215},
    {45151u, 253u, NULL},
    {0u, 6u, fix41_write216},
    {45410u, 10u, NULL},
    {0u, 3u, fix41_write217},
    {45423u, 253u, NULL},
    {0u, 6u, fix41_write218},
    {45682u, 10u, NULL},
    {0u, 3u, fix41_write219},
    {45695u, 253u, NULL},
    {0u, 6u, fix41_write220},
    {45954u, 10u, NULL},
    {0u, 3u, fix41_write221},
    {45967u, 253u, NULL},
    {0u, 6u, fix41_write222},
    {46226u, 10u, NULL},
    {0u, 3u, fix41_write223},
    {46239u, 253u, NULL},
    {0u, 3u, fix41_write224},
    {46495u, 13u, NULL},
    {0u, 3u, fix41_write225},
    {46511u, 253u, NULL},
    {0u, 3u, fix41_write226},
    {46767u, 13u, NULL},
    {0u, 3u, fix41_write227},
    {46783u, 253u, NULL},
    {0u, 6u, fix41_write228},
    {47042u, 10u, NULL},
    {0u, 3u, fix41_write229},
    {47055u, 253u, NULL},
    {0u, 6u, fix41_write230},
    {47314u, 10u, NULL},
    {0u, 3u, fix41_write231},
    {47327u, 253u, NULL},
    {0u, 6u, fix41_write232},
    {47586u, 10u, NULL},
    {0u, 3u, fix41_write233},
    {47599u, 253u, NULL},
    {0u, 6u, fix41_write234},
    {47858u, 10u, NULL},
    {0u, 3u, fix41_write235},
    {47871u, 253u, NULL},
    {0u, 6u, fix41_write236},
    {48130u, 10u, NULL},
    {0u, 3u, fix41_write237},
    {48143u, 253u, NULL},
    {0u, 6u, fix41_write238},
    {48402u, 10u, NULL},
    {0u, 3u, fix41_write239},
    {48415u, 253u, NULL},
    {0u, 6u, fix41_write240},
    {48674u, 10u, NULL},
    {0u, 3u, fix41_write241},
    {48687u, 253u, NULL},
    {0u, 6u, fix41_write242},
    {48946u, 10u, NULL},
    {0u, 3u, fix41_write243},
    {48959u, 253u, NULL},
    {0u, 6u, fix41_write244},
    {49218u, 10u, NULL},
    {0u, 3u, fix41_write245},
    {49231u, 253u, NULL},
    {0u, 6u, fix41_write246},
    {49490u, 10u, NULL},
    {0u, 3u, fix41_write247},
    {49503u, 253u, NULL},
    {0u, 6u, fix41_write248},
    {49762u, 10u, NULL},
    {0u, 3u, fix41_write249},
    {49775u, 253u, NULL},
    {0u, 6u, fix41_write250},
    {50034u, 10u, NULL},
    {0u, 3u, fix41_write251},
    {50047u, 253u, NULL},
    {0u, 6u, fix41_write252},
    {50306u, 10u, NULL},
    {0u, 3u, fix41_write253},
    {50319u, 253u, NULL},
    {0u, 6u, fix41_write254},
    {50578u, 10u, NULL},
    {0u, 3u, fix41_write255},
    {50591u, 253u, NULL},
    {0u, 6u, fix41_write256},
    {50850u, 10u, NULL},
    {0u, 3u, fix41_write257},
    {50863u, 253u, NULL},
    {0u, 6u, fix41_write258},
    {51122u, 10u, NULL},
    {0u, 3u, fix41_write259},
    {51135u, 253u, NULL},
    {0u, 6u, fix41_write260},
    {51394u, 10u, NULL},
    {0u, 3u, fix41_write261},
    {51407u, 253u, NULL},
    {0u, 6u, fix41_write262},
    {51666u, 10u, NULL},
    {0u, 3u, fix41_write263},
    {51679u, 253u, NULL},
    {0u, 6u, fix41_write264},
    {51938u, 10u, NULL},
    {0u, 3u, fix41_write265},
    {51951u, 253u, NULL},
    {0u, 6u, fix41_write266},
    {52210u, 10u, NULL},
    {0u, 3u, fix41_write267},
    {52223u, 253u, NULL},
    {0u, 6u, fix41_write268},
    {52482u, 10u, NULL},
    {0u, 3u, fix41_write269},
    {52495u, 253u, NULL},
    {0u, 6u, fix41_write270},
    {52754u, 10u, NULL},
    {0u, 3u, fix41_write271},
    {52767u, 253u, NULL},
    {0u, 6u, fix41_write272},
    {53026u, 10u, NULL},
    {0u, 3u, fix41_write273},
    {53039u, 253u, NULL},
    {0u, 6u, fix41_write274},
    {53298u, 10u, NULL},
    {0u, 3u, fix41_write275},
    {53311u, 253u, NULL},
    {0u, 6u, fix41_write276},
    {53570u, 10u, NULL},
    {0u, 3u, fix41_write277},
    {53583u, 253u, NULL},
    {0u, 6u, fix41_write278},
    {53842u, 10u, NULL},
    {0u, 3u, fix41_write279},
    {53855u, 253u, NULL},
    {0u, 6u, fix41_write280},
    {54114u, 10u, NULL},
    {0u, 3u, fix41_write281},
    {54127u, 88u, NULL},
    {0u, 1u, fix41_write282},
    {54216u, 164u, NULL},
    {0u, 6u, fix41_write283},
    {54386u, 10u, NULL},
    {0u, 3u, fix41_write284},
    {54399u, 257u, NULL},
    {0u, 2u, fix41_write285},
    {54658u, 266u, NULL},
    {0u, 6u, fix41_write286},
    {54930u, 10u, NULL},
    {0u, 3u, fix41_write287},
    {54943u, 253u, NULL},
    {0u, 6u, fix41_write288},
    {55202u, 10u, NULL},
    {0u, 3u, fix41_write289},
    {55215u, 253u, NULL},
    {0u, 6u, fix41_write290},
    {55474u, 10u, NULL},
    {0u, 3u, fix41_write291},
    {55487u, 253u, NULL},
    {0u, 6u, fix41_write292},
    {55746u, 10u, NULL},
    {0u, 3u, fix41_write293},
    {55759u, 253u, NULL},
    {0u, 6u, fix41_write294},
    {56018u, 10u, NULL},
    {0u, 3u, fix41_write295},
    {56031u, 253u, NULL},
    {0u, 6u, fix41_write296},
    {56290u, 10u, NULL},
    {0u, 3u, fix41_write297},
    {56303u, 253u, NULL},
    {0u, 6u, fix41_write298},
    {56562u, 10u, NULL},
    {0u, 3u, fix41_write299},
    {56575u, 253u, NULL},
    {0u, 6u, fix41_write300},
    {56834u, 10u, NULL},
    {0u, 3u, fix41_write301},
    {56847u, 253u, NULL},
    {0u, 6u, fix41_write302},
    {57106u, 10u, NULL},
    {30460u, 92u, NULL},
    {1176u, 50u, NULL},
    {17300u, 80u, NULL},
    {48u, 34u, NULL},
    {0u, 3u, fix41_write303},
    {85u, 17u, NULL},
    {8u, 40u, NULL},
    {40u, 48u, NULL},
    {1176u, 50u, NULL},
    {17300u, 80u, NULL},
    {48u, 34u, NULL},
    {0u, 3u, fix41_write304},
    {85u, 17u, NULL},
    {8u, 40u, NULL},
    {40u, 48u, NULL},
    {1176u, 50u, NULL},
    {17300u, 80u, NULL},
    {48u, 34u, NULL},
    {0u, 3u, fix41_write305},
    {85u, 17u, NULL},
    {8u, 40u, NULL},
    {40u, 48u, NULL},
    {1176u, 50u, NULL},
    {17300u, 80u, NULL},
    {48u, 34u, NULL},
    {0u, 3u, fix41_write306},
    {85u, 17u, NULL},
    {8u, 40u, NULL},
    {40u, 48u, NULL},
    {1176u, 50u, NULL},
    {17300u, 80u, NULL},
    {48u, 34u, NULL},
    {0u, 3u, fix41_write307},
    {85u, 17u, NULL},
    {8u, 40u, NULL},
    {40u, 48u, NULL},
    {1176u, 50u, NULL},
    {17300u, 80u, NULL},
    {48u, 34u, NULL},
    {0u, 3u, fix41_write308},
    {85u, 17u, NULL},
    {8u, 40u, NULL},
    {40u, 48u, NULL},
    {1176u, 50u, NULL},
    {17300u, 80u, NULL},
    {48u, 34u, NULL},
    {0u, 3u, fix41_write309},
    {85u, 17u, NULL},
    {8u, 40u, NULL},
    {40u, 48u, NULL},
    {1176u, 50u, NULL},
    {17300u, 80u, NULL},
    {48u, 34u, NULL},
    {0u, 3u, fix41_write310},
    {85u, 17u, NULL},
    {8u, 40u, NULL},
    {40u, 48u, NULL},
    {1176u, 50u, NULL},
    {17300u, 80u, NULL},
    {48u, 34u, NULL},
    {0u, 3u, fix41_write311},
    {85u, 17u, NULL},
    {8u, 40u, NULL},
    {40u, 48u, NULL},
    {1176u, 50u, NULL},
    {17300u, 80u, NULL},
    {48u, 34u, NULL},
    {0u, 3u, fix41_write312},
    {85u, 17u, NULL},
    {8u, 40u, NULL},
    {40u, 48u, NULL},
    {1176u, 50u, NULL},
    {17300u, 80u, NULL},
    {48u, 34u, NULL},
    {0u, 3u, fix41_write313},
    {85u, 11u, NULL},
    {0u, 2u, fix41_write314},
    {30460u, 92u, NULL},
    {1176u, 50u, NULL},
    {17300u, 80u, NULL},
    {48u, 34u, NULL},
    {0u, 3u, fix41_write315},
    {85u, 17u, NULL},
    {8u, 40u, NULL},
    {40u, 48u, NULL},
    {1176u, 50u, NULL},
    {17300u, 80u, NULL},
    {48u, 34u, NULL},
    {0u, 6u, fix41_write316},
    {88u, 14u, NULL},
    {8u, 40u, NULL},
    {40u, 48u, NULL},
    {1176u, 50u, NULL},
    {17300u, 80u, NULL},
    {48u, 34u, NULL},
    {0u, 3u, fix41_write317},
    {85u, 17u, NULL},
    {8u, 40u, NULL},
    {40u, 48u, NULL},
    {1176u, 50u, NULL},
    {17300u, 80u, NULL},
    {48u, 34u, NULL},
    {0u, 3u, fix41_write318},
    {85u, 17u, NULL},
    {8u, 40u, NULL},
    {40u, 48u, NULL},
    {1176u, 50u, NULL},
    {17300u, 80u, NULL},
    {48u, 34u, NULL},
    {0u, 3u, fix41_write319},
    {85u, 17u, NULL},
    {8u, 40u, NULL},
    {40u, 48u, NULL},
    {1176u, 50u, NULL},
    {17300u, 80u, NULL},
    {48u, 34u, NULL},
    {0u, 3u, fix41_write320},
    {85u, 17u, NULL},
    {8u, 40u, NULL},
    {40u, 48u, NULL},
    {1176u, 50u, NULL},
    {17300u, 80u, NULL},
    {48u, 34u, NULL},
    {0u, 3u, fix41_write321},
    {85u, 17u, NULL},
    {8u, 40u, NULL},
    {40u, 48u, NULL},
    {1176u, 50u, NULL},
    {17300u, 80u, NULL},
    {48u, 34u, NULL},
    {0u, 3u, fix41_write322},
    {85u, 17u, NULL},
    {8u, 40u, NULL},
    {40u, 48u, NULL},
    {1176u, 50u, NULL},
    {17300u, 80u, NULL},
    {48u, 34u, NULL},
    {0u, 3u, fix41_write323},
    {85u, 17u, NULL},
    {8u, 40u, NULL},
    {40u, 48u, NULL},
    {1176u, 50u, NULL},
    {17300u, 80u, NULL},
    {48u, 34u, NULL},
    {0u, 3u, fix41_write324},
    {85u, 17u, NULL},
    {8u, 40u, NULL},
    {40u, 48u, NULL},
    {1176u, 50u, NULL},
    {17300u, 80u, NULL},
    {48u, 34u, NULL},
    {0u, 3u, fix41_write325},
    {85u, 17u, NULL},
    {8u, 40u, NULL},
    {40u, 48u, NULL},
    {1176u, 50u, NULL},
    {17300u, 80u, NULL},
    {48u, 34u, NULL},
    {0u, 3u, fix41_write326},
    {85u, 17u, NULL},
    {8u, 40u, NULL},
    {40u, 48u, NULL},
    {1176u, 50u, NULL},
    {17300u, 80u, NULL},
    {48u, 34u, NULL},
    {0u, 3u, fix41_write327},
    {85u, 17u, NULL},
    {8u, 40u, NULL},
    {40u, 48u, NULL},
    {1176u, 50u, NULL},
    {17300u, 80u, NULL},
    {48u, 34u, NULL},
    {0u, 3u, fix41_write328},
    {85u, 17u, NULL},
    {8u, 40u, NULL},
    {40u, 48u, NULL},
    {1176u, 50u, NULL},
    {17300u, 80u, NULL},
    {48u, 34u, NULL},
    {0u, 3u, fix41_write329},
    {85u, 17u, NULL},
    {8u, 40u, NULL},
    {40u, 48u, NULL},
    {1176u, 50u, NULL},
    {17300u, 80u, NULL},
    {48u, 34u, NULL},
    {0u, 3u, fix41_write330},
    {85u, 17u, NULL},
    {8u, 40u, NULL},
    {40u, 48u, NULL},
    {1176u, 50u, NULL},
    {17300u, 80u, NULL},
    {48u, 34u, NULL},
    {0u, 3u, fix41_write331},
    {85u, 17u, NULL},
    {8u, 40u, NULL},
    {40u, 48u, NULL},
    {1176u, 50u, NULL},
    {17300u, 80u, NULL},
    {48u, 34u, NULL},
    {0u, 3u, fix41_write332},
    {85u, 17u, NULL},
    {8u, 40u, NULL},
    {40u, 48u, NULL},
    {1176u, 50u, NULL},
    {17300u, 80u, NULL},
    {48u, 34u, NULL},
    {0u, 3u, fix41_write333},
    {85u, 17u, NULL},
    {8u, 40u, NULL},
    {40u, 48u, NULL},
    {1176u, 50u, NULL},
    {17300u, 80u, NULL},
    {48u, 34u, NULL},
    {0u, 3u, fix41_write334},
    {85u, 17u, NULL},
    {8u, 40u, NULL},
    {40u, 48u, NULL},
    {1176u, 50u, NULL},
    {17300u, 80u, NULL},
    {48u, 34u, NULL},
    {0u, 3u, fix41_write335},
    {85u, 17u, NULL},
    {65824u, 252u, NULL},
    {0u, 6u, fix41_write336},
    {66082u, 10u, NULL},
    {0u, 3u, fix41_write337},
    {66095u, 253u, NULL},
    {0u, 6u, fix41_write338},
    {66354u, 10u, NULL},
    {0u, 3u, fix41_write339},
    {66367u, 253u, NULL},
    {0u, 6u, fix41_write340},
    {66626u, 10u, NULL},
    {0u, 3u, fix41_write341},
    {66639u, 253u, NULL},
    {0u, 6u, fix41_write342},
    {66898u, 10u, NULL},
    {0u, 3u, fix41_write343},
    {66911u, 253u, NULL},
    {0u, 6u, fix41_write344},
    {67170u, 10u, NULL},
    {0u, 3u, fix41_write345},
    {67183u, 253u, NULL},
    {0u, 6u, fix41_write346},
    {67442u, 10u, NULL},
    {0u, 3u, fix41_write347},
    {67455u, 253u, NULL},
    {0u, 6u, fix41_write348},
    {67714u, 10u, NULL},
    {0u, 3u, fix41_write349},
    {67727u, 253u, NULL},
    {0u, 6u, fix41_write350},
    {67986u, 10u, NULL},
    {0u, 3u, fix41_write351},
    {67999u, 253u, NULL},
    {0u, 6u, fix41_write352},
    {68258u, 10u, NULL},
    {0u, 3u, fix41_write353},
    {68271u, 253u, NULL},
    {0u, 6u, fix41_write354},
    {68530u, 10u, NULL},
    {0u, 3u, fix41_write355},
    {68543u, 253u, NULL},
    {0u, 6u, fix41_write356},
    {68802u, 10u, NULL},
    {0u, 3u, fix41_write357},
    {68815u, 253u, NULL},
    {0u, 6u, fix41_write358},
    {69074u, 10u, NULL},
    {0u, 3u, fix41_write359},
    {69087u, 253u, NULL},
    {0u, 6u, fix41_write360},
    {69346u, 10u, NULL},
    {0u, 3u, fix41_write361},
    {69359u, 253u, NULL},
    {0u, 6u, fix41_write362},
    {69618u, 10u, NULL},
    {0u, 3u, fix41_write363},
    {69631u, 1u, NULL},
};

static const unsigned char fix42_write0[] = {0x0E};
static const DiscFixStep fix42_steps[] = {
    {0u, 138668u, NULL},
    {0u, 1u, fix42_write0},
    {138669u, 157683u, NULL},
};

static const unsigned char fix43_write0[] = {0x03};
static const DiscFixStep fix43_steps[] = {
    {0u, 32971u, NULL},
    {0u, 1u, fix43_write0},
    {32972u, 259492u, NULL},
};

static const unsigned char fix44_write0[] = {0x16};
static const unsigned char fix44_write1[] = {0xEF};
static const DiscFixStep fix44_steps[] = {
    {0u, 155534u, NULL},
    {0u, 1u, fix44_write0},
    {155535u, 65535u, NULL},
    {0u, 1u, fix44_write1},
    {221071u, 74609u, NULL},
};

static const unsigned char fix45_write0[] = {0xEF};
static const unsigned char fix45_write1[] = {0xED};
static const unsigned char fix45_write2[] = {0x52};
static const DiscFixStep fix45_steps[] = {
    {0u, 180220u, NULL},
    {0u, 1u, fix45_write0},
    {180221u, 28997u, NULL},
    {0u, 1u, fix45_write1},
    {209219u, 65535u, NULL},
    {0u, 1u, fix45_write2},
    {274755u, 17597u, NULL},
};

static const unsigned char fix46_write0[] = {0xEF};
static const DiscFixStep fix46_steps[] = {
    {0u, 291614u, NULL},
    {0u, 1u, fix46_write0},
    {291615u, 2081u, NULL},
};

static const unsigned char fix47_write0[] = {0xEF};
static const DiscFixStep fix47_steps[] = {
    {0u, 48988u, NULL},
    {0u, 1u, fix47_write0},
    {48989u, 249635u, NULL},
};

static const unsigned char fix48_write0[] = {0xB2};
static const unsigned char fix48_write1[] = {0xEF};
static const DiscFixStep fix48_steps[] = {
    {0u, 49176u, NULL},
    {0u, 1u, fix48_write0},
    {49177u, 65535u, NULL},
    {0u, 1u, fix48_write1},
    {114713u, 182295u, NULL},
};

static const unsigned char fix49_write0[] = {0xEF};
static const DiscFixStep fix49_steps[] = {
    {0u, 9032u, NULL},
    {0u, 1u, fix49_write0},
    {9033u, 23975u, NULL},
};

static const unsigned char fix50_write0[] = {0xEE};
static const DiscFixStep fix50_steps[] = {
    {0u, 6390u, NULL},
    {0u, 1u, fix50_write0},
    {6391u, 40025u, NULL},
};

static const unsigned char fix51_write0[] = {0x0C};
static const DiscFixStep fix51_steps[] = {
    {0u, 11790u, NULL},
    {0u, 1u, fix51_write0},
    {11791u, 31233u, NULL},
};

static const DiscFix disc_fixes[] = {
    {"002.map", 0xB74E3FBD4BC33A94ULL, 5951648u, 0x83F2949AB0EB22BDULL, 5951648u, {0u, 0u, 0u}, fix0_steps, 3}, /* SLPS_250.57 KF4.DAT, SLES_509.20 KF4_ENG.DAT, SLES_509.20 KF4_FRA.DAT, SLES_509.20 KF4_GER.DAT, SLES_509.20 KF4_ITA.DAT, SLES_509.20 KF4_SPA.DAT */
    {"004.map", 0x989EDE8682563CB1ULL, 4048176u, 0xD09240ECFDDBC431ULL, 4048176u, {0u, 0u, 0u}, fix1_steps, 5}, /* SLES_509.20 KF4_ENG.DAT, SLES_509.20 KF4_FRA.DAT, SLES_509.20 KF4_GER.DAT, SLES_509.20 KF4_ITA.DAT, SLES_509.20 KF4_SPA.DAT */
    {"004.map", 0xDB11D07A65DE8C71ULL, 4048176u, 0xD09240ECFDDBC431ULL, 4048176u, {0u, 0u, 0u}, fix2_steps, 9}, /* SLPS_250.57 KF4.DAT */
    {"009.map", 0x68B9276FD220435CULL, 3801424u, 0x55CD22C4266EDD0CULL, 3801424u, {0u, 0u, 0u}, fix3_steps, 3}, /* SLPS_250.57 KF4.DAT */
    {"012.map", 0x81345F2699512354ULL, 4662752u, 0xFE370AF69DE1A3A4ULL, 4662752u, {0u, 0u, 0u}, fix4_steps, 3}, /* SLPS_250.57 KF4.DAT, SLES_509.20 KF4_ENG.DAT, SLES_509.20 KF4_FRA.DAT, SLES_509.20 KF4_GER.DAT, SLES_509.20 KF4_ITA.DAT, SLES_509.20 KF4_SPA.DAT */
    {"013.map", 0x1F189E74F1E27FA2ULL, 4496544u, 0xD7AF3CD7CD4732D2ULL, 4496544u, {0u, 0u, 0u}, fix5_steps, 3}, /* SLPS_250.57 KF4.DAT, SLES_509.20 KF4_ENG.DAT, SLES_509.20 KF4_FRA.DAT, SLES_509.20 KF4_GER.DAT, SLES_509.20 KF4_ITA.DAT, SLES_509.20 KF4_SPA.DAT */
    {"022.map", 0x35A789467EA1B73CULL, 4575440u, 0xEE058237CD4787F0ULL, 4575440u, {0u, 0u, 0u}, fix6_steps, 3}, /* SLPS_250.57 KF4.DAT, SLES_509.20 KF4_ENG.DAT, SLES_509.20 KF4_FRA.DAT, SLES_509.20 KF4_GER.DAT, SLES_509.20 KF4_ITA.DAT, SLES_509.20 KF4_SPA.DAT */
    {"024.map", 0x4BEC157CC5D19DC4ULL, 2770240u, 0xBB7AF1C1F08F18F4ULL, 2770240u, {0u, 0u, 0u}, fix7_steps, 3}, /* SLPS_250.57 KF4.DAT */
    {"026.map", 0xA518CDE89FF16D0FULL, 4764976u, 0xB5AC0CF809FBC89CULL, 4764976u, {0u, 0u, 0u}, fix8_steps, 20}, /* SLPS_250.57 KF4.DAT */
    {"032.map", 0x82205181296B387FULL, 5056768u, 0x6713136D889B576FULL, 5056768u, {0u, 0u, 0u}, fix9_steps, 3}, /* SLPS_250.57 KF4.DAT, SLES_509.20 KF4_ENG.DAT, SLES_509.20 KF4_FRA.DAT, SLES_509.20 KF4_GER.DAT, SLES_509.20 KF4_ITA.DAT, SLES_509.20 KF4_SPA.DAT */
    {"036.map", 0x0B98B275C27E7FC8ULL, 4155616u, 0x95DD789FBE7BF678ULL, 4155680u, {0u, 0u, 0u}, fix10_steps, 16}, /* SLPS_250.57 KF4.DAT */
    {"038.map", 0xC0FD542D25C9045EULL, 3103456u, 0xF7BD776DAAB181D2ULL, 3103520u, {0u, 0u, 0u}, fix11_steps, 17}, /* SLPS_250.57 KF4.DAT */
    {"041.map", 0x7BE10F754B1F2DC4ULL, 2069472u, 0xEA2AA0AF1E918614ULL, 2069472u, {0u, 0u, 0u}, fix12_steps, 3}, /* SLPS_250.57 KF4.DAT */
    {"042.map", 0x10457B4BD5974744ULL, 2191376u, 0x1D6FE2EBC96AC914ULL, 2191376u, {0u, 0u, 0u}, fix13_steps, 3}, /* SLES_509.20 KF4_ENG.DAT, SLES_509.20 KF4_FRA.DAT, SLES_509.20 KF4_GER.DAT, SLES_509.20 KF4_ITA.DAT, SLES_509.20 KF4_SPA.DAT */
    {"042.map", 0x7F8E15D9B6C44C74ULL, 2191376u, 0x1D6FE2EBC96AC914ULL, 2191376u, {0u, 0u, 0u}, fix14_steps, 5}, /* SLPS_250.57 KF4.DAT */
    {"095.map", 0x07A5DA7BBE53D451ULL, 4009344u, 0x491327776E8D2ED4ULL, 4009344u, {0u, 0u, 0u}, fix15_steps, 5}, /* SLES_509.20 KF4_ENG.DAT, SLES_509.20 KF4_FRA.DAT, SLES_509.20 KF4_GER.DAT, SLES_509.20 KF4_ITA.DAT, SLES_509.20 KF4_SPA.DAT */
    {"096.map", 0xF3AFE3534F2F95BBULL, 3447008u, 0x28A351C1FA05B90BULL, 3447008u, {0u, 0u, 0u}, fix16_steps, 3}, /* SLPS_250.57 KF4.DAT, SLES_509.20 KF4_ENG.DAT, SLES_509.20 KF4_FRA.DAT, SLES_509.20 KF4_GER.DAT, SLES_509.20 KF4_ITA.DAT, SLES_509.20 KF4_SPA.DAT */
    {"097.map", 0x7A2FCBC158A7801FULL, 2558992u, 0x49218F4E46AF06DFULL, 2558992u, {0u, 0u, 0u}, fix17_steps, 5}, /* SLPS_250.57 KF4.DAT */
    {"097.map", 0xFA467B2F292B65CFULL, 2558992u, 0x49218F4E46AF06DFULL, 2558992u, {0u, 0u, 0u}, fix18_steps, 3}, /* SLES_509.20 KF4_ENG.DAT, SLES_509.20 KF4_FRA.DAT, SLES_509.20 KF4_GER.DAT, SLES_509.20 KF4_ITA.DAT, SLES_509.20 KF4_SPA.DAT */
    {"098.map", 0xB9C8C139B2A69F03ULL, 4590432u, 0xC0B6324E137E78C3ULL, 4590432u, {0u, 0u, 0u}, fix19_steps, 3}, /* SLES_509.20 KF4_ENG.DAT, SLES_509.20 KF4_FRA.DAT, SLES_509.20 KF4_GER.DAT, SLES_509.20 KF4_ITA.DAT, SLES_509.20 KF4_SPA.DAT */
    {"099.map", 0x3FB4A6623491380DULL, 4500368u, 0xF5A103863C78CB3DULL, 4500368u, {0u, 0u, 0u}, fix20_steps, 3}, /* SLES_509.20 KF4_ENG.DAT, SLES_509.20 KF4_FRA.DAT, SLES_509.20 KF4_GER.DAT, SLES_509.20 KF4_ITA.DAT, SLES_509.20 KF4_SPA.DAT */
    {"103.map", 0x65847EEA1BF2D7DFULL, 2911344u, 0x4DE3B823C21388FFULL, 2911344u, {0u, 0u, 0u}, fix21_steps, 5}, /* SLPS_250.57 KF4.DAT, SLES_509.20 KF4_ENG.DAT, SLES_509.20 KF4_FRA.DAT, SLES_509.20 KF4_GER.DAT, SLES_509.20 KF4_ITA.DAT, SLES_509.20 KF4_SPA.DAT */
    {"113.map", 0x2DB715F3DED72F17ULL, 4501840u, 0xB3DC2E243611ECF7ULL, 4501840u, {0u, 0u, 0u}, fix22_steps, 5}, /* SLPS_250.57 KF4.DAT */
    {"113.map", 0xCDF7067E6C520C07ULL, 4501840u, 0xB3DC2E243611ECF7ULL, 4501840u, {0u, 0u, 0u}, fix23_steps, 3}, /* SLES_509.20 KF4_ENG.DAT, SLES_509.20 KF4_FRA.DAT, SLES_509.20 KF4_GER.DAT, SLES_509.20 KF4_ITA.DAT, SLES_509.20 KF4_SPA.DAT */
    {"114.map", 0x98ECEEDB1A31454CULL, 3703232u, 0x0FEDE7BE2B71A1ADULL, 3703232u, {0u, 0u, 0u}, fix24_steps, 3}, /* SLPS_250.57 KF4.DAT, SLES_509.20 KF4_ENG.DAT, SLES_509.20 KF4_FRA.DAT, SLES_509.20 KF4_GER.DAT, SLES_509.20 KF4_ITA.DAT, SLES_509.20 KF4_SPA.DAT */
    {"chr/c0008.chr", 0xC5FFEE80EA038B40ULL, 440816u, 0x547F2B5DBCDD0F10ULL, 440816u, {0u, 0u, 0u}, fix25_steps, 3}, /* SLES_509.20 KF4_ENG.DAT, SLES_509.20 KF4_FRA.DAT, SLES_509.20 KF4_GER.DAT, SLES_509.20 KF4_ITA.DAT, SLES_509.20 KF4_SPA.DAT */
    {"chr/c0017.chr", 0x21577E5F57857797ULL, 456864u, 0x5C0C894021662A57ULL, 456864u, {0u, 0u, 0u}, fix26_steps, 5}, /* SLPS_250.57 KF4.DAT */
    {"chr/c0050.chr", 0xB0C21D160F0E53DCULL, 464032u, 0x166B26CE59829E0CULL, 464032u, {0u, 0u, 0u}, fix27_steps, 3}, /* SLPS_250.57 KF4.DAT, SLES_509.20 KF4_ENG.DAT, SLES_509.20 KF4_FRA.DAT, SLES_509.20 KF4_GER.DAT, SLES_509.20 KF4_ITA.DAT, SLES_509.20 KF4_SPA.DAT */
    {"chr/c0052.chr", 0x19AFFA93F8FB39A0ULL, 445152u, 0x2A68DFC6C88265C0ULL, 445152u, {0u, 0u, 0u}, fix28_steps, 5}, /* SLPS_250.57 KF4.DAT */
    {"chr/c0053.chr", 0x3882D5F6743B0B4AULL, 503152u, 0x0D27423B4332551AULL, 503152u, {0u, 0u, 0u}, fix29_steps, 3}, /* SLES_509.20 KF4_ENG.DAT, SLES_509.20 KF4_FRA.DAT, SLES_509.20 KF4_GER.DAT, SLES_509.20 KF4_ITA.DAT, SLES_509.20 KF4_SPA.DAT */
    {"chr/c0064.chr", 0xDA44ECD170D543A7ULL, 1000912u, 0x54AC99C587064C47ULL, 1000912u, {0u, 0u, 0u}, fix30_steps, 5}, /* SLPS_250.57 KF4.DAT, SLES_509.20 KF4_ENG.DAT, SLES_509.20 KF4_FRA.DAT, SLES_509.20 KF4_GER.DAT, SLES_509.20 KF4_ITA.DAT, SLES_509.20 KF4_SPA.DAT */
    {"chr/c0068.chr", 0x368248A36BF40938ULL, 548864u, 0x45732492BEB73178ULL, 548864u, {0u, 0u, 0u}, fix31_steps, 5}, /* SLPS_250.57 KF4.DAT */
    {"chr/c0123.chr", 0x2A98AFBC7EB9064BULL, 339504u, 0x568D390CAD4F308BULL, 339504u, {0u, 0u, 0u}, fix32_steps, 5}, /* SLPS_250.57 KF4.DAT, SLES_509.20 KF4_ENG.DAT, SLES_509.20 KF4_FRA.DAT, SLES_509.20 KF4_GER.DAT, SLES_509.20 KF4_ITA.DAT, SLES_509.20 KF4_SPA.DAT */
    {"chr/c0154.chr", 0x774F916558FEA007ULL, 443312u, 0x072B72B02437A1D7ULL, 443312u, {0u, 0u, 0u}, fix33_steps, 3}, /* SLPS_250.57 KF4.DAT, SLES_509.20 KF4_ENG.DAT, SLES_509.20 KF4_FRA.DAT, SLES_509.20 KF4_GER.DAT, SLES_509.20 KF4_ITA.DAT, SLES_509.20 KF4_SPA.DAT */
    {"ini/8888.ini", 0x84BCB12F8ECADDA1ULL, 9222u, 0x3A0673134F3FDADAULL, 9222u, {0u, 0u, 0u}, fix34_steps, 3}, /* SLPS_250.57 KF4.DAT */
    {"ini/8889.ini", 0x5DB10128868CC043ULL, 8719u, 0xA12A98DBBA93007FULL, 8725u, {0u, 0u, 0u}, fix35_steps, 69}, /* SLPS_250.57 KF4.DAT */
    {"ini/8989.ini", 0x8537CF734CA031D4ULL, 8724u, 0x8C7B2FFFE0F398F2ULL, 8728u, {0u, 0u, 0u}, fix36_steps, 45}, /* SLPS_250.57 KF4.DAT */
    {"ini/9998.ini", 0xEC9095CB20FE312BULL, 8722u, 0x0D02F36181025FD8ULL, 8722u, {0u, 0u, 0u}, fix37_steps, 3}, /* SLPS_250.57 KF4.DAT */
    {"item_arm/i1000.arm", 0xDBEFDA58B2F14342ULL, 38256u, 0x60E6F1A349DC9352ULL, 38256u, {0u, 0u, 0u}, fix38_steps, 3}, /* SLPS_250.57 KF4.DAT */
    {"param/chr.prm", 0xD3FE3480378C7883ULL, 297002u, 0x252C7C95EED16734ULL, 297002u, {0u, 0u, 0u}, fix39_steps, 31}, /* SLPS_250.57 KF4.DAT */
    {"param/item_nam.prm", 0xE4C7A13C6825CF52ULL, 24320u, 0xCF6EC9D0364AA3ADULL, 24320u, {64u, 30u, 46u}, fix40_steps, 9}, /* SLPS_250.57 KF4.DAT */
    {"param/magic.prm", 0xE416858D4B9F31F7ULL, 69632u, 0x554BFF160281FC9EULL, 69632u, {272u, 32u, 48u}, fix41_steps, 921}, /* SLPS_250.57 KF4.DAT */
    {"snd/bgm002.bd", 0x7FAB4D38A97FBE4EULL, 296352u, 0x7BFAA103C6AA06FEULL, 296352u, {0u, 0u, 0u}, fix42_steps, 3}, /* SLPS_250.57 KF4.DAT */
    {"snd/bgm005.bd", 0xA0A70DFFA187BDD0ULL, 292464u, 0xD3FE40B428A6C6B0ULL, 292464u, {0u, 0u, 0u}, fix43_steps, 3}, /* SLPS_250.57 KF4.DAT */
    {"snd/bgm006.bd", 0xCCD784A60A275E4EULL, 295680u, 0x1B2261375806E5EEULL, 295680u, {0u, 0u, 0u}, fix44_steps, 5}, /* SLPS_250.57 KF4.DAT */
    {"snd/bgm008.bd", 0x19CBB49EC83CFC5CULL, 292352u, 0x3A59FAD8B1D78120ULL, 292352u, {0u, 0u, 0u}, fix45_steps, 7}, /* SLPS_250.57 KF4.DAT */
    {"snd/bgm009.bd", 0x5085E42C1D8DE1F7ULL, 293696u, 0xD7087B0EDE6A9167ULL, 293696u, {0u, 0u, 0u}, fix46_steps, 3}, /* SLPS_250.57 KF4.DAT, SLES_509.20 KF4_ENG.DAT, SLES_509.20 KF4_FRA.DAT, SLES_509.20 KF4_GER.DAT, SLES_509.20 KF4_ITA.DAT, SLES_509.20 KF4_SPA.DAT */
    {"snd/bgm010.bd", 0xD7C0C2142C443ADBULL, 298624u, 0xF101996715ACADABULL, 298624u, {0u, 0u, 0u}, fix47_steps, 3}, /* SLPS_250.57 KF4.DAT, SLES_509.20 KF4_ENG.DAT, SLES_509.20 KF4_FRA.DAT, SLES_509.20 KF4_GER.DAT, SLES_509.20 KF4_ITA.DAT, SLES_509.20 KF4_SPA.DAT */
    {"snd/bgm016.bd", 0xE7780127D1F5F645ULL, 297008u, 0xD5ABC89BADFF55E5ULL, 297008u, {0u, 0u, 0u}, fix48_steps, 5}, /* SLPS_250.57 KF4.DAT */
    {"snd/mg064.bd", 0x3F8EC54015DBDECBULL, 33008u, 0xAD0A7F341E72C67BULL, 33008u, {0u, 0u, 0u}, fix49_steps, 3}, /* SLPS_250.57 KF4.DAT, SLES_509.20 KF4_ENG.DAT, SLES_509.20 KF4_FRA.DAT, SLES_509.20 KF4_GER.DAT, SLES_509.20 KF4_ITA.DAT, SLES_509.20 KF4_SPA.DAT */
    {"snd/sw183.bd", 0xE854AC700252BA98ULL, 46416u, 0xC06959DCAB31F2C8ULL, 46416u, {0u, 0u, 0u}, fix50_steps, 3}, /* SLPS_250.57 KF4.DAT, SLES_509.20 KF4_ENG.DAT, SLES_509.20 KF4_FRA.DAT, SLES_509.20 KF4_GER.DAT, SLES_509.20 KF4_ITA.DAT, SLES_509.20 KF4_SPA.DAT */
    {"snd/sw188.bd", 0x743FA734F442612EULL, 43024u, 0xC7973266C6B344FEULL, 43024u, {0u, 0u, 0u}, fix51_steps, 3}, /* SLPS_250.57 KF4.DAT */
};
