/* The file loader: the cart's file table, a file loaded by name from the cart (or from the host
   PC on a development board); distances; the move data slots; the credits; the backup's settings. */
#include "types.h"
#include "matrix.h"
#include "sega.h"
#include "chr_id.h"
#include "movedata.h"
#include "system.h"
#include "gamenow.h"
#include "file.h"
#include "plwork.h"

#define HOST_READ_SIZE	0x8000		/* what file_host_load reads at a time */
#define CACHE_LINE		32			/* the SH4's, in bytes */

/* the cart's files */
FILE_ENTRY file_tbl[FILE_TBL_MAX] = {
	{ "c:/doa2/bin/anime_cm.bin", 0x001E0000, 0x0076C0 },
	{ "c:/doa2/bin/zack.bin", 0x001E76C0, 0x00E7CA },
	{ "c:/doa2/bin/tina.bin", 0x001F5EA0, 0x00E26A },
	{ "c:/doa2/bin/janlee.bin", 0x00204120, 0x00CCDA },
	{ "c:/doa2/bin/ryu.bin", 0x00210E00, 0x00FAB2 },
	{ "c:/doa2/bin/kasumi.bin", 0x002208C0, 0x00F296 },
	{ "c:/doa2/bin/genfu.bin", 0x0022FB60, 0x00BFD6 },
	{ "c:/doa2/bin/bayman.bin", 0x0023BB40, 0x00DA76 },
	{ "c:/doa2/bin/leifang.bin", 0x002495C0, 0x00DB42 },
	{ "c:/doa2/bin/ayane.bin", 0x00257120, 0x00F89A },
	{ "c:/doa2/bin/hika.bin", 0x002669C0, 0x00F146 },
	{ "c:/doa2/bin/karate.bin", 0x00275B20, 0x00D516 },
	{ "c:/doa2/bin/tengu.bin", 0x00283040, 0x00B432 },
	{ "c:/doa2/bin/bass.bin", 0x0028E480, 0x00E612 },
	{ "c:/doa2/bin/mama.bin", 0x0029CAA0, 0x001886 },
	{ "c:/doa2/bin/loran.bin", 0x0029E340, 0x001886 },
	{ "c:/doa2/bin/wakabs.bin", 0x0029FBE0, 0x00187C },
	{ "c:/doa2/bin/ep_cm.adt", 0x002A1460, 0x000190 },
	{ "c:/doa2/bin/ep_kl.adt", 0x002A1600, 0x000190 },
	{ "c:/doa2/bin/ep_tn.adt", 0x002A17A0, 0x000190 },
	{ "c:/doa2/bin/ep_lu.adt", 0x002A1940, 0x000190 },
	{ "c:/doa2/bin/ep_kt.adt", 0x002A1AE0, 0x000190 },
	{ "c:/doa2/bin/ep_km.adt", 0x002A1C80, 0x000190 },
	{ "c:/doa2/bin/ep_ks.adt", 0x002A1E20, 0x000190 },
	{ "c:/doa2/bin/ep_fa.adt", 0x002A1FC0, 0x000190 },
	{ "c:/doa2/bin/ep_hi.adt", 0x002A2160, 0x000190 },
	{ "c:/doa2/bin/ep_gy.adt", 0x002A2300, 0x000190 },
	{ "c:/doa2/bin/ep_ba.adt", 0x002A24A0, 0x000190 },
	{ "c:/doa2/bin/ep_le.adt", 0x002A2640, 0x000190 },
	{ "c:/doa2/bin/ep_ay.adt", 0x002A27E0, 0x000190 },
	{ "c:/doa2/bin/ep_tg.adt", 0x002A2980, 0x000190 },
	{ "c:/doa2/bin/ep_cm.mot", 0x002A2B20, 0x00D2B8 },
	{ "c:/doa2/bin/ep_kl.mot", 0x002AFDE0, 0x0018E0 },
	{ "c:/doa2/bin/ep_tn.mot", 0x002B16C0, 0x036D54 },
	{ "c:/doa2/bin/ep_lu.mot", 0x002E8420, 0x00A4B0 },
	{ "c:/doa2/bin/ep_kt.mot", 0x002F28E0, 0x0195CC },
	{ "c:/doa2/bin/ep_km.mot", 0x0030BEC0, 0x007590 },
	{ "c:/doa2/bin/ep_ks.mot", 0x00313460, 0x00A064 },
	{ "c:/doa2/bin/ep_fa.mot", 0x0031D4E0, 0x00C894 },
	{ "c:/doa2/bin/ep_hi.mot", 0x00329D80, 0x0110F4 },
	{ "c:/doa2/bin/ep_gy.mot", 0x0033AE80, 0x024440 },
	{ "c:/doa2/bin/ep_ba.mot", 0x0035F2C0, 0x02450C },
	{ "c:/doa2/bin/ep_le.mot", 0x003837E0, 0x009010 },
	{ "c:/doa2/bin/ep_ay.mot", 0x0038C800, 0x00763C },
	{ "c:/doa2/bin/ep_tg.mot", 0x00393E40, 0x002B10 },
	{ "c:/doa2/bin/epm_ks.adt", 0x00396960, 0x000190 },
	{ "c:/doa2/bin/epm_ks.mot", 0x00396B00, 0x002484 },
	{ "c:/doa2/dat/stage/stage18/iwa.bin", 0x00398FA0, 0x005D56 },
	{ "c:/doa2/dat/stage/stage09/plug.bin", 0x0039ED00, 0x00BAC0 },
	{ "c:/doa2/dat/sprite/end_etc/sprite.bin", 0x003AA7C0, 0x00C000 },
	{ "c:/doa2/dat/sprite/game_etc/sprite.bin", 0x003B67C0, 0x009800 },
	{ "c:/doa2/bin/epc_gy.adt", 0x003BFFC0, 0x000190 },
	{ "c:/doa2/bin/epc_gy.mot", 0x003C0160, 0x002648 },
	{ "c:/doa2/dat/sprite/patch/select/sprite.bin", 0x003C27C0, 0x018000 },
	{ "c:/doa2/dat/sprite/patch/game/sprite.bin", 0x003DA7C0, 0x012000 },
	{ "c:/doa2/dat/sprite/ranking/sprite.bin", 0x003EC7C0, 0x005A00 },
	{ "c:/doa2/dat/sprite/patch/test/sprite.bin", 0x003F21C0, 0x004000 },
	{ "c:/doa2/dat/sprite/patch/winner/sprite.bin", 0x003F61C0, 0x000800 },
	{ "c:/doa2/dat/sprite/sel_etc/sprite.bin", 0x003F69C0, 0x002000 },
	{ "c:/doa2/dat/sprite/logo/sprite.bin", 0x003F89C0, 0x003DFE },
	{ "c:/doa2/bin/comon.mot", 0x00800000, 0x14BEF0 },
	{ "c:/doa2/bin/zack.mot", 0x0094BF00, 0x14A5CC },
	{ "c:/doa2/bin/tina.mot", 0x00A964E0, 0x1B9450 },
	{ "c:/doa2/bin/janlee.mot", 0x00C4F940, 0x1362EC },
	{ "c:/doa2/bin/ryu.mot", 0x00D85C40, 0x180ECC },
	{ "c:/doa2/bin/kasumi.mot", 0x00F06B20, 0x1A4C00 },
	{ "c:/doa2/bin/genfu.mot", 0x010AB720, 0x13C164 },
	{ "c:/doa2/bin/bayman.mot", 0x011E78A0, 0x1B8384 },
	{ "c:/doa2/bin/leifan.mot", 0x0139FC40, 0x1B2CDC },
	{ "c:/doa2/bin/ayane.mot", 0x01552920, 0x159094 },
	{ "c:/doa2/bin/hika.mot", 0x016AB9C0, 0x174B2C },
	{ "c:/doa2/bin/karate.mot", 0x01820500, 0x11CFF0 },
	{ "c:/doa2/bin/tengu.mot", 0x0193D500, 0x1059E8 },
	{ "c:/doa2/bin/bass.mot", 0x01A42F00, 0x1C889C },
	{ "c:/doa2/bin/m_ayane.mot", 0x01C0B7A0, 0x034140 },
	{ "c:/doa2/bin/m_bass.mot", 0x01C3F8E0, 0x022D64 },
	{ "c:/doa2/bin/m_bayman.mot", 0x01C62660, 0x0287CC },
	{ "c:/doa2/bin/m_genfu.mot", 0x01C8AE40, 0x018890 },
	{ "c:/doa2/bin/m_hika.mot", 0x01CA36E0, 0x04D660 },
	{ "c:/doa2/bin/m_janlee.mot", 0x01CF0D40, 0x014410 },
	{ "c:/doa2/bin/m_karate.mot", 0x01D05160, 0x03ACEC },
	{ "c:/doa2/bin/m_kasumi.mot", 0x01D3FE60, 0x075224 },
	{ "c:/doa2/bin/m_leifan.mot", 0x01DB50A0, 0x02DBE0 },
	{ "c:/doa2/bin/m_mama.mot", 0x01DE2C80, 0x00FD3C },
	{ "c:/doa2/bin/m_loran.mot", 0x01DF29C0, 0x011CC4 },
	{ "c:/doa2/bin/m_wakabs.mot", 0x01E046A0, 0x00F2E0 },
	{ "c:/doa2/bin/m_ryu.mot", 0x01E13980, 0x02D0D4 },
	{ "c:/doa2/bin/m_tengu.mot", 0x01E40A60, 0x02C8A8 },
	{ "c:/doa2/bin/m_tina.mot", 0x01E6D320, 0x01C60C },
	{ "c:/doa2/bin/m_zack.mot", 0x01E89940, 0x023050 },
	{ "c:/doa2/bin/c_zack.mot", 0x01EAC9A0, 0x007354 },
	{ "c:/doa2/bin/c_tina.mot", 0x01EB3D00, 0x004904 },
	{ "c:/doa2/bin/c_janlee.mot", 0x01EB8620, 0x005E58 },
	{ "c:/doa2/bin/c_ryu.mot", 0x01EBE480, 0x002FD4 },
	{ "c:/doa2/bin/c_kasumi.mot", 0x01EC1460, 0x004A0C },
	{ "c:/doa2/bin/c_genfu.mot", 0x01EC5E80, 0x0052F4 },
	{ "c:/doa2/bin/c_bayman.mot", 0x01ECB180, 0x005938 },
	{ "c:/doa2/bin/c_bass.mot", 0x01ED0AC0, 0x004B20 },
	{ "c:/doa2/bin/c_leifan.mot", 0x01ED55E0, 0x00CB34 },
	{ "c:/doa2/bin/c_ayane.mot", 0x01EE2120, 0x004268 },
	{ "c:/doa2/bin/c_hika.mot", 0x01EE63A0, 0x0075AC },
	{ "c:/doa2/bin/c_karate.mot", 0x01EED960, 0x0048E8 },
	{ "c:/doa2/bin/c_ind.mot", 0x01EF2260, 0x00A9C8 },
	{ "c:/doa2/bin/c_tengu.mot", 0x01EFCC40, 0x005F54 },
	{ "c:/doa2/bin/c_mama.mot", 0x01F02BA0, 0x001AAC },
	{ "c:/doa2/bin/c_loran.mot", 0x01F04660, 0x001AAC },
	{ "c:/doa2/bin/c_wakabs.mot", 0x01F06120, 0x001F08 },
	{ "c:/doa2/dat/char/zac00/zac00.bin", 0x01F08040, 0x0F0E00 },
	{ "c:/doa2/dat/char/zac01/zac01.bin", 0x01FF8E40, 0x0C5A00 },
	{ "c:/doa2/dat/char/zac02/zac02.bin", 0x020BE840, 0x072C00 },
	{ "c:/doa2/dat/char/tin00/tin00.bin", 0x02131440, 0x0C5400 },
	{ "c:/doa2/dat/char/tin01/tin01.bin", 0x021F6840, 0x123000 },
	{ "c:/doa2/dat/char/tin02/tin02.bin", 0x02319840, 0x107600 },
	{ "c:/doa2/dat/char/jan00/jan00.bin", 0x02420E40, 0x10C0C0 },
	{ "c:/doa2/dat/char/jan01/jan01.bin", 0x0252CF00, 0x113E00 },
	{ "c:/doa2/dat/char/ryu00/ryu00.bin", 0x02640D00, 0x0DF800 },
	{ "c:/doa2/dat/char/ryu01/ryu01.bin", 0x02720500, 0x0D1C00 },
	{ "c:/doa2/dat/char/ryu02/ryu02.bin", 0x027F2100, 0x111400 },
	{ "c:/doa2/dat/char/kas00/kas00.bin", 0x02903500, 0x10DC00 },
	{ "c:/doa2/dat/char/kas01/kas01.bin", 0x02A11100, 0x0E6C00 },
	{ "c:/doa2/dat/char/kas02/kas02.bin", 0x02AF7D00, 0x117A00 },
	{ "c:/doa2/dat/char/kas03/kas03.bin", 0x02C0F700, 0x10A000 },
	{ "c:/doa2/dat/char/kas04/kas04.bin", 0x02D19700, 0x0CB800 },
	{ "c:/doa2/dat/char/gen00/gen00.bin", 0x02DE4F00, 0x0E6400 },
	{ "c:/doa2/dat/char/gen01/gen01.bin", 0x02ECB300, 0x0A6200 },
	{ "c:/doa2/dat/char/bay00/bay00.bin", 0x02F71500, 0x0F2400 },
	{ "c:/doa2/dat/char/bay01/bay01.bin", 0x03063900, 0x127400 },
	{ "c:/doa2/dat/char/bas00/bas00.bin", 0x0318AD00, 0x0B7E00 },
	{ "c:/doa2/dat/char/bas01/bas01.bin", 0x03242B00, 0x11E600 },
	{ "c:/doa2/dat/char/lei00/lei00.bin", 0x03361100, 0x0F2A00 },
	{ "c:/doa2/dat/char/lei01/lei01.bin", 0x03453B00, 0x107600 },
	{ "c:/doa2/dat/char/lei02/lei02.bin", 0x0355B100, 0x0DB500 },
	{ "c:/doa2/dat/char/aya00/aya00.bin", 0x03636600, 0x11FE00 },
	{ "c:/doa2/dat/char/aya01/aya01.bin", 0x03756400, 0x115600 },
	{ "c:/doa2/dat/char/aya02/aya02.bin", 0x0386BA00, 0x120200 },
	{ "c:/doa2/dat/char/hik00/hik00.bin", 0x0398BC00, 0x105C00 },
	{ "c:/doa2/dat/char/hik01/hik01.bin", 0x03A91800, 0x0FEE00 },
	{ "c:/doa2/dat/char/hik02/hik02.bin", 0x03B90600, 0x0EB480 },
	{ "c:/doa2/dat/char/kte00/kte00.bin", 0x03C7BA80, 0x126200 },
	{ "c:/doa2/dat/char/kte01/kte01.bin", 0x03DA1C80, 0x128800 },
	{ "c:/doa2/dat/char/tng00/tng00.bin", 0x03ECA480, 0x12D080 },
	{ "c:/doa2/dat/char/mam00/mam00.bin", 0x03FF7500, 0x115080 },
	{ "c:/doa2/dat/char/lor00/lor00.bin", 0x0410C580, 0x09BC00 },
	{ "c:/doa2/dat/char/wba00/wba00.bin", 0x041A8180, 0x114C80 },
	{ "c:/doa2/dat/char/lor00/lor00.bin", 0x042BCE00, 0x09BC00 },
	{ "c:/doa2/dat/char/zac00/zac00.apv", 0x04358A00, 0x0631A0 },
	{ "c:/doa2/dat/char/zac01/zac01.apv", 0x043BBBA0, 0x066F74 },
	{ "c:/doa2/dat/char/zac02/zac02.apv", 0x04422B20, 0x05383C },
	{ "c:/doa2/dat/char/tin00/tin00.apv", 0x04476360, 0x066FE8 },
	{ "c:/doa2/dat/char/tin01/tin01.apv", 0x044DD360, 0x068ED8 },
	{ "c:/doa2/dat/char/tin02/tin02.apv", 0x04546240, 0x0677D0 },
	{ "c:/doa2/dat/char/jan00/jan00.apv", 0x045ADA20, 0x048FB8 },
	{ "c:/doa2/dat/char/jan01/jan01.apv", 0x045F69E0, 0x05F340 },
	{ "c:/doa2/dat/char/ryu00/ryu00.apv", 0x04655D20, 0x0668F4 },
	{ "c:/doa2/dat/char/ryu01/ryu01.apv", 0x046BC620, 0x0668F4 },
	{ "c:/doa2/dat/char/ryu02/ryu02.apv", 0x04722F20, 0x05D3E4 },
	{ "c:/doa2/dat/char/kas00/kas00.apv", 0x04780320, 0x077E00 },
	{ "c:/doa2/dat/char/kas01/kas01.apv", 0x047F8120, 0x075450 },
	{ "c:/doa2/dat/char/kas02/kas02.apv", 0x0486D580, 0x07D170 },
	{ "c:/doa2/dat/char/kas03/kas03.apv", 0x048EA700, 0x0793F8 },
	{ "c:/doa2/dat/char/kas04/kas04.apv", 0x04963B00, 0x01D3D0 },
	{ "c:/doa2/dat/char/gen00/gen00.apv", 0x04980EE0, 0x04768C },
	{ "c:/doa2/dat/char/gen01/gen01.apv", 0x049C8580, 0x04768C },
	{ "c:/doa2/dat/char/bay00/bay00.apv", 0x04A0FC20, 0x05ADE4 },
	{ "c:/doa2/dat/char/bay01/bay01.apv", 0x04A6AA20, 0x05ADE4 },
	{ "c:/doa2/dat/char/bas00/bas00.apv", 0x04AC5820, 0x074F04 },
	{ "c:/doa2/dat/char/bas01/bas01.apv", 0x04B3A740, 0x06FF94 },
	{ "c:/doa2/dat/char/lei00/lei00.apv", 0x04BAA6E0, 0x05D608 },
	{ "c:/doa2/dat/char/lei01/lei01.apv", 0x04C07D00, 0x05C280 },
	{ "c:/doa2/dat/char/lei02/lei02.apv", 0x04C63F80, 0x05B970 },
	{ "c:/doa2/dat/char/aya00/aya00.apv", 0x04CBF900, 0x069B40 },
	{ "c:/doa2/dat/char/aya01/aya01.apv", 0x04D29440, 0x06F158 },
	{ "c:/doa2/dat/char/aya02/aya02.apv", 0x04D985A0, 0x0697F8 },
	{ "c:/doa2/dat/char/hik00/hik00.apv", 0x04E01DA0, 0x07A920 },
	{ "c:/doa2/dat/char/hik01/hik01.apv", 0x04E7C6C0, 0x07AD80 },
	{ "c:/doa2/dat/char/hik02/hik02.apv", 0x04EF7440, 0x077F88 },
	{ "c:/doa2/dat/char/kte00/kte00.apv", 0x04F6F3E0, 0x066D80 },
	{ "c:/doa2/dat/char/kte01/kte01.apv", 0x04FD6160, 0x066D80 },
	{ "c:/doa2/dat/char/tng00/tng00.apv", 0x0503CEE0, 0x06DA88 },
	{ "c:/doa2/dat/char/mam00/mam00.apv", 0x050AA980, 0x000020 },
	{ "c:/doa2/dat/char/lor00/lor00.apv", 0x050AA9A0, 0x005A90 },
	{ "c:/doa2/dat/char/wba00/wba00.apv", 0x050B0440, 0x000020 },
	{ "c:/doa2/dat/char/zac00/zac00.chr", 0x050B0460, 0x047070 },
	{ "c:/doa2/dat/char/zac01/zac01.chr", 0x050F74E0, 0x03B1A8 },
	{ "c:/doa2/dat/char/zac02/zac02.chr", 0x051326A0, 0x034D28 },
	{ "c:/doa2/dat/char/tin00/tin00.chr", 0x051673E0, 0x041D18 },
	{ "c:/doa2/dat/char/tin01/tin01.chr", 0x051A9100, 0x0422A8 },
	{ "c:/doa2/dat/char/tin02/tin02.chr", 0x051EB3C0, 0x03BD10 },
	{ "c:/doa2/dat/char/jan00/jan00.chr", 0x052270E0, 0x0472AC },
	{ "c:/doa2/dat/char/jan01/jan01.chr", 0x0526E3A0, 0x03F9C8 },
	{ "c:/doa2/dat/char/ryu00/ryu00.chr", 0x052ADD80, 0x050D6C },
	{ "c:/doa2/dat/char/ryu01/ryu01.chr", 0x052FEB00, 0x04FD74 },
	{ "c:/doa2/dat/char/ryu02/ryu02.chr", 0x0534E880, 0x037700 },
	{ "c:/doa2/dat/char/kas00/kas00.chr", 0x05385F80, 0x047BD8 },
	{ "c:/doa2/dat/char/kas01/kas01.chr", 0x053CDB60, 0x04C2C4 },
	{ "c:/doa2/dat/char/kas02/kas02.chr", 0x05419E40, 0x04C460 },
	{ "c:/doa2/dat/char/kas03/kas03.chr", 0x054662A0, 0x04F7BC },
	{ "c:/doa2/dat/char/kas04/kas04.chr", 0x054B5A60, 0x046248 },
	{ "c:/doa2/dat/char/gen00/gen00.chr", 0x054FBCC0, 0x037E80 },
	{ "c:/doa2/dat/char/gen01/gen01.chr", 0x05533B40, 0x0311E8 },
	{ "c:/doa2/dat/char/bay00/bay00.chr", 0x05564D40, 0x0379F4 },
	{ "c:/doa2/dat/char/bay01/bay01.chr", 0x0559C740, 0x038950 },
	{ "c:/doa2/dat/char/bas00/bas00.chr", 0x055D50A0, 0x03FF20 },
	{ "c:/doa2/dat/char/bas01/bas01.chr", 0x05614FC0, 0x04ABEC },
	{ "c:/doa2/dat/char/lei00/lei00.chr", 0x0565FBC0, 0x043788 },
	{ "c:/doa2/dat/char/lei01/lei01.chr", 0x056A3360, 0x047AF4 },
	{ "c:/doa2/dat/char/lei02/lei02.chr", 0x056EAE60, 0x045524 },
	{ "c:/doa2/dat/char/aya00/aya00.chr", 0x057303A0, 0x044F70 },
	{ "c:/doa2/dat/char/aya01/aya01.chr", 0x05775320, 0x0498F8 },
	{ "c:/doa2/dat/char/aya02/aya02.chr", 0x057BEC20, 0x049078 },
	{ "c:/doa2/dat/char/hik00/hik00.chr", 0x05807CA0, 0x051208 },
	{ "c:/doa2/dat/char/hik01/hik01.chr", 0x05858EC0, 0x051FD8 },
	{ "c:/doa2/dat/char/hik02/hik02.chr", 0x058AAEA0, 0x052D80 },
	{ "c:/doa2/dat/char/kte00/kte00.chr", 0x058FDC20, 0x0439D8 },
	{ "c:/doa2/dat/char/kte01/kte01.chr", 0x05941600, 0x042C08 },
	{ "c:/doa2/dat/char/tng00/tng00.chr", 0x05984220, 0x0467B4 },
	{ "c:/doa2/dat/char/mam00/mam00.chr", 0x059CA9E0, 0x040C14 },
	{ "c:/doa2/dat/char/lor00/lor00.chr", 0x05A0B600, 0x03D44C },
	{ "c:/doa2/dat/char/wba00/wba00.chr", 0x05A48A60, 0x0637C8 },
	{ "c:/doa2/dat/char/zac00/zac00.sup", 0x05AAC240, 0x00304C },
	{ "c:/doa2/dat/char/zac01/zac01.sup", 0x05AAF2A0, 0x002E5C },
	{ "c:/doa2/dat/char/zac02/zac02.sup", 0x05AB2100, 0x002B10 },
	{ "c:/doa2/dat/char/tin00/tin00.sup", 0x05AB4C20, 0x002054 },
	{ "c:/doa2/dat/char/tin01/tin01.sup", 0x05AB6C80, 0x002820 },
	{ "c:/doa2/dat/char/tin02/tin02.sup", 0x05AB94A0, 0x001C4C },
	{ "c:/doa2/dat/char/jan00/jan00.sup", 0x05ABB100, 0x002518 },
	{ "c:/doa2/dat/char/jan01/jan01.sup", 0x05ABD620, 0x002A44 },
	{ "c:/doa2/dat/char/ryu00/ryu00.sup", 0x05AC0080, 0x001B54 },
	{ "c:/doa2/dat/char/ryu01/ryu01.sup", 0x05AC1BE0, 0x001D14 },
	{ "c:/doa2/dat/char/ryu02/ryu02.sup", 0x05AC3900, 0x001FD0 },
	{ "c:/doa2/dat/char/kas00/kas00.sup", 0x05AC58E0, 0x001AD0 },
	{ "c:/doa2/dat/char/kas01/kas01.sup", 0x05AC73C0, 0x001BF4 },
	{ "c:/doa2/dat/char/kas02/kas02.sup", 0x05AC8FC0, 0x001CE4 },
	{ "c:/doa2/dat/char/kas03/kas03.sup", 0x05ACACC0, 0x001A40 },
	{ "c:/doa2/dat/char/kas04/kas04.sup", 0x05ACC700, 0x0036D4 },
	{ "c:/doa2/dat/char/gen00/gen00.sup", 0x05ACFDE0, 0x001594 },
	{ "c:/doa2/dat/char/gen01/gen01.sup", 0x05AD1380, 0x00269C },
	{ "c:/doa2/dat/char/bay00/bay00.sup", 0x05AD3A20, 0x001FCC },
	{ "c:/doa2/dat/char/bay01/bay01.sup", 0x05AD5A00, 0x001F00 },
	{ "c:/doa2/dat/char/bas00/bas00.sup", 0x05AD7900, 0x002928 },
	{ "c:/doa2/dat/char/bas01/bas01.sup", 0x05ADA240, 0x001F44 },
	{ "c:/doa2/dat/char/lei00/lei00.sup", 0x05ADC1A0, 0x002BB8 },
	{ "c:/doa2/dat/char/lei01/lei01.sup", 0x05ADED60, 0x001E78 },
	{ "c:/doa2/dat/char/lei02/lei02.sup", 0x05AE0BE0, 0x002304 },
	{ "c:/doa2/dat/char/aya00/aya00.sup", 0x05AE2F00, 0x00248C },
	{ "c:/doa2/dat/char/aya01/aya01.sup", 0x05AE53A0, 0x001F88 },
	{ "c:/doa2/dat/char/aya02/aya02.sup", 0x05AE7340, 0x002004 },
	{ "c:/doa2/dat/char/hik00/hik00.sup", 0x05AE9360, 0x0021C4 },
	{ "c:/doa2/dat/char/hik01/hik01.sup", 0x05AEB540, 0x0022EC },
	{ "c:/doa2/dat/char/hik02/hik02.sup", 0x05AED840, 0x0034C8 },
	{ "c:/doa2/dat/char/kte00/kte00.sup", 0x05AF0D20, 0x0021C4 },
	{ "c:/doa2/dat/char/kte01/kte01.sup", 0x05AF2F00, 0x0020D0 },
	{ "c:/doa2/dat/char/tng00/tng00.sup", 0x05AF4FE0, 0x0021E8 },
	{ "c:/doa2/dat/char/mam00/mam00.sup", 0x05AF71E0, 0x002EA4 },
	{ "c:/doa2/dat/char/lor00/lor00.sup", 0x05AFA0A0, 0x002904 },
	{ "c:/doa2/dat/char/wba00/wba00.sup", 0x05AFC9C0, 0x001F68 },
	{ "c:/doa2/dat/stage/stage00/stage00.chr", 0x05AFE940, 0x0AA1AC },
	{ "c:/doa2/dat/stage/stage02/stage02.chr", 0x05BA8B00, 0x07028C },
	{ "c:/doa2/dat/stage/stage03/stage03.chr", 0x05C18DA0, 0x0D146C },
	{ "c:/doa2/dat/stage/stage04/stage04.chr", 0x05CEA220, 0x028D84 },
	{ "c:/doa2/dat/stage/stage05/stage05.chr", 0x05D12FC0, 0x0E4948 },
	{ "c:/doa2/dat/stage/stage06/stage06.chr", 0x05DF7920, 0x00CA54 },
	{ "c:/doa2/dat/stage/stage09/stage09.chr", 0x05E04380, 0x0C7168 },
	{ "c:/doa2/dat/stage/stage10/stage10.chr", 0x05ECB500, 0x0C2DAC },
	{ "c:/doa2/dat/stage/stage11/stage11.chr", 0x05F8E2C0, 0x0F1E88 },
	{ "c:/doa2/dat/stage/stage12/stage12.chr", 0x06080160, 0x0F9E14 },
	{ "c:/doa2/dat/stage/stage13/stage13.chr", 0x06179F80, 0x0E95D4 },
	{ "c:/doa2/dat/stage/stage14/stage14.chr", 0x06263560, 0x0DB700 },
	{ "c:/doa2/dat/stage/stage15/stage15.chr", 0x0633EC60, 0x0E0FE4 },
	{ "c:/doa2/dat/stage/stage16/stage16.chr", 0x0641FC60, 0x0A3954 },
	{ "c:/doa2/dat/stage/stage17/stage17.chr", 0x064C35C0, 0x0973AC },
	{ "c:/doa2/dat/stage/stage18/stage18.chr", 0x0655A980, 0x0B56A0 },
	{ "c:/doa2/dat/stage/stage20/stage20.chr", 0x06610020, 0x0DFB3C },
	{ "c:/doa2/dat/stage/stage21/stage21.chr", 0x066EFB60, 0x0D188C },
	{ "c:/doa2/dat/stage/stage22/stage22.chr", 0x067C1400, 0x056CF0 },
	{ "c:/doa2/dat/stage/stage23/stage23.chr", 0x06818100, 0x0A48A0 },
	{ "c:/doa2/dat/stage/stage24/stage24.chr", 0x068BC9A0, 0x09C960 },
	{ "c:/doa2/dat/stage/stage27/stage27.chr", 0x06959300, 0x082C48 },
	{ "c:/doa2/dat/stage/stage29/stage29.chr", 0x069DBF60, 0x03C370 },
	{ "c:/doa2/dat/stage/stage00/stage00.bin", 0x06A182E0, 0x169D60 },
	{ "c:/doa2/dat/stage/stage02/stage02.bin", 0x06B82040, 0x0CB000 },
	{ "c:/doa2/dat/stage/stage03/stage03.bin", 0x06C4D040, 0x157E40 },
	{ "c:/doa2/dat/stage/stage04/stage04.bin", 0x06DA4E80, 0x0AFFA0 },
	{ "c:/doa2/dat/stage/stage05/stage05.bin", 0x06E54E20, 0x156120 },
	{ "c:/doa2/dat/stage/stage06/stage06.bin", 0x06FAAF40, 0x000100 },
	{ "c:/doa2/dat/stage/stage09/stage09.bin", 0x06FAB040, 0x10AC00 },
	{ "c:/doa2/dat/stage/stage10/stage10.bin", 0x070B5C40, 0x0A90A0 },
	{ "c:/doa2/dat/stage/stage11/stage11.bin", 0x0715ECE0, 0x07B120 },
	{ "c:/doa2/dat/stage/stage12/stage12.bin", 0x071D9E00, 0x0891A0 },
	{ "c:/doa2/dat/stage/stage13/stage13.bin", 0x07262FA0, 0x07E940 },
	{ "c:/doa2/dat/stage/stage14/stage14.bin", 0x072E18E0, 0x08E400 },
	{ "c:/doa2/dat/stage/stage15/stage15.bin", 0x0736FCE0, 0x14E9A0 },
	{ "c:/doa2/dat/stage/stage16/stage16.bin", 0x074BE680, 0x0C7FA0 },
	{ "c:/doa2/dat/stage/stage17/stage17.bin", 0x07586620, 0x0E6780 },
	{ "c:/doa2/dat/stage/stage18/stage18.bin", 0x0766CDA0, 0x164FC0 },
	{ "c:/doa2/dat/stage/stage20/stage20.bin", 0x077D1D60, 0x17B120 },
	{ "c:/doa2/dat/stage/stage21/stage21.bin", 0x0794CE80, 0x14A9E0 },
	{ "c:/doa2/dat/stage/stage22/stage22.bin", 0x07A97860, 0x0C2420 },
	{ "c:/doa2/dat/stage/stage23/stage23.bin", 0x07B59C80, 0x073C00 },
	{ "c:/doa2/dat/stage/stage24/stage24.bin", 0x07BCD880, 0x116140 },
	{ "c:/doa2/dat/stage/stage27/stage27.bin", 0x07CE39C0, 0x0E0780 },
	{ "c:/doa2/dat/stage/stage29/stage29.bin", 0x07DC4140, 0x08DCC0 },
	{ "c:/doa2/dat/stage/stage00/s00_dat.bin", 0x07E51E00, 0x00E97C },
	{ "c:/doa2/dat/stage/stage02/s02_dat.bin", 0x07E60780, 0x0074D8 },
	{ "c:/doa2/dat/stage/stage03/s03_dat.bin", 0x07E67C60, 0x022DD8 },
	{ "c:/doa2/dat/stage/stage04/s04_dat.bin", 0x07E8AA40, 0x000004 },
	{ "c:/doa2/dat/stage/stage05/s05_dat.bin", 0x07E8AA60, 0x025D90 },
	{ "c:/doa2/dat/stage/stage06/s06_dat.bin", 0x07EB0800, 0x000004 },
	{ "c:/doa2/dat/stage/stage09/s09_dat.bin", 0x07EB0820, 0x0174D8 },
	{ "c:/doa2/dat/stage/stage10/s10_dat.bin", 0x07EC7D00, 0x00962C },
	{ "c:/doa2/dat/stage/stage11/s11_dat.bin", 0x07ED1340, 0x004DB0 },
	{ "c:/doa2/dat/stage/stage12/s12_dat.bin", 0x07ED6100, 0x005F58 },
	{ "c:/doa2/dat/stage/stage13/s13_dat.bin", 0x07EDC060, 0x0107A0 },
	{ "c:/doa2/dat/stage/stage14/s14_dat.bin", 0x07EEC800, 0x07A9B4 },
	{ "c:/doa2/dat/stage/stage15/s15_dat.bin", 0x07F671C0, 0x024788 },
	{ "c:/doa2/dat/stage/stage16/s16_dat.bin", 0x07F8B960, 0x009798 },
	{ "c:/doa2/dat/stage/stage17/s17_dat.bin", 0x07F95100, 0x000004 },
	{ "c:/doa2/dat/stage/stage18/s18_dat.bin", 0x07F95120, 0x00A514 },
	{ "c:/doa2/dat/stage/stage20/s20_dat.bin", 0x07F9F640, 0x014C40 },
	{ "c:/doa2/dat/stage/stage21/s21_dat.bin", 0x07FB4280, 0x003AD0 },
	{ "c:/doa2/dat/stage/stage22/s22_dat.bin", 0x07FB7D60, 0x000004 },
	{ "c:/doa2/dat/stage/stage23/s23_dat.bin", 0x07FB7D80, 0x000004 },
	{ "c:/doa2/dat/stage/stage24/s24_dat.bin", 0x07FB7DA0, 0x007EBC },
	{ "c:/doa2/dat/stage/stage27/s27_dat.bin", 0x07FBFC60, 0x004A44 },
	{ "c:/doa2/dat/stage/stage29/s29_dat.bin", 0x07FC46C0, 0x000004 },
	{ "c:/doa2/bin/fight_se.bin", 0x07FC46E0, 0x15A15C },
	{ "c:/doa2/bin/sy_voice.bin", 0x0811E840, 0x03A7CC },
	{ "c:/doa2/bin/voice_kl.bin", 0x08159020, 0x07DA40 },
	{ "c:/doa2/bin/voice_tn.bin", 0x081D6A60, 0x04C8D8 },
	{ "c:/doa2/bin/voice_lu.bin", 0x08223340, 0x0768A0 },
	{ "c:/doa2/bin/voice_kt.bin", 0x08299BE0, 0x049240 },
	{ "c:/doa2/bin/voice_km.bin", 0x082E2E20, 0x06CC7C },
	{ "c:/doa2/bin/voice_ks.bin", 0x0834FAA0, 0x068028 },
	{ "c:/doa2/bin/voice_fa.bin", 0x083B7AE0, 0x069540 },
	{ "c:/doa2/bin/voice_hi.bin", 0x08421020, 0x0567B8 },
	{ "c:/doa2/bin/voice_gy.bin", 0x084777E0, 0x060C1C },
	{ "c:/doa2/bin/voice_ba.bin", 0x084D8400, 0x0C9A08 },
	{ "c:/doa2/bin/voice_le.bin", 0x085A1E20, 0x064580 },
	{ "c:/doa2/bin/voice_ay.bin", 0x086063A0, 0x05CF58 },
	{ "c:/doa2/bin/voice_tg.bin", 0x08663300, 0x0C2424 },
	{ "c:/doa2/bin/aicadrv.bin", 0x08725740, 0x00DF80 },
	{ "c:/doa2/bin/le_sng.bin", 0x087336C0, 0x0FD81C },
	{ "c:/doa2/bin/gy_sng.bin", 0x08830EE0, 0x14BDA0 },
	{ "c:/doa2/bin/fa_sng.bin", 0x0897CC80, 0x133B74 },
	{ "c:/doa2/bin/ba_sng.bin", 0x08AB0800, 0x1672E0 },
	{ "c:/doa2/bin/kt_sng.bin", 0x08C17AE0, 0x15ACD0 },
	{ "c:/doa2/bin/lu_sng.bin", 0x08D727C0, 0x15C9A0 },
	{ "c:/doa2/bin/km_sng.bin", 0x08ECF160, 0x16ED84 },
	{ "c:/doa2/bin/za_sng.bin", 0x0903DF00, 0x15F788 },
	{ "c:/doa2/bin/tn_sng.bin", 0x0919D6A0, 0x157FB8 },
	{ "c:/doa2/bin/ay_sng.bin", 0x092F5660, 0x13EC44 },
	{ "c:/doa2/bin/hi_sng.bin", 0x094342C0, 0x1480EC },
	{ "c:/doa2/bin/ks_sng.bin", 0x0957C3C0, 0x16E96C },
	{ "c:/doa2/bin/tg_sng.bin", 0x096EAD40, 0x13804C },
	{ "c:/doa2/bin/opn_sng.bin", 0x09822DA0, 0x16E248 },
	{ "c:/doa2/bin/kl_clr.bin", 0x09991000, 0x07A214 },
	{ "c:/doa2/bin/le_clr.bin", 0x09A0B220, 0x0ED64C },
	{ "c:/doa2/bin/lu_clr.bin", 0x09AF8880, 0x103528 },
	{ "c:/doa2/bin/sel_sng.bin", 0x09BFBDC0, 0x0AE188 },
	{ "c:/doa2/bin/end_sng.bin", 0x09CA9F60, 0x16D020 },
	{ "c:/doa2/bin/ne_sng.bin", 0x09E16F80, 0x13D68C },
	{ "c:/doa2/bin/ay_c1.bin", 0x09F54620, 0x009FF0 },
	{ "c:/doa2/bin/ay_c2.bin", 0x09F5E620, 0x005AFC },
	{ "c:/doa2/bin/ay_c3.bin", 0x09F64120, 0x05DA10 },
	{ "c:/doa2/bin/ay_end.bin", 0x09FC1B40, 0x037A20 },
	{ "c:/doa2/bin/ba_c1.bin", 0x09FF9560, 0x039220 },
	{ "c:/doa2/bin/ba_c2.bin", 0x0A032780, 0x01D41C },
	{ "c:/doa2/bin/ba_end.bin", 0x0A04FBA0, 0x0175D0 },
	{ "c:/doa2/bin/ba_end2.bin", 0x0A067180, 0x03D9D4 },
	{ "c:/doa2/bin/fa_c1.bin", 0x0A0A4B60, 0x0192C4 },
	{ "c:/doa2/bin/fa_end.bin", 0x0A0BDE40, 0x028848 },
	{ "c:/doa2/bin/gy_c1.bin", 0x0A0E66A0, 0x036178 },
	{ "c:/doa2/bin/gy_end.bin", 0x0A11C820, 0x01B5C8 },
	{ "c:/doa2/bin/hi_c1.bin", 0x0A137E00, 0x03D4F4 },
	{ "c:/doa2/bin/hi_c2.bin", 0x0A175300, 0x02E218 },
	{ "c:/doa2/bin/hi_c3.bin", 0x0A1A3520, 0x0187DC },
	{ "c:/doa2/bin/hi_c4.bin", 0x0A1BBD00, 0x02B2EC },
	{ "c:/doa2/bin/hi_c5.bin", 0x0A1E7000, 0x00811C },
	{ "c:/doa2/bin/hi_end.bin", 0x0A1EF120, 0x006C40 },
	{ "c:/doa2/bin/kl_c1.bin", 0x0A1F5D60, 0x0225F4 },
	{ "c:/doa2/bin/kl_c2.bin", 0x0A218360, 0x01FAE4 },
	{ "c:/doa2/bin/kl_end.bin", 0x0A237E60, 0x0143BC },
	{ "c:/doa2/bin/km_c1.bin", 0x0A24C220, 0x065B70 },
	{ "c:/doa2/bin/km_c2.bin", 0x0A2B1DA0, 0x04CA08 },
	{ "c:/doa2/bin/km_end.bin", 0x0A2FE7C0, 0x0433CC },
	{ "c:/doa2/bin/ks_c1.bin", 0x0A341BA0, 0x08165C },
	{ "c:/doa2/bin/ks_c2.bin", 0x0A3C3200, 0x02B8BC },
	{ "c:/doa2/bin/ks_c3.bin", 0x0A3EEAC0, 0x02460C },
	{ "c:/doa2/bin/ks_c4.bin", 0x0A4130E0, 0x017FD8 },
	{ "c:/doa2/bin/ks_end.bin", 0x0A42B0C0, 0x02A040 },
	{ "c:/doa2/bin/kt_c1.bin", 0x0A455100, 0x006888 },
	{ "c:/doa2/bin/kt_end.bin", 0x0A45B9A0, 0x024BB4 },
	{ "c:/doa2/bin/le_c2.bin", 0x0A480560, 0x0149B0 },
	{ "c:/doa2/bin/lu_end.bin", 0x0A494F20, 0x027718 },
	{ "c:/doa2/bin/tg_c123.bin", 0x0A4BC640, 0x087388 },
	{ "c:/doa2/bin/tn_c1.bin", 0x0A5439E0, 0x020D04 },
	{ "c:/doa2/bin/ay_vskt.bin", 0x0A564700, 0x007E28 },
	{ "c:/doa2/bin/km_vsks.bin", 0x0A56C540, 0x0081D0 },
	{ "c:/doa2/bin/km_vskt.bin", 0x0A574720, 0x00A304 },
	{ "c:/doa2/bin/bgm_01.bin", 0x0A57EA40, 0x0C73A0 },
	{ "c:/doa2/bin/hi_uta.bin", 0x0A645DE0, 0x0AE660 },
	{ "c:/doa2/bin/tg_mai.bin", 0x0A6F4440, 0x06EBA8 },
	{ "c:/doa2/bin/ba_ms.bin", 0x0A763000, 0x0E265C },
	{ "c:/doa2/bin/dangset.bin", 0x0A845660, 0x051014 },
	{ "c:/doa2/bin/water.bin", 0x0A896680, 0x01CF44 },
	{ "c:/doa2/bin/brrizard.bin", 0x0A8B35E0, 0x0271E0 },
	{ "c:/doa2/dat/efc/efc0/efc0.chr", 0x0A8DA7C0, 0x041924 },
	{ "c:/doa2/dat/efc/efc0/efc0.bin", 0x0A91C100, 0x0FFEA0 },
	{ "c:/doa2/dat/efc/fix/fix.chr", 0x0AA1BFA0, 0x005F3C },
	{ "c:/doa2/dat/efc/fix/fix.bin", 0x0AA21EE0, 0x004080 },
	{ "c:/doa2/dat/sprite/base/sprite.bin", 0x0AA25F60, 0x054580 },
	{ "c:/doa2/dat/sprite/demo/sprite.bin", 0x0AA7A4E0, 0x08C000 },
	{ "c:/doa2/dat/sprite/game/sprite.bin", 0x0AB064E0, 0x100E00 },
	{ "c:/doa2/dat/sprite/ending/sprite.bin", 0x0AC072E0, 0x0C0000 },
	{ "c:/doa2/dat/sprite/select/sel_spr.bin", 0x0ACC72E0, 0x0EE880 },
	{ "c:/doa2/dat/sprite/test/test_spr.bin", 0x0ADB5B60, 0x122300 },
	{ "c:/doa2/dat/sprite/movie_tg/sprite.bin", 0x0AED7E60, 0x015000 },
	{ "c:/doa2/dat/sprite/movie_hi/sprite.bin", 0x0AEECE60, 0x00C000 },
	{ "c:/doa2/dat/sprite/prof_j/sprite.bin", 0x0AEF8E60, 0x060000 },
	{ "c:/doa2/dat/sprite/prof_e/sprite.bin", 0x0AF58E60, 0x060000 },
};

/* the settings' ranges and defaults */
Sint8 setting_tbl[SETTING_MAX][3] = {
	{ 0, 3, 1 },		/* SET_STORY_LEVEL */
	{ 0, 3, 1 },		/* SET_TIME_LEVEL */
	{ 0, 3, 1 },		/* SET_TAG_LEVEL */
	{ 0, 3, 1 },		/* SET_SURV_LEVEL */
	{ 0, 5, 2 },		/* SET_STORY_LIFE_FREE */
	{ 0, 5, 2 },		/* SET_TIME_LIFE */
	{ 0, 5, 2 },		/* SET_TAG_LIFE */
	{ 0, 5, 2 },		/* SET_SURV_LIFE */
	{ 0, 5, 2 },		/* SET_VS_LIFE */
	{ 0, 4, 1 },		/* SET_VS_TIME */
	{ 0, 4, 1 },		/* SET_UNK_10 */
	{ 0, 4, 1 },		/* SET_TIME_TIME */
	{ 0, 4, 1 },		/* SET_SURV_TIME */
	{ 0, 4, 0 },		/* SET_STORY_POINT */
	{ 0, 4, 1 },		/* SET_VS_POINT */
	{ 0, 4, 0 },		/* SET_TAG_POINT */
	{ 0, 4, 0 },		/* SET_UNK_16 */
	{ 0, 4, 1 },		/* SET_TIME_POINT */
	{ 0, 4, 1 },		/* SET_UNK_18 */
	{ 0, 1, 0 },		/* SET_CONT_SEL */
	{ 0, 5, 0 },		/* SET_VS_STAGE */
	{ 0, 9, 0 },		/* SET_VS_FINISH */
	{ 0, 1, 1 },		/* SET_TITLE_VOICE */
	{ 0, 1, 0 },		/* SET_UNK_23 */
	{ 0, 1, 0 },		/* SET_UNK_24 */
	{ 0, 1, 0 },		/* SET_UNK_25 */
	{ 0, 2, 0 },		/* SET_NATION */
	{ 0, 1, 1 },		/* SET_OPEN_STORY */
	{ 0, 1, 1 },		/* SET_OPEN_TIME */
	{ 0, 1, 1 },		/* SET_OPEN_TAG */
	{ 0, 1, 1 },		/* SET_OPEN_SURV */
	{ 0, 4, 1 },		/* SET_STORY_LIFE */
	{ 0, 1, 0 },		/* SET_SPEAKER */
	{ -64, 63, 0 },		/* SET_BGM_VOL */
	{ -64, 63, 20 },		/* SET_SE_VOL */
	{ -64, 63, 0 },		/* SET_VOICE_VOL */
	{ -64, 63, 0 },		/* SET_SYS_VOL */
	{ 0, 1, 1 },		/* SET_UNK_37 */
	{ 0, 1, 1 },		/* SET_UNK_38 */
	{ 0, 1, 1 },		/* SET_UNK_39 */
} ;

/* the rankings' first records */
RANK rank_time_att_def[RANK_MAX] = {
	{ 11898, LEIFANG, "A6M2" },
	{ 12155, KASUMI, "PRAYER" },
	{ 12658, EIN, "B-BELT" },
	{ 12681, HELENA, "AX" },
	{ 13124, ZACK, "HARUMAGE" },
	{ 13329, TINA, "DEN" },
	{ 14489, JANNLEE, "999" },
	{ 14991, HAYABUSA, "NABE" },
	{ 19813, LEIFANG, "SAWA" },
	{ 20013, AYANE, "4WD" },
} ;
RANK rank_b_def[RANK_MAX] = {		/* of a ranking that is never read */
	{ 12600, KASUMI, "KASUMI" },
	{ 16200, EIN, "EIN" },
	{ 19800, HELENA, "HELENA" },
	{ 23400, LEON, "LEON" },
	{ 27000, GENFU, "GEN FU" },
	{ 30600, BASS, "BASS" },
	{ 34200, AYANE, "AYANE" },
	{ 37800, LEIFANG, "LEI FANG" },
	{ 41400, TINA, "TINA" },
	{ 45000, JANNLEE, "JANN LEE" },
} ;
RANK_TAG rank_tag_def[RANK_MAX] = {
	{ 18000, { KASUMI, HAYABUSA }, "KASUMI HAYABUSA" },
	{ 21600, { AYANE, EIN }, "AYANE EIN" },
	{ 25200, { GENFU, HELENA }, "GENFU HELENA" },
	{ 28800, { JANNLEE, LEIFANG }, "JANNLEE LEIFANG" },
	{ 32400, { TINA, BASS }, "TINA BASS" },
	{ 36000, { ZACK, LEON }, "ZACK LEON" },
	{ 39600, { KASUMI, AYANE }, "KASUMI AYANE" },
	{ 43200, { LEIFANG, HELENA }, "LEIFANG HELENA" },
	{ 46800, { EIN, HAYABUSA }, "EIN HAYABUSA" },
	{ 50400, { TINA, ZACK }, "TINA ZACK" },
} ;
RANK_SURV rank_surv_def[RANK_MAX] = {
	{ 3012759, 30, KASUMI, "ZEKE" },
	{ 2503223, 28, EIN, "AKAGI" },
	{ 2250073, 23, LEON, "DDT" },
	{ 2135308, 25, HELENA, "EDO" },
	{ 2104019, 20, GENFU, "X-RAY" },
	{ 1753703, 18, BASS, "JASMINE" },
	{ 1544003, 15, AYANE, "DORA" },
	{ 1001762, 13, LEIFANG, "MIG" },
	{ 662001, 10, KASUMI, "SIAWASE" },
	{ 447841, 8, JANNLEE, "KOS" },
} ;

/* the tag teams: the first of each character's pairs, and the pairs */
Uint8 tag_pair_no[FIGHTER_MAX] = {
	0, 11, 21, 30, 38, 45, 51, 56, 60, 63, 65, 65, 65, 65, 65, 65, 0, 0
} ;

Uint8 tag_pair[TAG_PAIR_MAX][2] = {
	{ ZACK, TINA },
	{ ZACK, JANNLEE },
	{ ZACK, EIN },
	{ ZACK, HAYABUSA },
	{ ZACK, KASUMI },
	{ ZACK, GENFU },
	{ ZACK, HELENA },
	{ ZACK, LEON },
	{ ZACK, BASS },
	{ ZACK, LEIFANG },
	{ ZACK, AYANE },
	{ TINA, JANNLEE },
	{ TINA, EIN },
	{ TINA, HAYABUSA },
	{ TINA, KASUMI },
	{ TINA, GENFU },
	{ TINA, HELENA },
	{ TINA, LEON },
	{ TINA, BASS },
	{ TINA, LEIFANG },
	{ TINA, AYANE },
	{ JANNLEE, EIN },
	{ JANNLEE, HAYABUSA },
	{ JANNLEE, KASUMI },
	{ JANNLEE, GENFU },
	{ JANNLEE, HELENA },
	{ JANNLEE, LEON },
	{ JANNLEE, BASS },
	{ JANNLEE, LEIFANG },
	{ JANNLEE, AYANE },
	{ EIN, HAYABUSA },
	{ EIN, KASUMI },
	{ EIN, GENFU },
	{ EIN, HELENA },
	{ EIN, LEON },
	{ EIN, BASS },
	{ EIN, LEIFANG },
	{ EIN, AYANE },
	{ HAYABUSA, KASUMI },
	{ HAYABUSA, GENFU },
	{ HAYABUSA, HELENA },
	{ HAYABUSA, LEON },
	{ HAYABUSA, BASS },
	{ HAYABUSA, LEIFANG },
	{ HAYABUSA, AYANE },
	{ KASUMI, GENFU },
	{ KASUMI, HELENA },
	{ KASUMI, LEON },
	{ KASUMI, BASS },
	{ KASUMI, LEIFANG },
	{ KASUMI, AYANE },
	{ GENFU, HELENA },
	{ GENFU, LEON },
	{ GENFU, BASS },
	{ GENFU, LEIFANG },
	{ GENFU, AYANE },
	{ HELENA, LEON },
	{ HELENA, BASS },
	{ HELENA, LEIFANG },
	{ HELENA, AYANE },
	{ LEON, BASS },
	{ LEON, LEIFANG },
	{ LEON, AYANE },
	{ BASS, LEIFANG },
	{ BASS, AYANE },
	{ LEIFANG, AYANE },
} ;

Sint32 file_host_load( Uint8 *buf, char *name ) ;
#pragma inline( file_host_load )

/* a file from the host PC, read a piece at a time; its size */
Sint32 file_host_load( Uint8 *buf, char *name )
{
	Uint8 *p ;
	Sint32 fp ;
	Uint32 n ;

	p = buf ;
	fp = fopen( name ) ;
	while( ( n = fread( p, 1, HOST_READ_SIZE, fp ) ) != 0 ) p = p + n ;
	fclose( fp ) ;
	return p - buf ;
}

/* a file into buf, from the cart if the table has it, waiting for its DMA to end; its size */
Sint32 file_load( void *buf, char *name )
{
	Uint32 i ;

	for( i = 0 ; i < FILE_TBL_MAX ; i ++ ) {
		if( strcmp( name, file_tbl[i].name ) == 0 ) break ;
	}
	if( i == FILE_TBL_MAX ) return file_host_load( buf, name ) ;
	cache_purge( ( Uint32 )buf & 0x0FFFFFFF, file_tbl[i].size < CACHE_LINE ? CACHE_LINE : file_tbl[i].size ) ;
	nlaROMTypeSet( 1, 0 ) ;
	nlaReadROMDMA( file_tbl[i].ofs, buf, file_tbl[i].size, 0 ) ;
	return file_tbl[i].size ;
}

/* the same, the cart's DMA only started */
Sint32 file_load_start( void *buf, char *name )
{
	Uint32 i ;

	for( i = 0 ; i < FILE_TBL_MAX ; i ++ ) {
		if( strcmp( name, file_tbl[i].name ) == 0 ) break ;
	}
	if( i == FILE_TBL_MAX ) return file_host_load( buf, name ) ;
	cache_purge( ( Uint32 )buf & 0x0FFFFFFF, file_tbl[i].size < CACHE_LINE ? CACHE_LINE : file_tbl[i].size ) ;
	nlaROMTypeSet( 1, 0 ) ;
	nlaReadROMDMA( file_tbl[i].ofs, buf, file_tbl[i].size, 1 ) ;
	return file_tbl[i].size ;
}

/* a file's number in the table, -1 if it isn't there; nothing calls it */
Sint32 file_find( char *name )
{
	Uint32 i ;

	for( i = 0 ; i < FILE_TBL_MAX ; i ++ ) {
		if( strcmp( name, file_tbl[i].name ) == 0 ) break ;
	}
	if( i == FILE_TBL_MAX ) return -1 ;
	return i ;
}

/* the distance between two points; nothing calls it */
Float dist3( Float x0, Float y0, Float z0, Float x1, Float y1, Float z1 )
{
	Float dx, dy, dz ;
	Float d ;

	dx = x0 - x1 ;
	dy = y0 - y1 ;
	dz = z0 - z1 ;
	d = dx * dx + dy * dy + dz * dz ;
	return nlAbsSqrt( d ) ;
}

/* the distance between two places on the floor */
Float dist2( Float x0, Float z0, Float x1, Float z1 )
{
	Float dx, dz ;
	Float d ;

	dx = x0 - x1 ;
	dz = z0 - z1 ;
	d = dx * dx + dz * dz ;
	return nlAbsSqrt( d ) ;
}

/* section no of player pl's move data */
void *slot_get( Uint8 pl, Uint8 no )
{
	Uint32 *p ;
	Uint8 slot ;

	if( pl == 0 ) slot = pl_info[0].slot ;
	else slot = pl_info[1].slot ;
	switch( slot ) {
	case 0 : p = SLOT0 ; break ;
	case 1 : p = SLOT1 ; break ;
	case 2 : p = SLOT2 ; break ;
	default : p = SLOT3 ; break ;
	}
	return ( void * )p[no] ;
}

/* section no of the move data in a slot */
void *slot_data( Uint8 slot, Uint8 no )
{
	Uint32 *p ;

	switch( slot ) {
	case 0 : p = SLOT0 ; break ;
	case 1 : p = SLOT1 ; break ;
	case 2 : p = SLOT2 ; break ;
	default : p = SLOT3 ; break ;
	}
	return ( void * )p[no] ;
}

/* whether player pl's credits pay for a start, or with cont for a continue (CREDIT_), at the least a mode costs.
   Tecmo's slip: with a slot for each player, player 0's is never read. Nothing calls this or the next two */
Sint32 credit_stat( Uint32 cont, Sint32 pl )
{
	Uint32 cost ;
	Uint32 n ;
	Sint32 coin ;
	Sint32 ret ;

	if( credit.free_play != 1 ) {
		cost = credit.cost[cont] ;
		if( cost > credit.cost[cont + COST_STORY_START] ) cost = credit.cost[cont + COST_STORY_START] ;
		if( cost > credit.cost[cont + COST_TAG_START] ) cost = credit.cost[cont + COST_TAG_START] ;
		if( credit.chute_type == CHUTE_COMMON ) {
			n = credit.slot[0].credit ;
			coin = credit.slot[0].coin ;
		}
		else if( pl ) {
			n = credit.slot[1].credit ;
			coin = credit.slot[1].coin ;
		}
		if( n == 0 ) {
			if( coin == 0 ) ret = CREDIT_NONE ;
			else ret = CREDIT_SOME ;
		}
		else if( cost > n ) ret = CREDIT_SOME ;
		else ret = CREDIT_READY ;
	}
	else ret = CREDIT_READY ;
	return ret ;
}

/* the same for one mode, with the same slip */
Sint32 credit_stat_kind( Sint32 kind, Sint32 cont, Sint32 pl )
{
	Uint32 cost ;
	Uint32 n ;
	Sint32 coin ;
	Sint32 ret ;

	if( credit.free_play != 1 ) {
		switch( kind ) {
		case MODE_STORY : cost = credit.cost[cont + COST_STORY_START] ; break ;
		case MODE_TIME : cost = credit.cost[cont] ; break ;
		case MODE_TAG : cost = credit.cost[cont + COST_TAG_START] ; break ;
		}
		if( credit.chute_type == CHUTE_COMMON ) {
			n = credit.slot[0].credit ;
			coin = credit.slot[0].coin ;
		}
		else if( pl ) {
			n = credit.slot[1].credit ;
			coin = credit.slot[1].coin ;
		}
		if( n == 0 ) {
			if( coin == 0 ) ret = CREDIT_NONE ;
			else ret = CREDIT_SOME ;
		}
		else if( cost > n ) ret = CREDIT_SOME ;
		else ret = CREDIT_READY ;
	}
	else ret = CREDIT_READY ;
	return ret ;
}

/* a start or a continue in a mode paid for, counted in the bookkeeping. Tecmo's slip: it is counted before
   the credits are looked at, and again if they were enough */
Sint32 credit_use( Sint32 kind, Sint32 cont, Sint32 pl )
{
	Sint32 n ;
	Sint32 ret ;

	if( credit.free_play != 1 ) {
		switch( kind ) {
		case MODE_STORY : n = cont + COST_STORY_START ; backup[0].credit_story += credit.cost[n] ; break ;
		case MODE_TIME : n = cont ; backup[0].credit_time += credit.cost[n] ; break ;
		case MODE_TAG : n = cont + COST_TAG_START ; backup[0].credit_tag += credit.cost[n] ; break ;
		}
		ret = nlaCheckCreditEnough( pl, n ) ;
		if( ret == CREDIT_READY ) {
			switch( kind ) {
			case MODE_STORY : backup[0].credit_story += credit.cost[n] ; break ;
			case MODE_TIME : backup[0].credit_time += credit.cost[n] ; break ;
			case MODE_TAG : backup[0].credit_tag += credit.cost[n] ; break ;
			}
		}
	}
	else ret = CREDIT_READY ;
	return ret ;
}

/* a new backup: the settings' defaults, the rankings' first records, the dates and the title */
void backup_init( void )
{
	RTC_TIME rtc ;

	setting_default( SET_STORY_LEVEL ) ;
	setting_default( SET_TIME_LEVEL ) ;
	setting_default( SET_TAG_LEVEL ) ;
	setting_default( SET_SURV_LEVEL ) ;
	setting_default( SET_CONT_SEL ) ;
	setting_default( SET_VS_TIME ) ;
	setting_default( SET_UNK_10 ) ;
	setting_default( SET_TIME_TIME ) ;
	setting_default( SET_SURV_TIME ) ;
	setting_default( SET_STORY_LIFE ) ;
	setting_default( SET_UNK_39 ) ;
	setting_default( SET_SPEAKER ) ;
	setting_default( SET_BGM_VOL ) ;
	setting_default( SET_SE_VOL ) ;
	setting_default( SET_VOICE_VOL ) ;
	setting_default( SET_SYS_VOL ) ;
	setting_default( SET_UNK_37 ) ;
	rank_init() ;
	backup[0].sec_all = 0 ;
	backup[0].unk_16DC = 0 ;
	nlaGetRTC( &rtc ) ;
	backup[0].date_init.year = rtc.year ;
	backup[0].date_init.month = rtc.month ;
	backup[0].date_init.day = rtc.day ;
	backup[0].date_init.hour = rtc.hour ;
	backup[0].date_init.min = rtc.min ;
	backup[0].date_init.sec = rtc.sec ;
	backup[0].date_boot.year = 0 ;
	backup[0].date_boot.month = 0 ;
	backup[0].date_boot.day = 0 ;
	backup[0].date_boot.hour = 0 ;
	backup[0].date_boot.min = 0 ;
	backup[0].date_boot.sec = 0 ;
	backup[0].date_save.year = 0 ;
	backup[0].date_save.month = 0 ;
	backup[0].date_save.day = 0 ;
	backup[0].date_save.hour = 0 ;
	backup[0].date_save.min = 0 ;
	backup[0].date_save.sec = 0 ;
	backup[0].unk_16C0 = 0 ;
	setting_default( SET_STORY_LIFE_FREE ) ;
	setting_default( SET_TIME_LIFE ) ;
	setting_default( SET_TAG_LIFE ) ;
	setting_default( SET_SURV_LIFE ) ;
	setting_default( SET_VS_LIFE ) ;
	setting_default( SET_STORY_POINT ) ;
	setting_default( SET_VS_POINT ) ;
	setting_default( SET_TAG_POINT ) ;
	setting_default( SET_UNK_16 ) ;
	setting_default( SET_TIME_POINT ) ;
	setting_default( SET_UNK_18 ) ;
	setting_default( SET_VS_FINISH ) ;
	setting_default( SET_TITLE_VOICE ) ;
	setting_default( SET_NATION ) ;
	record_init() ;
	setting_default( SET_VS_STAGE ) ;
	setting_default( SET_UNK_38 ) ;
	setting_default( SET_OPEN_STORY ) ;
	setting_default( SET_OPEN_TIME ) ;
	setting_default( SET_OPEN_TAG ) ;
	setting_default( SET_OPEN_SURV ) ;
	strcpy( backup[0].title, "DEAD OR ALIVE 2.1" ) ;
}

/* each setting in its range, else its default; SET_UNK_23 to SET_UNK_25 are left out, as in backup_init */
void setting_check( void )
{
	Uint32 bad ;

	bad = setting_bad( SET_STORY_LEVEL, backup[0].level_story ) ;
	if( bad ) setting_default( SET_STORY_LEVEL ) ;
	bad = setting_bad( SET_TIME_LEVEL, backup[0].level_time ) ;
	if( bad ) setting_default( SET_TIME_LEVEL ) ;
	bad = setting_bad( SET_TAG_LEVEL, backup[0].level_tag ) ;
	if( bad ) setting_default( SET_TAG_LEVEL ) ;
	bad = setting_bad( SET_SURV_LEVEL, backup[0].level_surv ) ;
	if( bad ) setting_default( SET_SURV_LEVEL ) ;
	bad = setting_bad( SET_STORY_LIFE_FREE, backup[0].life_free_story ) ;
	if( bad ) setting_default( SET_STORY_LIFE_FREE ) ;
	bad = setting_bad( SET_TIME_LIFE, backup[0].life_time ) ;
	if( bad ) setting_default( SET_TIME_LIFE ) ;
	bad = setting_bad( SET_TAG_LIFE, backup[0].life_tag ) ;
	if( bad ) setting_default( SET_TAG_LIFE ) ;
	bad = setting_bad( SET_SURV_LIFE, backup[0].life_surv ) ;
	if( bad ) setting_default( SET_SURV_LIFE ) ;
	bad = setting_bad( SET_VS_LIFE, backup[0].life_vs ) ;
	if( bad ) setting_default( SET_VS_LIFE ) ;
	bad = setting_bad( SET_VS_TIME, backup[0].time_vs ) ;
	if( bad ) setting_default( SET_VS_TIME ) ;
	bad = setting_bad( SET_UNK_10, backup[0].unk_0011 ) ;
	if( bad ) setting_default( SET_UNK_10 ) ;
	bad = setting_bad( SET_TIME_TIME, backup[0].time_time ) ;
	if( bad ) setting_default( SET_TIME_TIME ) ;
	bad = setting_bad( SET_SURV_TIME, backup[0].time_surv ) ;
	if( bad ) setting_default( SET_SURV_TIME ) ;
	bad = setting_bad( SET_STORY_POINT, backup[0].point_story ) ;
	if( bad ) setting_default( SET_STORY_POINT ) ;
	bad = setting_bad( SET_VS_POINT, backup[0].point_vs ) ;
	if( bad ) setting_default( SET_VS_POINT ) ;
	bad = setting_bad( SET_TAG_POINT, backup[0].point_tag ) ;
	if( bad ) setting_default( SET_TAG_POINT ) ;
	bad = setting_bad( SET_UNK_16, backup[0].unk_0A8B ) ;
	if( bad ) setting_default( SET_UNK_16 ) ;
	bad = setting_bad( SET_TIME_POINT, backup[0].point_time ) ;
	if( bad ) setting_default( SET_TIME_POINT ) ;
	bad = setting_bad( SET_UNK_18, backup[0].unk_0A8D ) ;
	if( bad ) setting_default( SET_UNK_18 ) ;
	bad = setting_bad( SET_CONT_SEL, backup[0].cont_sel ) ;
	if( bad ) setting_default( SET_CONT_SEL ) ;
	bad = setting_bad( SET_VS_STAGE, backup[0].vs_stage ) ;
	if( bad ) setting_default( SET_VS_STAGE ) ;
	bad = setting_bad( SET_VS_FINISH, backup[0].vs_finish ) ;
	if( bad ) setting_default( SET_VS_FINISH ) ;
	bad = setting_bad( SET_TITLE_VOICE, backup[0].title_voice ) ;
	if( bad ) setting_default( SET_TITLE_VOICE ) ;
	bad = setting_bad( SET_NATION, backup[0].nation ) ;
	if( bad ) setting_default( SET_NATION ) ;
	bad = setting_bad( SET_OPEN_STORY, backup[0].open_story ) ;
	if( bad ) setting_default( SET_OPEN_STORY ) ;
	bad = setting_bad( SET_OPEN_TIME, backup[0].open_time ) ;
	if( bad ) setting_default( SET_OPEN_TIME ) ;
	bad = setting_bad( SET_OPEN_TAG, backup[0].open_tag ) ;
	if( bad ) setting_default( SET_OPEN_TAG ) ;
	bad = setting_bad( SET_OPEN_SURV, backup[0].open_surv ) ;
	if( bad ) setting_default( SET_OPEN_SURV ) ;
	bad = setting_bad( SET_STORY_LIFE, backup[0].life_story ) ;
	if( bad ) setting_default( SET_STORY_LIFE ) ;
	bad = setting_bad( SET_UNK_37, backup[0].unk_001B ) ;
	if( bad ) setting_default( SET_UNK_37 ) ;
	bad = setting_bad( SET_UNK_38, backup[0].unk_16BD ) ;
	if( bad ) setting_default( SET_UNK_38 ) ;
	bad = setting_bad( SET_UNK_39, backup[0].unk_0014 ) ;
	if( bad ) setting_default( SET_UNK_39 ) ;
	bad = setting_bad( SET_SPEAKER, backup[0].speaker ) ;
	if( bad ) setting_default( SET_SPEAKER ) ;
	bad = setting_bad( SET_BGM_VOL, backup[0].bgm_vol ) ;
	if( bad ) setting_default( SET_BGM_VOL ) ;
	bad = setting_bad( SET_SE_VOL, backup[0].se_vol ) ;
	if( bad ) setting_default( SET_SE_VOL ) ;
	/* Tecmo's slip: the same one again */
	bad = setting_bad( SET_SE_VOL, backup[0].se_vol ) ;
	if( bad ) setting_default( SET_SE_VOL ) ;
	bad = setting_bad( SET_VOICE_VOL, backup[0].voice_vol ) ;
	if( bad ) setting_default( SET_VOICE_VOL ) ;
	bad = setting_bad( SET_SYS_VOL, backup[0].sys_vol ) ;
	if( bad ) setting_default( SET_SYS_VOL ) ;
}

/* whether a setting is out of its range */
Sint32 setting_bad( Sint32 no, Sint32 val )
{
	Sint32 ret ;

	ret = 0 ;
	switch( no ) {
	case SET_STORY_LEVEL :
		if( setting_tbl[SET_STORY_LEVEL][SET_MIN] > val || setting_tbl[SET_STORY_LEVEL][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_TIME_LEVEL :
		if( setting_tbl[SET_TIME_LEVEL][SET_MIN] > val || setting_tbl[SET_TIME_LEVEL][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_TAG_LEVEL :
		if( setting_tbl[SET_TAG_LEVEL][SET_MIN] > val || setting_tbl[SET_TAG_LEVEL][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_SURV_LEVEL :
		if( setting_tbl[SET_SURV_LEVEL][SET_MIN] > val || setting_tbl[SET_SURV_LEVEL][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_STORY_LIFE_FREE :
		if( setting_tbl[SET_STORY_LIFE_FREE][SET_MIN] > val || setting_tbl[SET_STORY_LIFE_FREE][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_TIME_LIFE :
		if( setting_tbl[SET_TIME_LIFE][SET_MIN] > val || setting_tbl[SET_TIME_LIFE][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_TAG_LIFE :
		if( setting_tbl[SET_TAG_LIFE][SET_MIN] > val || setting_tbl[SET_TAG_LIFE][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_SURV_LIFE :
		if( setting_tbl[SET_SURV_LIFE][SET_MIN] > val || setting_tbl[SET_SURV_LIFE][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_VS_LIFE :
		if( setting_tbl[SET_VS_LIFE][SET_MIN] > val || setting_tbl[SET_VS_LIFE][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_VS_TIME :
		if( setting_tbl[SET_VS_TIME][SET_MIN] > val || setting_tbl[SET_VS_TIME][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_UNK_10 :
		if( setting_tbl[SET_UNK_10][SET_MIN] > val || setting_tbl[SET_UNK_10][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_TIME_TIME :
		if( setting_tbl[SET_TIME_TIME][SET_MIN] > val || setting_tbl[SET_TIME_TIME][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_SURV_TIME :
		if( setting_tbl[SET_SURV_TIME][SET_MIN] > val || setting_tbl[SET_SURV_TIME][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_STORY_POINT :
		if( setting_tbl[SET_STORY_POINT][SET_MIN] > val || setting_tbl[SET_STORY_POINT][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_VS_POINT :
		if( setting_tbl[SET_VS_POINT][SET_MIN] > val || setting_tbl[SET_VS_POINT][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_TAG_POINT :
		if( setting_tbl[SET_TAG_POINT][SET_MIN] > val || setting_tbl[SET_TAG_POINT][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_UNK_16 :
		if( setting_tbl[SET_UNK_16][SET_MIN] > val || setting_tbl[SET_UNK_16][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_TIME_POINT :
		if( setting_tbl[SET_TIME_POINT][SET_MIN] > val || setting_tbl[SET_TIME_POINT][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_UNK_18 :
		if( setting_tbl[SET_UNK_18][SET_MIN] > val || setting_tbl[SET_UNK_18][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_CONT_SEL :
		if( setting_tbl[SET_CONT_SEL][SET_MIN] > val || setting_tbl[SET_CONT_SEL][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_VS_STAGE :
		if( setting_tbl[SET_VS_STAGE][SET_MIN] > val || setting_tbl[SET_VS_STAGE][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_VS_FINISH :
		if( setting_tbl[SET_VS_FINISH][SET_MIN] > val || setting_tbl[SET_VS_FINISH][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_TITLE_VOICE :
		if( setting_tbl[SET_TITLE_VOICE][SET_MIN] > val || setting_tbl[SET_TITLE_VOICE][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_UNK_23 :
		if( setting_tbl[SET_UNK_23][SET_MIN] > val || setting_tbl[SET_UNK_23][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_UNK_24 :
		if( setting_tbl[SET_UNK_24][SET_MIN] > val || setting_tbl[SET_UNK_24][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_UNK_25 :
		if( setting_tbl[SET_UNK_25][SET_MIN] > val || setting_tbl[SET_UNK_25][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_UNK_37 :
		if( setting_tbl[SET_UNK_37][SET_MIN] > val || setting_tbl[SET_UNK_37][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_NATION :
		if( setting_tbl[SET_NATION][SET_MIN] > val || setting_tbl[SET_NATION][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_OPEN_STORY :
		if( setting_tbl[SET_OPEN_STORY][SET_MIN] > val || setting_tbl[SET_OPEN_STORY][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_OPEN_TIME :
		if( setting_tbl[SET_OPEN_TIME][SET_MIN] > val || setting_tbl[SET_OPEN_TIME][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_OPEN_TAG :
		if( setting_tbl[SET_OPEN_TAG][SET_MIN] > val || setting_tbl[SET_OPEN_TAG][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_OPEN_SURV :
		if( setting_tbl[SET_OPEN_SURV][SET_MIN] > val || setting_tbl[SET_OPEN_SURV][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_STORY_LIFE :
		if( setting_tbl[SET_STORY_LIFE][SET_MIN] > val || setting_tbl[SET_STORY_LIFE][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_UNK_38 :
		if( setting_tbl[SET_UNK_38][SET_MIN] > val || setting_tbl[SET_UNK_38][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_UNK_39 :
		if( setting_tbl[SET_UNK_39][SET_MIN] > val || setting_tbl[SET_UNK_39][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_SPEAKER :
		if( setting_tbl[SET_SPEAKER][SET_MIN] > val || setting_tbl[SET_SPEAKER][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_BGM_VOL :
		if( setting_tbl[SET_BGM_VOL][SET_MIN] > val || setting_tbl[SET_BGM_VOL][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_SE_VOL :
		if( setting_tbl[SET_SE_VOL][SET_MIN] > val || setting_tbl[SET_SE_VOL][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_VOICE_VOL :
		if( setting_tbl[SET_VOICE_VOL][SET_MIN] > val || setting_tbl[SET_VOICE_VOL][SET_MAX] < val ) ret = 1 ;
		break ;
	case SET_SYS_VOL :
		if( setting_tbl[SET_SYS_VOL][SET_MIN] > val || setting_tbl[SET_SYS_VOL][SET_MAX] < val ) ret = 1 ;
		break ;
	}
	return ret ;
}

/* a setting set to its default */
void setting_default( Sint32 no )
{
	switch( no ) {
	case SET_STORY_LEVEL :
		backup[0].level_story = setting_tbl[SET_STORY_LEVEL][SET_DEF] ;
		break ;
	case SET_TIME_LEVEL :
		backup[0].level_time = setting_tbl[SET_TIME_LEVEL][SET_DEF] ;
		break ;
	case SET_TAG_LEVEL :
		backup[0].level_tag = setting_tbl[SET_TAG_LEVEL][SET_DEF] ;
		break ;
	case SET_SURV_LEVEL :
		backup[0].level_surv = setting_tbl[SET_TAG_LEVEL][SET_DEF] ;	/* the tag battle's: Tecmo's slip, but the two are the same */
		break ;
	case SET_STORY_LIFE_FREE :
		backup[0].life_free_story = setting_tbl[SET_STORY_LIFE_FREE][SET_DEF] ;
		break ;
	case SET_TIME_LIFE :
		backup[0].life_time = setting_tbl[SET_TIME_LIFE][SET_DEF] ;
		break ;
	case SET_TAG_LIFE :
		backup[0].life_tag = setting_tbl[SET_TAG_LIFE][SET_DEF] ;
		break ;
	case SET_SURV_LIFE :
		backup[0].life_surv = setting_tbl[SET_SURV_LIFE][SET_DEF] ;
		break ;
	case SET_VS_LIFE :
		backup[0].life_vs = setting_tbl[SET_VS_LIFE][SET_DEF] ;
		break ;
	case SET_VS_TIME :
		backup[0].time_vs = setting_tbl[SET_VS_TIME][SET_DEF] ;
		break ;
	case SET_UNK_10 :
		backup[0].unk_0011 = setting_tbl[SET_UNK_10][SET_DEF] ;
		break ;
	case SET_TIME_TIME :
		backup[0].time_time = setting_tbl[SET_TIME_TIME][SET_DEF] ;
		break ;
	case SET_SURV_TIME :
		backup[0].time_surv = setting_tbl[SET_SURV_TIME][SET_DEF] ;
		break ;
	case SET_STORY_POINT :
		backup[0].point_story = setting_tbl[SET_STORY_POINT][SET_DEF] ;
		break ;
	case SET_VS_POINT :
		backup[0].point_vs = setting_tbl[SET_VS_POINT][SET_DEF] ;
		break ;
	case SET_TAG_POINT :
		backup[0].point_tag = setting_tbl[SET_TAG_POINT][SET_DEF] ;
		break ;
	case SET_UNK_16 :
		backup[0].unk_0A8B = setting_tbl[SET_UNK_16][SET_DEF] ;
		break ;
	case SET_TIME_POINT :
		backup[0].point_time = setting_tbl[SET_TIME_POINT][SET_DEF] ;
		break ;
	case SET_UNK_18 :
		backup[0].unk_0A8D = setting_tbl[SET_UNK_18][SET_DEF] ;
		break ;
	case SET_CONT_SEL :
		backup[0].cont_sel = setting_tbl[SET_CONT_SEL][SET_DEF] ;
		break ;
	case SET_VS_STAGE :
		backup[0].vs_stage = setting_tbl[SET_VS_STAGE][SET_DEF] ;
		break ;
	case SET_VS_FINISH :
		backup[0].vs_finish = setting_tbl[SET_VS_FINISH][SET_DEF] ;
		break ;
	case SET_TITLE_VOICE :
		backup[0].title_voice = setting_tbl[SET_TITLE_VOICE][SET_DEF] ;
		break ;
	case SET_UNK_23 :
		backup[0].unk_001D = setting_tbl[SET_UNK_23][SET_DEF] ;
		break ;
	case SET_UNK_24 :
		backup[0].unk_001E = setting_tbl[SET_UNK_24][SET_DEF] ;
		break ;
	case SET_UNK_25 :
		backup[0].unk_001F = setting_tbl[SET_UNK_25][SET_DEF] ;
		break ;
	case SET_NATION :
		backup[0].nation = setting_tbl[SET_NATION][SET_DEF] ;
		if( sys_info->country ) {
			if( sys_info->country == NATION_USA ) backup[0].nation = NATION_USA ;
			else backup[0].nation = NATION_EXPORT ;
		}
		break ;
	case SET_OPEN_STORY :
		backup[0].open_story = setting_tbl[SET_OPEN_STORY][SET_DEF] ;
		break ;
	case SET_OPEN_TIME :
		backup[0].open_time = setting_tbl[SET_OPEN_TIME][SET_DEF] ;
		break ;
	case SET_OPEN_TAG :
		backup[0].open_tag = setting_tbl[SET_OPEN_TAG][SET_DEF] ;
		break ;
	case SET_OPEN_SURV :
		backup[0].open_surv = setting_tbl[SET_OPEN_SURV][SET_DEF] ;
		break ;
	case SET_STORY_LIFE :
		backup[0].life_story = setting_tbl[SET_STORY_LIFE][SET_DEF] ;
		break ;
	case SET_SPEAKER :
		backup[0].speaker = setting_tbl[SET_SPEAKER][SET_DEF] ;
		break ;
	case SET_BGM_VOL :
		backup[0].bgm_vol = setting_tbl[SET_BGM_VOL][SET_DEF] ;
		break ;
	case SET_SE_VOL :
		backup[0].se_vol = setting_tbl[SET_SE_VOL][SET_DEF] ;
		break ;
	case SET_VOICE_VOL :
		backup[0].voice_vol = setting_tbl[SET_VOICE_VOL][SET_DEF] ;
		break ;
	case SET_SYS_VOL :
		backup[0].sys_vol = setting_tbl[SET_SYS_VOL][SET_DEF] ;
		break ;
	case SET_UNK_37 :
		backup[0].unk_001B = setting_tbl[SET_UNK_37][SET_DEF] ;
		break ;
	case SET_UNK_38 :
		backup[0].unk_16BD = setting_tbl[SET_UNK_38][SET_DEF] ;
		break ;
	case SET_UNK_39 :
		backup[0].unk_0014 = setting_tbl[SET_UNK_39][SET_DEF] ;
		break ;
	}
}

/* the rankings' first records, and the records by character cleared */
void rank_init( void )
{
	Uint32 n ;
	Sint32 i, j ;
	Sint32 time, story, tag ;

	for( n = 0 ; n < RANK_MAX ; n ++ ) backup[0].rank_time_att[n] = rank_time_att_def[n] ;
	for( n = 0 ; n < RANK_MAX ; n ++ ) backup[0].rank_b[n] = rank_b_def[n] ;
	for( n = 0 ; n < RANK_MAX ; n ++ ) backup[0].rank_tag[n] = rank_tag_def[n] ;
	for( n = 0 ; n < RANK_MAX ; n ++ ) backup[0].rank_surv[n] = rank_surv_def[n] ;
	for( i = 0, tag = 0, story = 0, time = 0 ; i < STAGE_TIME_MAX ; i ++ ) {
		backup[0].best_stage_time[BEST_TIME][i] = time ;
		backup[0].best_stage_time[BEST_STORY][i] = story ;
		backup[0].best_stage_time[BEST_TAG][i] = tag ;
		story = story + 1800 ;
		tag = tag + 3600 ;
		time = time + 3600 ;
	}
	for( i = 0 ; i < REC_CHR_MAX ; i ++ ) {
		for( j = 0 ; j < REC_CHR_MAX ; j ++ ) backup[0].win_chr[i][j] = 0 ;
		backup[0].use_chr[i] = 0 ;
		backup[0].unk_166C[i] = 0 ;
	}
	for( i = 0 ; i < TAG_PAIR_MAX ; i ++ ) {
		backup[0].team_win[i] = 0 ;
		backup[0].team_num[i] = 0 ;
		backup[0].use_team[i] = 0 ;
		backup[0].unk_1679[i] = 0 ;
	}
}

/* the bookkeeping cleared */
void record_init( void )
{
	Uint32 i ;

	backup[0].cnt_story = 0 ;
	backup[0].cnt_story_vs = 0 ;
	backup[0].cnt_tag = 0 ;
	backup[0].cnt_tag_vs = 0 ;
	backup[0].cnt_time = 0 ;
	backup[0].cnt_time_vs = 0 ;
	backup[0].cnt_surv = 0 ;
	backup[0].cnt_surv_vs = 0 ;
	backup[0].sec_story = 0 ;
	backup[0].sec_story_vs = 0 ;
	backup[0].sec_tag = 0 ;
	backup[0].sec_tag_vs = 0 ;
	backup[0].sec_time = 0 ;
	backup[0].sec_time_vs = 0 ;
	backup[0].sec_surv = 0 ;
	backup[0].sec_surv_vs = 0 ;
	backup[0].credit_story = 0 ;
	backup[0].credit_time = 0 ;
	backup[0].credit_tag = 0 ;
	backup[0].credit_surv = 0 ;
	backup[0].unk_0AE4 = 0 ;
	backup[0].cnt_service = 0 ;
	backup[0].unk_0AE8 = 0 ;
	for( i = 0 ; i < LEN_MAX ; i ++ ) {
		backup[0].len_story[i] = 0 ;
		backup[0].len_tag[i] = 0 ;
		backup[0].len_time[i] = 0 ;
		backup[0].len_surv[i] = 0 ;
		backup[0].len_vs[i] = 0 ;
		backup[0].len_vs_tag[i] = 0 ;
		backup[0].unk_0D04[i] = 0 ;
		backup[0].unk_0D58[i] = 0 ;
	}
	backup[0].len_sec_story = 0 ;
	backup[0].len_sec_tag = 0 ;
	backup[0].len_sec_time = 0 ;
	backup[0].len_sec_surv = 0 ;
	backup[0].len_sec_vs = 0 ;
	backup[0].len_sec_vs_tag = 0 ;
	backup[0].unk_0DC4 = 0 ;
	backup[0].unk_0DC8 = 0 ;
	for( i = 0 ; i < REC_STG_MAX ; i ++ ) {
		backup[0].rec_story[i].num = 0 ;
		backup[0].rec_story[i].win = 0 ;
		backup[0].rec_story[i].cont = 0 ;
		backup[0].rec_story[i].time = 0 ;
		backup[0].rec_tag[i].num = 0 ;
		backup[0].rec_tag[i].win = 0 ;
		backup[0].rec_tag[i].cont = 0 ;
		backup[0].rec_tag[i].time = 0 ;
		backup[0].rec_time[i].num = 0 ;
		backup[0].rec_time[i].win = 0 ;
		backup[0].rec_time[i].cont = 0 ;
		backup[0].rec_time[i].time = 0 ;
	}
}
