/* The characters' tables that the bodies and motions go by: their skeletons, the sounds and voices a motion's script
   asks for, how far they are turned in a stance, and the time one of the first moves is mixed into another. */
#include "types.h"
#include "model.h"
#include "chrtbl.h"

#define SE_NONE		0xFFFE

/* the skeletons: each bone's place from the one it hangs from */
static VECTOR skel_zack[BONE_POS_MAX] = {
	{ 0.0F, 0.2F, -0.01F },					/* chest */
	{ 0.0F, 0.308F, -0.025F },				/* head */
	{ 0.0F, 0.0F, 0.0F },					/* waist */
	{ 0.0F, -0.437F, 0.0F },				/* foot */
	{ 0.2743F, 0.0F, 0.0F },				/* forearm */
	{ 0.2743F, 0.0F, 0.0F },				/* hand */
	{ 0.0761F, -0.0168F, -0.0257F },		/* thigh */
	{ 0.0F, -0.437F, 0.0F },				/* shin */
	{ 0.154F, 0.28F, 0.0F },				/* arm */
	{ 0.0F, -0.437F, 0.0F },				/* foot2 */
	{ -0.2743F, 0.0F, 0.0F },				/* forearm2 */
	{ -0.2743F, 0.0F, 0.0F },				/* hand2 */
	{ -0.0761F, -0.0168F, -0.0257F },		/* thigh2 */
	{ 0.0F, -0.437F, 0.0F },				/* shin2 */
	{ -0.154F, 0.28F, 0.0F },				/* arm2 */
	{ 0.0286F, 0.168F, 0.1003F },			/* the eyes */
	{ -0.0286F, 0.168F, 0.1003F },
} ;

static VECTOR skel_tina[BONE_POS_MAX] = {
	{ 0.0F, 0.2F, -0.0105F },				/* chest */
	{ 0.0F, 0.283F, -0.0295F },				/* head */
	{ 0.0F, 0.0F, 0.0F },					/* waist */
	{ 0.0F, -0.443F, 0.0F },				/* foot */
	{ 0.2707F, 0.0F, 0.0F },				/* forearm */
	{ 0.2261F, 0.0F, 0.0F },				/* hand */
	{ 0.0732F, -0.0155F, -0.0247F },		/* thigh */
	{ 0.0F, -0.386F, 0.0F },				/* shin */
	{ 0.13F, 0.225F, -0.0288F },			/* arm */
	{ 0.0F, -0.443F, 0.0F },				/* foot2 */
	{ -0.2707F, 0.0F, 0.0F },				/* forearm2 */
	{ -0.2261F, 0.0F, 0.0F },				/* hand2 */
	{ -0.0732F, -0.0155F, -0.0247F },		/* thigh2 */
	{ 0.0F, -0.386F, 0.0F },				/* shin2 */
	{ -0.13F, 0.225F, -0.0288F },			/* arm2 */
	{ 0.0297F, 0.1134F, 0.0683F },			/* the eyes */
	{ -0.0297F, 0.1134F, 0.0683F },
} ;

static VECTOR skel_jannlee[BONE_POS_MAX] = {
	{ 0.0F, 0.25F, 0.0F },					/* chest */
	{ 0.0F, 0.2921F, -0.024F },				/* head */
	{ 0.0F, 0.0F, 0.0F },					/* waist */
	{ 0.0F, -0.462F, 0.0F },				/* foot */
	{ 0.288F, 0.0F, 0.0F },					/* forearm */
	{ 0.2606F, 0.0F, 0.0F },				/* hand */
	{ 0.0761F, -0.0168F, -0.0257F },		/* thigh */
	{ 0.0F, -0.412F, 0.0F },				/* shin */
	{ 0.154F, 0.2208F, -0.03F },			/* arm */
	{ 0.0F, -0.462F, 0.0F },				/* foot2 */
	{ -0.288F, 0.0F, 0.0F },				/* forearm2 */
	{ -0.2606F, 0.0F, 0.0F },				/* hand2 */
	{ -0.0761F, -0.0168F, -0.0257F },		/* thigh2 */
	{ 0.0F, -0.412F, 0.0F },				/* shin2 */
	{ -0.154F, 0.2208F, -0.03F },			/* arm2 */
	{ 0.031F, 0.1167F, 0.069F },			/* the eyes */
	{ -0.031F, 0.1167F, 0.069F },
} ;

static VECTOR skel_ein[BONE_POS_MAX] = {
	{ 0.0F, 0.25F, 0.0F },					/* chest */
	{ 0.0F, 0.3F, -0.024F },				/* head */
	{ 0.0F, 0.0F, 0.0F },					/* waist */
	{ 0.0F, -0.447F, 0.0F },				/* foot */
	{ 0.315F, 0.0F, 0.0F },					/* forearm */
	{ 0.2745F, 0.0F, 0.0F },				/* hand */
	{ 0.0768F, -0.0168F, -0.0257F },		/* thigh */
	{ 0.0F, -0.427F, 0.0F },				/* shin */
	{ 0.154F, 0.2331F, -0.0217F },			/* arm */
	{ 0.0F, -0.447F, 0.0F },				/* foot2 */
	{ -0.315F, 0.0F, 0.0F },				/* forearm2 */
	{ -0.2745F, 0.0F, 0.0F },				/* hand2 */
	{ -0.0768F, -0.0168F, -0.0257F },		/* thigh2 */
	{ 0.0F, -0.427F, 0.0F },				/* shin2 */
	{ -0.154F, 0.2331F, -0.0217F },			/* arm2 */
	{ 0.0329F, 0.1399F, 0.0773F },			/* the eyes */
	{ -0.0329F, 0.1399F, 0.0773F },
} ;

static VECTOR skel_hayabusa[BONE_POS_MAX] = {
	{ 0.0F, 0.2074F, 0.02F },				/* chest */
	{ 0.0F, 0.3026F, -0.025F },				/* head */
	{ 0.0F, 0.0F, 0.0F },					/* waist */
	{ 0.0F, -0.437F, 0.0F },				/* foot */
	{ 0.3F, 0.0F, 0.0F },					/* forearm */
	{ 0.2486F, 0.0F, 0.0F },				/* hand */
	{ 0.0761F, -0.0168F, -0.0257F },		/* thigh */
	{ 0.0F, -0.437F, 0.0F },				/* shin */
	{ 0.154F, 0.26F, 0.0F },				/* arm */
	{ 0.0F, -0.437F, 0.0F },				/* foot2 */
	{ -0.3F, 0.0F, 0.0F },					/* forearm2 */
	{ -0.2486F, 0.0F, 0.0F },				/* hand2 */
	{ -0.0761F, -0.0168F, -0.0257F },		/* thigh2 */
	{ 0.0F, -0.437F, 0.0F },				/* shin2 */
	{ -0.154F, 0.26F, 0.0F },				/* arm2 */
	{ 0.03F, 0.1477F, 0.08F },				/* the eyes */
	{ -0.03F, 0.1477F, 0.08F },
} ;

static VECTOR skel_kasumi[BONE_POS_MAX] = {
	{ 0.0F, 0.18F, 0.0049F },				/* chest */
	{ 0.0F, 0.2513F, -0.03F },				/* head */
	{ 0.0F, 0.0F, 0.0F },					/* waist */
	{ 0.0F, -0.415F, 0.0F },				/* foot */
	{ 0.2306F, 0.0F, 0.0F },				/* forearm */
	{ 0.2306F, 0.0F, 0.0F },				/* hand */
	{ 0.0732F, -0.0155F, -0.0247F },		/* thigh */
	{ 0.0F, -0.415F, 0.0F },				/* shin */
	{ 0.1115F, 0.24F, -0.0228F },			/* arm */
	{ 0.0F, -0.415F, 0.0F },				/* foot2 */
	{ -0.2306F, 0.0F, 0.0F },				/* forearm2 */
	{ -0.2306F, 0.0F, 0.0F },				/* hand2 */
	{ -0.0732F, -0.0155F, -0.0247F },		/* thigh2 */
	{ 0.0F, -0.415F, 0.0F },				/* shin2 */
	{ -0.1115F, 0.24F, -0.0228F },			/* arm2 */
	{ 0.03F, 0.149F, 0.0683F },				/* the eyes */
	{ -0.03F, 0.149F, 0.0683F },
} ;

static VECTOR skel_genfu[BONE_POS_MAX] = {
	{ 0.0F, 0.1918F, -0.01F },				/* chest */
	{ 0.0F, 0.275F, -0.0341F },				/* head */
	{ 0.0F, 0.0F, 0.0F },					/* waist */
	{ 0.0F, -0.415F, 0.0F },				/* foot */
	{ 0.2156F, 0.0F, 0.0F },				/* forearm */
	{ 0.2156F, 0.0F, 0.0F },				/* hand */
	{ 0.0712F, -0.0098F, -0.024F },			/* thigh */
	{ 0.0F, -0.415F, 0.0F },				/* shin */
	{ 0.175F, 0.2084F, -0.01F },			/* arm */
	{ 0.0F, -0.415F, 0.0F },				/* foot2 */
	{ -0.2156F, 0.0F, 0.0F },				/* forearm2 */
	{ -0.2156F, 0.0F, 0.0F },				/* hand2 */
	{ -0.0712F, -0.0098F, -0.024F },		/* thigh2 */
	{ 0.0F, -0.415F, 0.0F },				/* shin2 */
	{ -0.175F, 0.2084F, -0.01F },			/* arm2 */
	{ 0.0321F, 0.1367F, 0.0888F },			/* the eyes */
	{ -0.0321F, 0.1367F, 0.0888F },
} ;

static VECTOR skel_helena[BONE_POS_MAX] = {
	{ 0.0F, 0.2F, -0.0105F },				/* chest */
	{ 0.0F, 0.283F, -0.0295F },				/* head */
	{ 0.0F, 0.0F, 0.0F },					/* waist */
	{ 0.0F, -0.443F, 0.0F },				/* foot */
	{ 0.2707F, 0.0F, 0.0F },				/* forearm */
	{ 0.2261F, 0.0F, 0.0F },				/* hand */
	{ 0.0732F, -0.0155F, -0.0247F },		/* thigh */
	{ 0.0F, -0.386F, 0.0F },				/* shin */
	{ 0.13F, 0.225F, -0.0288F },			/* arm */
	{ 0.0F, -0.443F, 0.0F },				/* foot2 */
	{ -0.2707F, 0.0F, 0.0F },				/* forearm2 */
	{ -0.2261F, 0.0F, 0.0F },				/* hand2 */
	{ -0.0732F, -0.0155F, -0.0247F },		/* thigh2 */
	{ 0.0F, -0.386F, 0.0F },				/* shin2 */
	{ -0.13F, 0.225F, -0.0288F },			/* arm2 */
	{ 0.029F, 0.1124F, 0.0684F },			/* the eyes */
	{ -0.029F, 0.1124F, 0.0684F },
} ;

static VECTOR skel_leon[BONE_POS_MAX] = {
	{ 0.0F, 0.2338F, -0.006F },				/* chest */
	{ 0.0F, 0.269F, -0.0339F },				/* head */
	{ 0.0F, 0.0F, 0.0F },					/* waist */
	{ 0.0F, -0.455F, 0.0F },				/* foot */
	{ 0.2743F, 0.0F, 0.0F },				/* forearm */
	{ 0.2743F, 0.0F, 0.0F },				/* hand */
	{ 0.0802F, -0.0173F, -0.0271F },		/* thigh */
	{ 0.0F, -0.455F, 0.0F },				/* shin */
	{ 0.2132F, 0.25F, -0.0185F },			/* arm */
	{ 0.0F, -0.455F, 0.0F },				/* foot2 */
	{ -0.2743F, 0.0F, 0.0F },				/* forearm2 */
	{ -0.2743F, 0.0F, 0.0F },				/* hand2 */
	{ -0.0802F, -0.0173F, -0.0271F },		/* thigh2 */
	{ 0.0F, -0.455F, 0.0F },				/* shin2 */
	{ -0.2132F, 0.25F, -0.0185F },			/* arm2 */
	{ 0.0317F, 0.1734F, 0.0926F },			/* the eyes */
	{ -0.0317F, 0.1734F, 0.0926F },
} ;

static VECTOR skel_bass[BONE_POS_MAX] = {
	{ 0.0F, 0.2338F, -0.006F },				/* chest */
	{ 0.0F, 0.269F, -0.0339F },				/* head */
	{ 0.0F, 0.0F, 0.0F },					/* waist */
	{ 0.0F, -0.455F, 0.0F },				/* foot */
	{ 0.2743F, 0.0F, 0.0F },				/* forearm */
	{ 0.2743F, 0.0F, 0.0F },				/* hand */
	{ 0.0802F, -0.0173F, -0.0271F },		/* thigh */
	{ 0.0F, -0.455F, 0.0F },				/* shin */
	{ 0.2132F, 0.25F, -0.0185F },			/* arm */
	{ 0.0F, -0.455F, 0.0F },				/* foot2 */
	{ -0.2743F, 0.0F, 0.0F },				/* forearm2 */
	{ -0.2743F, 0.0F, 0.0F },				/* hand2 */
	{ -0.0802F, -0.0173F, -0.0271F },		/* thigh2 */
	{ 0.0F, -0.455F, 0.0F },				/* shin2 */
	{ -0.2132F, 0.25F, -0.0185F },			/* arm2 */
	{ 0.032F, 0.1982F, 0.11F },				/* the eyes */
	{ -0.032F, 0.1982F, 0.11F },
} ;

static VECTOR skel_leifang[BONE_POS_MAX] = {
	{ 0.0F, 0.1959F, -0.01F },				/* chest */
	{ 0.0F, 0.2825F, -0.01F },				/* head */
	{ 0.0F, 0.0F, 0.0F },					/* waist */
	{ 0.0F, -0.415F, 0.0F },				/* foot */
	{ 0.2156F, 0.0F, 0.0F },				/* forearm */
	{ 0.2156F, 0.0F, 0.0F },				/* hand */
	{ 0.0712F, -0.0098F, -0.024F },			/* thigh */
	{ 0.0F, -0.415F, 0.0F },				/* shin */
	{ 0.1172F, 0.225F, -0.0249F },			/* arm */
	{ 0.0F, -0.415F, 0.0F },				/* foot2 */
	{ -0.2156F, 0.0F, 0.0F },				/* forearm2 */
	{ -0.2156F, 0.0F, 0.0F },				/* hand2 */
	{ -0.0712F, -0.0098F, -0.024F },		/* thigh2 */
	{ 0.0F, -0.415F, 0.0F },				/* shin2 */
	{ -0.1172F, 0.225F, -0.0249F },			/* arm2 */
	{ 0.0335F, 0.1216F, 0.0552F },			/* the eyes */
	{ -0.0335F, 0.1216F, 0.0552F },
} ;

static VECTOR skel_ayane[BONE_POS_MAX] = {
	{ 0.0F, 0.18F, 0.0049F },				/* chest */
	{ 0.0F, 0.2513F, -0.03F },				/* head */
	{ 0.0F, 0.0F, 0.0F },					/* waist */
	{ 0.0F, -0.43F, 0.0F },					/* foot */
	{ 0.2306F, 0.0F, 0.0F },				/* forearm */
	{ 0.2306F, 0.0F, 0.0F },				/* hand */
	{ 0.0732F, -0.0155F, -0.0247F },		/* thigh */
	{ 0.0F, -0.4F, 0.0F },					/* shin */
	{ 0.1115F, 0.24F, -0.0228F },			/* arm */
	{ 0.0F, -0.43F, 0.0F },					/* foot2 */
	{ -0.2306F, 0.0F, 0.0F },				/* forearm2 */
	{ -0.2306F, 0.0F, 0.0F },				/* hand2 */
	{ -0.0732F, -0.0155F, -0.0247F },		/* thigh2 */
	{ 0.0F, -0.4F, 0.0F },					/* shin2 */
	{ -0.1115F, 0.24F, -0.0228F },			/* arm2 */
	{ 0.0308F, 0.1479F, 0.0719F },			/* the eyes */
	{ -0.0308F, 0.1479F, 0.0719F },
} ;

static VECTOR skel_bankotsubou[BONE_POS_MAX] = {
	{ 0.0F, 0.2051F, -0.0061F },			/* chest */
	{ 0.0F, 0.2977F, -0.0337F },			/* head */
	{ 0.0F, 0.0F, 0.0F },					/* waist */
	{ 0.0F, -0.4334F, 0.0F },				/* foot */
	{ 0.2543F, 0.0F, 0.0F },				/* forearm */
	{ 0.2743F, 0.0F, 0.0F },				/* hand */
	{ 0.0899F, -0.0169F, -0.0271F },		/* thigh */
	{ 0.0F, -0.4338F, -0.0F },				/* shin */
	{ 0.2832F, 0.2787F, -0.0599F },			/* arm */
	{ 0.0F, -0.4334F, 0.0F },				/* foot2 */
	{ -0.2543F, 0.0F, 0.0F },				/* forearm2 */
	{ -0.2743F, 0.0F, 0.0F },				/* hand2 */
	{ -0.0899F, -0.0169F, -0.0271F },		/* thigh2 */
	{ 0.0F, -0.4338F, -0.0F },				/* shin2 */
	{ -0.2832F, 0.2787F, -0.0599F },		/* arm2 */
	{ 0.036F, 0.1885F, 0.0992F },			/* the eyes */
	{ -0.036F, 0.1885F, 0.0992F },
} ;

/* two limbs of three joints, one on each side; nothing reads them */
static VECTOR limb_unused[2][3] = {
	{ { 0.125F, 0.3F, -0.2F }, { 0.0F, 0.0F, -0.45F }, { 0.0F, 0.0F, -0.575F } },
	{ { -0.125F, 0.3F, -0.2F }, { 0.0F, 0.0F, -0.45F }, { 0.0F, 0.0F, -0.575F } },
} ;

static VECTOR skel_cotina[BONE_POS_MAX] = {
	{ 0.0F, 0.18F, 0.0049F },				/* chest */
	{ 0.0F, 0.2513F, -0.03F },				/* head */
	{ 0.0F, 0.0F, 0.0F },					/* waist */
	{ 0.0F, -0.415F, 0.0F },				/* foot */
	{ 0.2306F, 0.0F, 0.0F },				/* forearm */
	{ 0.2306F, 0.0F, 0.0F },				/* hand */
	{ 0.0732F, -0.0155F, -0.0247F },		/* thigh */
	{ 0.0F, -0.415F, 0.0F },				/* shin */
	{ 0.1115F, 0.24F, -0.0228F },			/* arm */
	{ 0.0F, -0.415F, 0.0F },				/* foot2 */
	{ -0.2306F, 0.0F, 0.0F },				/* forearm2 */
	{ -0.2306F, 0.0F, 0.0F },				/* hand2 */
	{ -0.0732F, -0.0155F, -0.0247F },		/* thigh2 */
	{ 0.0F, -0.415F, 0.0F },				/* shin2 */
	{ -0.1115F, 0.24F, -0.0228F },			/* arm2 */
	{ 0.0358F, 0.16F, 0.068F },				/* the eyes */
	{ -0.0358F, 0.16F, 0.068F },
} ;

/* a skeleton that is no character's */
VECTOR skeleton_std[BONE_MAX] = {
	{ 0.0F, 0.2058F, 0.0F },				/* chest */
	{ 0.0F, 0.2921F, -0.024F },				/* head */
	{ 0.0F, 0.0F, 0.0F },					/* waist */
	{ 0.0F, -0.437F, 0.0F },				/* foot */
	{ 0.2743F, 0.0F, 0.0F },				/* forearm */
	{ 0.2743F, 0.0F, 0.0F },				/* hand */
	{ 0.0761F, -0.0168F, -0.0257F },		/* thigh */
	{ 0.0F, -0.437F, 0.0F },				/* shin */
	{ 0.154F, 0.265F, 0.0F },				/* arm */
	{ 0.0F, -0.437F, 0.0F },				/* foot2 */
	{ -0.2743F, 0.0F, 0.0F },				/* forearm2 */
	{ -0.2743F, 0.0F, 0.0F },				/* hand2 */
	{ -0.0761F, -0.0168F, -0.0257F },		/* thigh2 */
	{ 0.0F, -0.437F, 0.0F },				/* shin2 */
	{ -0.154F, 0.265F, 0.0F },				/* arm2 */
} ;

VECTOR *skeleton_tbl[] = {
	skel_zack,			/* ZACK */
	skel_tina,			/* TINA */
	skel_jannlee,		/* JANNLEE */
	skel_ein,			/* EIN */
	skel_hayabusa,		/* HAYABUSA */
	skel_kasumi,		/* KASUMI */
	skel_genfu,			/* GENFU */
	skel_helena,		/* HELENA */
	skel_leon,			/* LEON */
	skel_bass,			/* BASS */
	skel_helena,		/* MAM */
	skel_bass,			/* RAIDOU */
	skel_leifang,		/* LEIFANG */
	skel_ayane,			/* AYANE */
	skel_bass,			/* WAKABASS */
	skel_kasumi,		/* INDIA */
	skel_helena,		/* ROLAND */
	skel_bankotsubou,	/* BANKOTSUBOU */
	skel_cotina,		/* COTINA */
} ;

/* the sounds by strength, from 1 to 5; only the first five of a list are asked for */
static CHR_SE se1_all[] = {
	{ 18 }, { 15 }, { 16 }, { 17 }, { 19 },
	{ 67 }, { 67 }, { 70 }, { 70 }, { 70 },
	{ 71 }, { 71 }, { 77 }, { 77 }, { 77 },
	{ 76 }, { 76 }, { 76 }, { 76 }, { 76 },
} ;

CHR_SE *chr_se1[] = {
	se1_all,		/* ZACK */
	se1_all,		/* TINA */
	se1_all,		/* JANNLEE */
	se1_all,		/* EIN */
	se1_all,		/* HAYABUSA */
	se1_all,		/* KASUMI */
	se1_all,		/* GENFU */
	se1_all,		/* HELENA */
	se1_all,		/* LEON */
	se1_all,		/* BASS */
	se1_all,		/* MAM */
	se1_all,		/* RAIDOU */
	se1_all,		/* LEIFANG */
	se1_all,		/* AYANE */
	se1_all,		/* WAKABASS */
	se1_all,		/* INDIA */
	se1_all,		/* ROLAND */
	se1_all,		/* BANKOTSUBOU */
	se1_all,		/* COTINA */
} ;

/* the lists of chr_se2, as those of chr_se1 */
static CHR_SE se2_all[] = {
	{ 52 }, { 34 }, { 18 }, { 15 }, { SE_NONE },
	{ 68 }, { 69 }, { 18 }, { 15 }, { SE_NONE },
	{ 64 }, { 65 }, { 18 }, { 15 }, { SE_NONE },
	{ 72 }, { 73 }, { 18 }, { 15 }, { SE_NONE },
	{ 74 }, { 75 }, { 18 }, { 15 }, { SE_NONE },
} ;
static CHR_SE se2_big[] = {
	{ 52 }, { 34 }, { 18 }, { 15 }, { SE_NONE },
	{ 68 }, { 69 }, { 18 }, { 15 }, { SE_NONE },
	{ 64 }, { 65 }, { 18 }, { 15 }, { SE_NONE },
	{ 72 }, { 73 }, { 18 }, { 15 }, { SE_NONE },
	{ 74 }, { 75 }, { 18 }, { 15 }, { SE_NONE },
} ;
static CHR_SE se2_tengu[] = {
	{ 54 }, { 53 }, { 18 }, { 15 }, { SE_NONE },
	{ 68 }, { 69 }, { 18 }, { 15 }, { SE_NONE },
	{ 64 }, { 65 }, { 18 }, { 15 }, { SE_NONE },
	{ 72 }, { 73 }, { 18 }, { 15 }, { SE_NONE },
	{ 74 }, { 75 }, { 18 }, { 15 }, { SE_NONE },
} ;

CHR_SE *chr_se2[] = {
	se2_all,		/* ZACK */
	se2_all,		/* TINA */
	se2_all,		/* JANNLEE */
	se2_all,		/* EIN */
	se2_all,		/* HAYABUSA */
	se2_all,		/* KASUMI */
	se2_all,		/* GENFU */
	se2_all,		/* HELENA */
	se2_all,		/* LEON */
	se2_big,		/* BASS */
	se2_all,		/* MAM */
	se2_all,		/* RAIDOU */
	se2_all,		/* LEIFANG */
	se2_all,		/* AYANE */
	se2_big,		/* WAKABASS */
	se2_all,		/* INDIA */
	se2_all,		/* ROLAND */
	se2_tengu,		/* BANKOTSUBOU */
	se2_all,		/* COTINA */
} ;

/* how far the body is turned in each stance (SA_, the eighth not used), by character */
Sint16 chr_stance_ang[][SA_MAX] = {
	{ 0x0B60, 0x1489, 0x465F, 0x3800, 0x4641, 0x37B7, 0, 0, 0, 0, 0x0B60, 0x1489 },						/* ZACK */
	{ 0x1777, 0x11FD, 0x4300, 0x3900, 0x4300, 0x3900, 0, 0, 0x1C71, 0x5999, 0x1777, 0x11FD },			/* TINA */
	{ 0xFC4E, 0xFC72, 0x4666, 0x3809, 0x4641, 0x37C0, 0, 0, 0, 0, 0xFC4E, 0xFC72 },						/* JANNLEE */
	{ 0x133A, 0x178B, 0x4666, 0x3907, 0x4641, 0x37C0, 0, 0, 0, 0, 0x133A, 0x178B },						/* EIN */
	{ 0x1000, 0x152F, 0x4666, 0x3907, 0x4638, 0x37B9, 0, 0, 0, 0, 0x1000, 0x152F },						/* HAYABUSA */
	{ 0x0F80, 0x140B, 0x41FF, 0x3980, 0x41FF, 0x3980, 0, 0, 0x1C7E, 0x5999, 0x0F80, 0x140B },			/* KASUMI */
	{ 0x05F9, 0x0809, 0x4300, 0x39FF, 0x42A5, 0x39BF, 0, 0, 0, 0, 0x05F9, 0x0809 },						/* GENFU */
	{ 0x0E57, 0x0EE9, 0x4300, 0x39FF, 0x4300, 0x39FF, 0x0416, 0, 0x1C4D, 0x59BE, 0x0E57, 0x0EE9 },		/* HELENA */
	{ 0x0D03, 0x10F3, 0x465F, 0x3800, 0x460B, 0x3800, 0, 0, 0, 0, 0x0D03, 0x10F3 },						/* LEON */
	{ 0x13A4, 0x17A1, 0x465F, 0x3800, 0x4604, 0x3800, 0, 0, 0, 0, 0x13A4, 0x17A1 },						/* BASS */
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },																/* MAM */
	{ 0x1000, 0x10FE, 0x465F, 0x3780, 0x465F, 0x3800, 0, 0, 0, 0, 0x1000, 0x10FE },						/* RAIDOU */
	{ 0xFD04, 0x06C3, 0x4300, 0x39FF, 0x4300, 0x39FF, 0, 0, 0x1C71, 0x5999, 0xFD04, 0x06C3 },			/* LEIFANG */
	{ 0x0F80, 0x140B, 0x41FF, 0x3980, 0x41FF, 0x3980, 0, 0, 0x1C71, 0x5999, 0x0F80, 0x140B },			/* AYANE */
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },																/* WAKABASS */
	{ 0x1596, 0x178B, 0x4300, 0x39FF, 0x4300, 0x39FF, 0x1E8E, 0, 0x1C71, 0x5999, 0x1596, 0x178B },		/* INDIA */
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },																/* ROLAND */
	{ 0x15F9, 0x1869, 0x465F, 0x3800, 0x459E, 0x389A, 0, 0, 0, 0, 0x15F9, 0x1869 },						/* BANKOTSUBOU */
} ;

/* how far the body is turned in the poses all share */
Uint16 pose_stance_ang[SA_MAX] = { 0x0C16, 0x0C16, 0x4666, 0x3A4F, 0x4666, 0x3809, 0, 0, 0, 0, 0x0C16, 0x0C16 } ;

/* how far an attack made while getting up is turned, by the way of getting up: from MOVE_GETUP_TOP */
Uint16 joint_turn_tbl[] = {
	0x8000, 0, 0x4000, 0x4000, 0, 0x8000, 0x4000, 0x4000,
	0x8000, 0, 0xC000, 0xC000, 0, 0x8000, 0x4000, 0x4000,
	0x8000, 0, 0xC000, 0x4000, 0, 0x8000, 0xC000, 0x4000,
	0x8000, 0, 0x4000, 0xC000, 0, 0x8000, 0x4000, 0xC000,
	0x8000, 0, 0xC000, 0x4000, 0, 0x8000, 0xC000, 0x4000,
} ;

/* the characters that take MC_POSE */
Sint8 pose_chr[] = {
	0,	/* ZACK */
	1,	/* TINA */
	0,	/* JANNLEE */
	0,	/* EIN */
	0,	/* HAYABUSA */
	1,	/* KASUMI */
	0,	/* GENFU */
	1,	/* HELENA */
	0,	/* LEON */
	0,	/* BASS */
	1,	/* MAM */
	0,	/* RAIDOU */
	1,	/* LEIFANG */
	1,	/* AYANE */
	0,	/* WAKABASS */
	1,	/* INDIA */
	1,	/* ROLAND */
	0,	/* BANKOTSUBOU */
	0,	/* COTINA */
	0,	/* BERSERK */
} ;

/* a bone's other side; nothing reads the first */
Uint8 bone_swap0[] = {
	BONE_CHEST, BONE_HEAD, BONE_WAIST, BONE_FOOT2, BONE_FOREARM2,
	BONE_HAND2, BONE_THIGH2, BONE_SHIN2, BONE_ARM2, BONE_FOOT,
	BONE_FOREARM, BONE_HAND, BONE_THIGH, BONE_SHIN, BONE_ARM,
} ;

Uint8 bone_swap[] = {
	BONE_CHEST, BONE_HEAD, BONE_WAIST, BONE_FOOT2, BONE_FOREARM2,
	BONE_HAND2, BONE_THIGH2, BONE_SHIN2, BONE_ARM2, BONE_FOOT,
	BONE_FOREARM, BONE_HAND, BONE_THIGH, BONE_SHIN, BONE_ARM,
	BONE_EYE,
} ;

/* the voices of MC_CHR_SE, by character: the high byte is the bank of the one whose voice it is */
Uint32 chr_se[][3] = {
	{ 0x1100, 0x1100, 0x1100 },		/* ZACK */
	{ 0x1500, 0x1500, 0x1500 },		/* TINA */
	{ 0x1401, 0x1401, 0x1401 },		/* JANNLEE */
	{ 0x1B01, 0x1B01, 0x1B01 },		/* EIN */
	{ 0x1300, 0x1300, 0x1300 },		/* HAYABUSA */
	{ 0x1000, 0x1000, 0x1000 },		/* KASUMI */
	{ 0x1709, 0x1709, 0x1709 },		/* GENFU */
	{ 0x1C04, 0x1C04, 0x1C04 },		/* HELENA */
	{ 0x1601, 0x1601, 0x1601 },		/* LEON */
	{ 0x1900, 0x1900, 0x1900 },		/* BASS */
	{ 0x1000, 0x1000, 0x1000 },		/* MAM */
	{ 0x1806, 0x1806, 0x1806 },		/* RAIDOU */
	{ 0x1200, 0x1200, 0x1200 },		/* LEIFANG */
	{ 0x1A02, 0x1A02, 0x1A02 },		/* AYANE */
	{ 0x1000, 0x1000, 0x1000 },		/* WAKABASS */
	{ 0x1000, 0x1000, 0x1000 },		/* INDIA */
	{ 0x1000, 0x1000, 0x1000 },		/* ROLAND */
	{ 0x1D00, 0x1D00, 0x1D00 },		/* BANKOTSUBOU */
} ;

/* the voices of MC_CHR_VOICE, by character */
Uint32 chr_voice[][3] = {
	{ 0x1110, 0x1124, 0x1124 },		/* ZACK */
	{ 0x1513, 0x1513, 0x1513 },		/* TINA */
	{ 0x140A, 0x140A, 0x140A },		/* JANNLEE */
	{ 0x1B1C, 0x1B0F, 0x1B1C },		/* EIN */
	{ 0x1328, 0x1325, 0x1327 },		/* HAYABUSA */
	{ 0x1001, 0x100C, 0x100C },		/* KASUMI */
	{ 0x1712, 0x1722, 0x1721 },		/* GENFU */
	{ 0x1C1F, 0x1C1F, 0x1C1F },		/* HELENA */
	{ 0x1617, 0x1616, 0x1616 },		/* LEON */
	{ 0x190F, 0x192A, 0x1929 },		/* BASS */
	{ 0x1001, 0x1001, 0x1001 },		/* MAM */
	{ 0x1806, 0x1806, 0x1806 },		/* RAIDOU */
	{ 0x1207, 0x121E, 0x121E },		/* LEIFANG */
	{ 0x1A09, 0x1A1C, 0x1A1C },		/* AYANE */
	{ 0x1001, 0x1001, 0x1001 },		/* WAKABASS */
	{ 0x1001, 0x1001, 0x1001 },		/* INDIA */
	{ 0x1001, 0x1001, 0x1001 },		/* ROLAND */
	{ 0x1D17, 0x1D13, 0x1D13 },		/* BANKOTSUBOU */
} ;

/* the faces of MC_FACE_SET */
Sint16 face_tbl[] = { 0x2F03, 0x2F00, 0x2F01, 0x2F02, 0x2F04, 0x2F05, 0x2F06, 0x2F07 } ;

/* the frames one of the first moves, by the row, is mixed into another, by the column, in the same order; below 0
   the same, but with mix_on left at 0 */
Sint8 mix_time_tbl[][20] = {
	{ 0, 5, 5, 0, 3, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0, 0, 5, 5, 0, 0 },		/* MOVE_STAND */
	{ -5, 0, 5, 0, 3, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0, 0, 5, 5, 0, 0 },	/* MOVE_FRONT */
	{ 7, 3, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0, 0, 5, 5, 0, 0 },		/* MOVE_BACK */
	{ 0, 0, 5, 8, 3, 3, 0, 0, 0, 0, 0, 0, 5, 0, 0, 0, 5, 5, 0, 0 },		/* MOVE_DASH_FRONT */
	{ 0, 3, 5, 3, 3, 0, 0, 0, 0, 0, 0, 3, 5, 0, 0, 0, 5, 5, 0, 0 },		/* MOVE_DASH_BACK */
	{ 0, 3, 5, 3, 3, 0, 3, 0, 0, 0, 3, 3, 5, 0, 0, 0, 3, 3, 0, 0 },		/* MOVE_RUN */
	{ 0, 3, 5, 3, 3, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0, 0, 3, 3, 0, 0 },		/* MOVE_RUN_END */
	{ 0, 3, 5, 0, 3, 0, 0, 0, 0, 0, 0, 3, 5, 0, 0, 0, 3, 3, 0, 0 },		/* MOVE_CROUCH_IN */
	{ 0, 3, 5, 0, 3, 0, 0, 0, 0, 0, 0, 3, 5, 0, 0, 0, 3, 3, 0, 0 },		/* MOVE_CROUCH_FRONT_IN */
	{ 0, 3, 5, 0, 3, 0, 0, 0, 0, 0, 0, 3, 5, 0, 0, 0, 3, 3, 0, 0 },		/* MOVE_CROUCH_BACK_IN */
	{ 0, 3, 5, 0, 3, 0, 0, 0, 0, 0, 0, 3, 5, 0, 0, 0, 3, 3, 0, 0 },		/* MOVE_CROUCH */
	{ 0, 3, 5, 0, 0, 0, 0, 0, 0, 0, 3, 0, 5, 0, 0, 0, 3, 3, 0, 0 },		/* MOVE_CROUCH_FRONT */
	{ 0, 3, 5, 0, 3, 0, 0, 0, 0, 0, 3, 3, 0, 0, 0, 0, 3, 3, 0, 0 },		/* MOVE_CROUCH_BACK */
	{ 0, 3, 5, 0, 3, 0, 0, 0, 0, 0, 0, 3, 5, 0, 0, 0, 3, 3, 0, 0 },		/* MOVE_RISE */
	{ 0, 3, 5, 0, 3, 0, 0, 0, 0, 0, 0, 3, 5, 0, 0, 0, 3, 3, 0, 0 },		/* MOVE_RISE_FRONT */
	{ 0, 3, 5, 0, 3, 0, 0, 0, 0, 0, 0, 3, 5, 0, 0, 0, 3, 3, 0, 0 },		/* MOVE_RISE_BACK */
	{ 0, 3, 5, 3, 3, 0, 0, 0, 0, 0, 0, 3, 5, 0, 0, 0, 3, 3, 0, 0 },		/* MOVE_CROUCH_DASH_FRONT */
	{ 0, 3, 5, 3, 3, 0, 0, 0, 0, 0, 0, 3, 5, 0, 0, 0, 3, 3, 0, 0 },		/* MOVE_CROUCH_DASH_BACK */
	{ 0, 0, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0, 0 },		/* MOVE_TURNED_BACK */
	{ 0, 0, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0, 0 },		/* MOVE_TURNED_CROUCH_BACK */
} ;
