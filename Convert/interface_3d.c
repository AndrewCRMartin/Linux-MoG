#include "includes.h"

UBYTE UNDOBUFFER[160];

UBYTE FileNameSIBuff[160];
struct StringInfo FileNameSInfo = {
	FileNameSIBuff,	/* buffer where text will be edited */
	UNDOBUFFER,	/* optional undo buffer */
	0,	/* character position in buffer */
	160,	/* maximum number of characters to allow */
	0,	/* first displayed character buffer position */
	0,0,0,0,0,	/* Intuition initialized and maintained variables */
	0,	/* Rastport of gadget */
	0,	/* initial value for integer gadgets */
	NULL	/* alternate keymap (fill in if you set the flag) */
};

SHORT BorderVectors1a[] = {
	0,11,
	145,11,
	145,0
};
SHORT BorderVectors1b[] = {
	144,0,
	0,0,
	0,10
};
SHORT BorderVectors1c[] = {
	-1,12,
	146,12,
	146,0
};
SHORT BorderVectors1d[] = {
	146,-1,
	-1,-1,
	-1,0
};
struct Border Border1d = {
	-1,-1,	/* XY origin relative to container TopLeft */
	2,0,JAM1,	/* front pen, back pen and drawmode */
	3,	/* number of XY vectors */
	BorderVectors1d,	/* pointer to XY vectors */
	NULL	/* next border in list */
};
struct Border Border1c = {
	-1,-1,	/* XY origin relative to container TopLeft */
	1,0,JAM1,	/* front pen, back pen and drawmode */
	3,	/* number of XY vectors */
	BorderVectors1c,	/* pointer to XY vectors */
	&Border1d	/* next border in list */
};
struct Border Border1b = {
	-1,-1,	/* XY origin relative to container TopLeft */
	1,0,JAM1,	/* front pen, back pen and drawmode */
	3,	/* number of XY vectors */
	BorderVectors1b,	/* pointer to XY vectors */
	&Border1c	/* next border in list */
};
struct Border Border1 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	2,0,JAM1,	/* front pen, back pen and drawmode */
	3,	/* number of XY vectors */
	BorderVectors1a,	/* pointer to XY vectors */
	&Border1b	/* next border in list */
};

struct Gadget FileName = {
	NULL,	/* next gadget */
	274,71,	/* origin XY of hit box relative to window TopLeft */
	144,10,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY,	/* activation flags */
	STRGADGET,	/* gadget type flags */
	(APTR)&Border1,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	NULL,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	(APTR)&FileNameSInfo,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

SHORT BorderVectors2a[] = {
   0,14,
	0,0,
	91,0
};
SHORT BorderVectors2b[] = {
   0,14,
   91,14,
   91,1
};
struct Border Border2b = {
	-1,-1,	/* XY origin relative to container TopLeft */
	1,0,JAM1,	/* front pen, back pen and drawmode */
	3,	/* number of XY vectors */
	BorderVectors2b,	/* pointer to XY vectors */
	NULL	/* next border in list */
};
struct Border Border2 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	2,0,JAM1,	/* front pen, back pen and drawmode */
	3,	/* number of XY vectors */
	BorderVectors2a,	/* pointer to XY vectors */
	&Border2b	/* next border in list */
};

struct Border Border2bsel = {
	-1,-1,	/* XY origin relative to container TopLeft */
	2,0,JAM1,	/* front pen, back pen and drawmode */
	3,	/* number of XY vectors */
	BorderVectors2b,	/* pointer to XY vectors */
	NULL	/* next border in list */
};
struct Border Border2sel = {
	-1,-1,	/* XY origin relative to container TopLeft */
	1,0,JAM1,	/* front pen, back pen and drawmode */
	3,	/* number of XY vectors */
	BorderVectors2a,	/* pointer to XY vectors */
	&Border2bsel	/* next border in list */
};

struct TextAttr TOPAZ80 = {
	(STRPTR)"topaz.font",
	TOPAZ_EIGHTY,0,0
};
struct IntuiText IText1 = {
	1,0,JAM1,	/* front and back text pens, drawmode and fill byte */
	1,3,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"Select File",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct Gadget Select = {
	&FileName,	/* next gadget */
	300,50,	/* origin XY of hit box relative to window TopLeft */
	90,13,	/* hit box width and height */
	GADGHIMAGE|GADGHCOMP,	/* gadget flags */
	RELVERIFY,	/* activation flags */
	BOOLGADGET,	/* gadget type flags */
	(APTR)&Border2,	/* gadget border or image to be rendered */
	(APTR)&Border2sel,	/* alternate imagery for selection */
	&IText1,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	NULL,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

SHORT BorderVectors3a[] = {
   0,14,
   0,0,
   68,0
};
SHORT BorderVectors3b[] = {
   0,14,
   68,14,
   68,1
};
struct Border Border3b = {
	-1,-1,	/* XY origin relative to container TopLeft */
	1,0,JAM1,	/* front pen, back pen and drawmode */
	3,	/* number of XY vectors */
	BorderVectors3b,	/* pointer to XY vectors */
	NULL	/* next border in list */
};
struct Border Border3 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	2,0,JAM1,	/* front pen, back pen and drawmode */
	3,	/* number of XY vectors */
	BorderVectors3a,	/* pointer to XY vectors */
	&Border3b	/* next border in list */
};

struct IntuiText IText2 = {
	1,0,JAM1,	/* front and back text pens, drawmode and fill byte */
	15,3,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"CSSR",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct Gadget CSSR = {
	&Select,	/* next gadget */
	30,70,	/* origin XY of hit box relative to window TopLeft */
	67,13,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY,	/* activation flags */
	BOOLGADGET,	/* gadget type flags */
	(APTR)&Border3,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	&IText2,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	NULL,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

SHORT BorderVectors4[] = {
	0,0,
	68,0,
	68,14,
	0,14,
	0,0
};
struct Border Border4 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	3,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	BorderVectors4,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct IntuiText IText3 = {
	1,0,JAM1,	/* front and back text pens, drawmode and fill byte */
	21,3,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"PDB",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct Gadget PDB = {
	&CSSR,	/* next gadget */
	30,50,	/* origin XY of hit box relative to window TopLeft */
	67,13,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY,	/* activation flags */
	BOOLGADGET,	/* gadget type flags */
	(APTR)&Border4,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	&IText3,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	NULL,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

SHORT BorderVectors5[] = {
	0,0,
	85,0,
	85,33,
	0,33,
	0,0
};
struct Border Border5 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	3,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	BorderVectors5,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct IntuiText IText4 = {
	1,0,JAM1,	/* front and back text pens, drawmode and fill byte */
	17,13,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"CANCEL",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct Gadget CANCEL = {
	&PDB,	/* next gadget */
	315,160,	/* origin XY of hit box relative to window TopLeft */
	84,32,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY,	/* activation flags */
	BOOLGADGET,	/* gadget type flags */
	(APTR)&Border5,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	&IText4,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	NULL,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

SHORT BorderVectors6[] = {
	0,0,
	85,0,
	85,33,
	0,33,
	0,0
};
struct Border Border6 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	3,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	BorderVectors6,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct IntuiText IText5 = {
	1,0,JAM1,	/* front and back text pens, drawmode and fill byte */
	15,13,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"CONVERT",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct Gadget CONVERT = {
	&CANCEL,	/* next gadget */
	167,160,	/* origin XY of hit box relative to window TopLeft */
	84,32,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY,	/* activation flags */
	BOOLGADGET,	/* gadget type flags */
	(APTR)&Border6,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	&IText5,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	NULL,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

SHORT BorderVectors7[] = {
	0,0,
	85,0,
	85,33,
	0,33,
	0,0
};
struct Border Border7 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	3,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	BorderVectors7,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct IntuiText IText6 = {
	1,0,JAM1,	/* front and back text pens, drawmode and fill byte */
	32,13,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"OK",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct Gadget OK = {
	&CONVERT,	/* next gadget */
	25,160,	/* origin XY of hit box relative to window TopLeft */
	84,32,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY,	/* activation flags */
	BOOLGADGET,	/* gadget type flags */
	(APTR)&Border7,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	&IText6,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	NULL,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

SHORT BorderVectors8[] = {
	0,0,
	68,0,
	68,14,
	0,14,
	0,0
};
struct Border Border8 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	3,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	BorderVectors8,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct IntuiText IText7 = {
	1,0,JAM1,	/* front and back text pens, drawmode and fill byte */
	1,3,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"N,CA,C,O",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct Gadget NCACO = {
	&OK,	/* next gadget */
	175,130,	/* origin XY of hit box relative to window TopLeft */
	67,13,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY,	/* activation flags */
	BOOLGADGET,	/* gadget type flags */
	(APTR)&Border8,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	&IText7,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	NULL,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

SHORT BorderVectors9[] = {
	0,0,
	68,0,
	68,14,
	0,14,
	0,0
};
struct Border Border9 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	3,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	BorderVectors9,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct IntuiText IText8 = {
	1,0,JAM1,	/* front and back text pens, drawmode and fill byte */
	9,3,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"N,CA,C",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct Gadget NCAC = {
	&NCACO,	/* next gadget */
	175,110,	/* origin XY of hit box relative to window TopLeft */
	67,13,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY,	/* activation flags */
	BOOLGADGET,	/* gadget type flags */
	(APTR)&Border9,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	&IText8,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	NULL,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

SHORT BorderVectors10[] = {
	0,0,
	68,0,
	68,14,
	0,14,
	0,0
};
struct Border Border10 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	3,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	BorderVectors10,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct IntuiText IText9 = {
	1,0,JAM1,	/* front and back text pens, drawmode and fill byte */
	5,3,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"C-alpha",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct Gadget CA = {
	&NCAC,	/* next gadget */
	175,90,	/* origin XY of hit box relative to window TopLeft */
	67,13,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY,	/* activation flags */
	BOOLGADGET,	/* gadget type flags */
	(APTR)&Border10,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	&IText9,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	NULL,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

SHORT BorderVectors11[] = {
	0,0,
	68,0,
	68,14,
	0,14,
	0,0
};
struct Border Border11 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	3,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	BorderVectors11,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct IntuiText IText10 = {
	1,0,JAM1,	/* front and back text pens, drawmode and fill byte */
	9,3,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"No H's",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct Gadget NoH = {
	&CA,	/* next gadget */
	175,70,	/* origin XY of hit box relative to window TopLeft */
	67,13,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY,	/* activation flags */
	BOOLGADGET,	/* gadget type flags */
	(APTR)&Border11,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	&IText10,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	NULL,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

SHORT BorderVectors12[] = {
	0,0,
	68,0,
	68,14,
	0,14,
	0,0
};
struct Border Border12 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	3,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	BorderVectors12,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct IntuiText IText11 = {
	1,0,JAM1,	/* front and back text pens, drawmode and fill byte */
	19,3,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"All",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct Gadget All = {
	&NoH,	/* next gadget */
	175,50,	/* origin XY of hit box relative to window TopLeft */
	67,13,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY,	/* activation flags */
	BOOLGADGET,	/* gadget type flags */
	(APTR)&Border12,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	&IText11,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	NULL,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

#define GadgetList1 All

struct IntuiText IText14 = {
	1,0,JAM1,	/* front and back text pens, drawmode and fill byte */
	295,35,	/* XY origin relative to container TopLeft */
	NULL,	/* font pointer or NULL for default */
	"Convert File",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct IntuiText IText13 = {
	1,0,JAM1,	/* front and back text pens, drawmode and fill byte */
	153,35,	/* XY origin relative to container TopLeft */
	NULL,	/* font pointer or NULL for default */
	"Atom Selection",	/* pointer to text */
	&IText14	/* next IntuiText structure */
};

struct IntuiText IText12 = {
	1,0,JAM1,	/* front and back text pens, drawmode and fill byte */
	28,35,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"File Type",	/* pointer to text */
	&IText13	/* next IntuiText structure */
};

#define IntuiTextList1 IText12


/* end of PowerWindows source generation */
