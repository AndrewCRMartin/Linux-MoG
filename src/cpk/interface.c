#include "includes.h"

UBYTE UNDOBUFFER[20];


struct TextAttr TOPAZ80 = {
	(STRPTR)"topaz.font",
	TOPAZ_EIGHTY,0,0
};


UBYTE SetViewSetView3_3SIBuff[20];
struct StringInfo SetViewSetView3_3SInfo = {
	SetViewSetView3_3SIBuff,	/* buffer where text will be edited */
	UNDOBUFFER,	/* optional undo buffer */
	0,	/* character position in buffer */
	20,	/* maximum number of characters to allow */
	0,	/* first displayed character buffer position */
	0,0,0,0,0,	/* Intuition initialized and maintained variables */
	0,	/* Rastport of gadget */
	0,	/* initial value for integer gadgets */
	NULL	/* alternate keymap (fill in if you set the flag) */
};

SHORT SetViewBorderVectors2[] = {
	0,0,
	49,0,
	49,9,
	0,9,
	0,0
};
struct Border SetViewBorder2 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	1,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	SetViewBorderVectors2,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct Gadget SetView3_3 = {
	NULL,	/* next gadget */
	195,115,	/* origin XY of hit box relative to window TopLeft */
	48,8,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY+STRINGCENTER,	/* activation flags */
	STRGADGET+REQGADGET,	/* gadget type flags */
	(APTR)&SetViewBorder2,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	NULL,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	(APTR)&SetViewSetView3_3SInfo,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

UBYTE SetViewSetView3_2SIBuff[20];
struct StringInfo SetViewSetView3_2SInfo = {
	SetViewSetView3_2SIBuff,	/* buffer where text will be edited */
	UNDOBUFFER,	/* optional undo buffer */
	0,	/* character position in buffer */
	20,	/* maximum number of characters to allow */
	0,	/* first displayed character buffer position */
	0,0,0,0,0,	/* Intuition initialized and maintained variables */
	0,	/* Rastport of gadget */
	0,	/* initial value for integer gadgets */
	NULL	/* alternate keymap (fill in if you set the flag) */
};

SHORT SetViewBorderVectors3[] = {
	0,0,
	49,0,
	49,9,
	0,9,
	0,0
};
struct Border SetViewBorder3 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	1,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	SetViewBorderVectors3,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct Gadget SetView3_2 = {
	&SetView3_3,	/* next gadget */
	195,95,	/* origin XY of hit box relative to window TopLeft */
	48,8,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY+STRINGCENTER,	/* activation flags */
	STRGADGET+REQGADGET,	/* gadget type flags */
	(APTR)&SetViewBorder3,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	NULL,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	(APTR)&SetViewSetView3_2SInfo,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

UBYTE SetViewSetView3_1SIBuff[20];
struct StringInfo SetViewSetView3_1SInfo = {
	SetViewSetView3_1SIBuff,	/* buffer where text will be edited */
	UNDOBUFFER,	/* optional undo buffer */
	0,	/* character position in buffer */
	20,	/* maximum number of characters to allow */
	0,	/* first displayed character buffer position */
	0,0,0,0,0,	/* Intuition initialized and maintained variables */
	0,	/* Rastport of gadget */
	0,	/* initial value for integer gadgets */
	NULL	/* alternate keymap (fill in if you set the flag) */
};

SHORT SetViewBorderVectors4[] = {
	0,0,
	49,0,
	49,9,
	0,9,
	0,0
};
struct Border SetViewBorder4 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	1,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	SetViewBorderVectors4,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct Gadget SetView3_1 = {
	&SetView3_2,	/* next gadget */
	195,75,	/* origin XY of hit box relative to window TopLeft */
	48,8,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY+STRINGCENTER,	/* activation flags */
	STRGADGET+REQGADGET,	/* gadget type flags */
	(APTR)&SetViewBorder4,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	NULL,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	(APTR)&SetViewSetView3_1SInfo,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

UBYTE SetViewSetView2_3SIBuff[20];
struct StringInfo SetViewSetView2_3SInfo = {
	SetViewSetView2_3SIBuff,	/* buffer where text will be edited */
	UNDOBUFFER,	/* optional undo buffer */
	0,	/* character position in buffer */
	20,	/* maximum number of characters to allow */
	0,	/* first displayed character buffer position */
	0,0,0,0,0,	/* Intuition initialized and maintained variables */
	0,	/* Rastport of gadget */
	0,	/* initial value for integer gadgets */
	NULL	/* alternate keymap (fill in if you set the flag) */
};

SHORT SetViewBorderVectors5[] = {
	0,0,
	49,0,
	49,9,
	0,9,
	0,0
};
struct Border SetViewBorder5 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	1,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	SetViewBorderVectors5,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct Gadget SetView2_3 = {
	&SetView3_1,	/* next gadget */
	125,115,	/* origin XY of hit box relative to window TopLeft */
	48,8,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY+STRINGCENTER,	/* activation flags */
	STRGADGET+REQGADGET,	/* gadget type flags */
	(APTR)&SetViewBorder5,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	NULL,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	(APTR)&SetViewSetView2_3SInfo,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

UBYTE SetViewSetView2_2SIBuff[20];
struct StringInfo SetViewSetView2_2SInfo = {
	SetViewSetView2_2SIBuff,	/* buffer where text will be edited */
	UNDOBUFFER,	/* optional undo buffer */
	0,	/* character position in buffer */
	20,	/* maximum number of characters to allow */
	0,	/* first displayed character buffer position */
	0,0,0,0,0,	/* Intuition initialized and maintained variables */
	0,	/* Rastport of gadget */
	0,	/* initial value for integer gadgets */
	NULL	/* alternate keymap (fill in if you set the flag) */
};

SHORT SetViewBorderVectors6[] = {
	0,0,
	49,0,
	49,9,
	0,9,
	0,0
};
struct Border SetViewBorder6 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	1,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	SetViewBorderVectors6,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct Gadget SetView2_2 = {
	&SetView2_3,	/* next gadget */
	125,95,	/* origin XY of hit box relative to window TopLeft */
	48,8,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY+STRINGCENTER,	/* activation flags */
	STRGADGET+REQGADGET,	/* gadget type flags */
	(APTR)&SetViewBorder6,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	NULL,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	(APTR)&SetViewSetView2_2SInfo,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

UBYTE SetViewSetView2_1SIBuff[20];
struct StringInfo SetViewSetView2_1SInfo = {
	SetViewSetView2_1SIBuff,	/* buffer where text will be edited */
	UNDOBUFFER,	/* optional undo buffer */
	0,	/* character position in buffer */
	20,	/* maximum number of characters to allow */
	0,	/* first displayed character buffer position */
	0,0,0,0,0,	/* Intuition initialized and maintained variables */
	0,	/* Rastport of gadget */
	0,	/* initial value for integer gadgets */
	NULL	/* alternate keymap (fill in if you set the flag) */
};

SHORT SetViewBorderVectors7[] = {
	0,0,
	49,0,
	49,9,
	0,9,
	0,0
};
struct Border SetViewBorder7 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	1,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	SetViewBorderVectors7,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct Gadget SetView2_1 = {
	&SetView2_2,	/* next gadget */
	125,75,	/* origin XY of hit box relative to window TopLeft */
	48,8,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY+STRINGCENTER,	/* activation flags */
	STRGADGET+REQGADGET,	/* gadget type flags */
	(APTR)&SetViewBorder7,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	NULL,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	(APTR)&SetViewSetView2_1SInfo,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

UBYTE SetViewSetView1_3SIBuff[20];
struct StringInfo SetViewSetView1_3SInfo = {
	SetViewSetView1_3SIBuff,	/* buffer where text will be edited */
	UNDOBUFFER,	/* optional undo buffer */
	0,	/* character position in buffer */
	20,	/* maximum number of characters to allow */
	0,	/* first displayed character buffer position */
	0,0,0,0,0,	/* Intuition initialized and maintained variables */
	0,	/* Rastport of gadget */
	0,	/* initial value for integer gadgets */
	NULL	/* alternate keymap (fill in if you set the flag) */
};

SHORT SetViewBorderVectors8[] = {
	0,0,
	49,0,
	49,9,
	0,9,
	0,0
};
struct Border SetViewBorder8 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	1,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	SetViewBorderVectors8,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct Gadget SetView1_3 = {
	&SetView2_1,	/* next gadget */
	55,115,	/* origin XY of hit box relative to window TopLeft */
	48,8,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY+STRINGCENTER,	/* activation flags */
	STRGADGET+REQGADGET,	/* gadget type flags */
	(APTR)&SetViewBorder8,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	NULL,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	(APTR)&SetViewSetView1_3SInfo,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

UBYTE SetViewSetView1_2SIBuff[20];
struct StringInfo SetViewSetView1_2SInfo = {
	SetViewSetView1_2SIBuff,	/* buffer where text will be edited */
	UNDOBUFFER,	/* optional undo buffer */
	0,	/* character position in buffer */
	20,	/* maximum number of characters to allow */
	0,	/* first displayed character buffer position */
	0,0,0,0,0,	/* Intuition initialized and maintained variables */
	0,	/* Rastport of gadget */
	0,	/* initial value for integer gadgets */
	NULL	/* alternate keymap (fill in if you set the flag) */
};

SHORT SetViewBorderVectors9[] = {
	0,0,
	49,0,
	49,9,
	0,9,
	0,0
};
struct Border SetViewBorder9 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	1,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	SetViewBorderVectors9,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct Gadget SetView1_2 = {
	&SetView1_3,	/* next gadget */
	55,95,	/* origin XY of hit box relative to window TopLeft */
	48,8,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY+STRINGCENTER,	/* activation flags */
	STRGADGET+REQGADGET,	/* gadget type flags */
	(APTR)&SetViewBorder9,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	NULL,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	(APTR)&SetViewSetView1_2SInfo,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

UBYTE SetViewSetView1_1SIBuff[20];
struct StringInfo SetViewSetView1_1SInfo = {
	SetViewSetView1_1SIBuff,	/* buffer where text will be edited */
	UNDOBUFFER,	/* optional undo buffer */
	0,	/* character position in buffer */
	20,	/* maximum number of characters to allow */
	0,	/* first displayed character buffer position */
	0,0,0,0,0,	/* Intuition initialized and maintained variables */
	0,	/* Rastport of gadget */
	0,	/* initial value for integer gadgets */
	NULL	/* alternate keymap (fill in if you set the flag) */
};

SHORT SetViewBorderVectors10[] = {
	0,0,
	49,0,
	49,9,
	0,9,
	0,0
};
struct Border SetViewBorder10 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	1,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	SetViewBorderVectors10,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct Gadget SetView1_1 = {
	&SetView1_2,	/* next gadget */
	55,75,	/* origin XY of hit box relative to window TopLeft */
	48,8,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY+STRINGCENTER,	/* activation flags */
	STRGADGET+REQGADGET,	/* gadget type flags */
	(APTR)&SetViewBorder10,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	NULL,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	(APTR)&SetViewSetView1_1SInfo,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

SHORT SetViewBorderVectors11[] = {
	0,0,
	60,0,
	60,21,
	0,21,
	0,0
};
struct Border SetViewBorder11 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	1,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	SetViewBorderVectors11,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct IntuiText SetViewIText8 = {
	1,0,JAM1,	/* front and back text pens, drawmode and fill byte */
	5,6,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"CANCEL",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct Gadget SetViewCANCEL = {
	&SetView1_1,	/* next gadget */
	221,157,	/* origin XY of hit box relative to window TopLeft */
	59,20,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY+ENDGADGET,	/* activation flags */
	BOOLGADGET+REQGADGET,	/* gadget type flags */
	(APTR)&SetViewBorder11,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	&SetViewIText8,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	NULL,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};


UBYTE ColourColourRes1SIBuff[8];
struct StringInfo ColourColourRes1SInfo = {
	ColourColourRes1SIBuff,	/* buffer where text will be edited */
	UNDOBUFFER,	/* optional undo buffer */
	0,	/* character position in buffer */
	8,	/* maximum number of characters to allow */
	0,	/* first displayed character buffer position */
	0,0,0,0,0,	/* Intuition initialized and maintained variables */
	0,	/* Rastport of gadget */
	0,	/* initial value for integer gadgets */
	NULL	/* alternate keymap (fill in if you set the flag) */
};

SHORT ColourBorderVectors13[] = {
	0,0,
	41,0,
	41,9,
	0,9,
	0,0
};
struct Border ColourBorder13 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	1,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	ColourBorderVectors13,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct Gadget ColourRes1 = {
	NULL,	/* next gadget */
	110,117,	/* origin XY of hit box relative to window TopLeft */
	40,8,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY+STRINGRIGHT+LONGINT,	/* activation flags */
	STRGADGET+REQGADGET,	/* gadget type flags */
	(APTR)&ColourBorder13,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	NULL,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	(APTR)&ColourColourRes1SInfo,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

UBYTE ColourColourRes2SIBuff[8];
struct StringInfo ColourColourRes2SInfo = {
	ColourColourRes2SIBuff,	/* buffer where text will be edited */
	UNDOBUFFER,	/* optional undo buffer */
	0,	/* character position in buffer */
	8,	/* maximum number of characters to allow */
	0,	/* first displayed character buffer position */
	0,0,0,0,0,	/* Intuition initialized and maintained variables */
	0,	/* Rastport of gadget */
	0,	/* initial value for integer gadgets */
	NULL	/* alternate keymap (fill in if you set the flag) */
};

SHORT ColourBorderVectors14[] = {
	0,0,
	41,0,
	41,9,
	0,9,
	0,0
};
struct Border ColourBorder14 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	1,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	ColourBorderVectors14,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct Gadget ColourRes2 = {
	&ColourRes1,	/* next gadget */
	200,117,	/* origin XY of hit box relative to window TopLeft */
	40,8,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY+STRINGRIGHT+LONGINT,	/* activation flags */
	STRGADGET+REQGADGET,	/* gadget type flags */
	(APTR)&ColourBorder14,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	NULL,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	(APTR)&ColourColourRes2SInfo,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

UBYTE ColourColourResTypeSIBuff[8];
struct StringInfo ColourColourResTypeSInfo = {
	ColourColourResTypeSIBuff,	/* buffer where text will be edited */
	UNDOBUFFER,	/* optional undo buffer */
	0,	/* character position in buffer */
	8,	/* maximum number of characters to allow */
	0,	/* first displayed character buffer position */
	0,0,0,0,0,	/* Intuition initialized and maintained variables */
	0,	/* Rastport of gadget */
	0,	/* initial value for integer gadgets */
	NULL	/* alternate keymap (fill in if you set the flag) */
};

SHORT ColourBorderVectors15[] = {
	0,0,
	41,0,
	41,9,
	0,9,
	0,0
};
struct Border ColourBorder15 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	1,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	ColourBorderVectors15,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct Gadget ColourResType = {
	&ColourRes2,	/* next gadget */
	200,97,	/* origin XY of hit box relative to window TopLeft */
	40,8,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY+STRINGRIGHT,	/* activation flags */
	STRGADGET+REQGADGET,	/* gadget type flags */
	(APTR)&ColourBorder15,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	NULL,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	(APTR)&ColourColourResTypeSInfo,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

UBYTE ColourColourAtTypeSIBuff[8];
struct StringInfo ColourColourAtTypeSInfo = {
	ColourColourAtTypeSIBuff,	/* buffer where text will be edited */
	UNDOBUFFER,	/* optional undo buffer */
	0,	/* character position in buffer */
	8,	/* maximum number of characters to allow */
	0,	/* first displayed character buffer position */
	0,0,0,0,0,	/* Intuition initialized and maintained variables */
	0,	/* Rastport of gadget */
	0,	/* initial value for integer gadgets */
	NULL	/* alternate keymap (fill in if you set the flag) */
};

SHORT ColourBorderVectors16[] = {
	0,0,
	41,0,
	41,9,
	0,9,
	0,0
};
struct Border ColourBorder16 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	1,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	ColourBorderVectors16,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct Gadget ColourAtType = {
	&ColourResType,	/* next gadget */
	200,77,	/* origin XY of hit box relative to window TopLeft */
	40,8,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY+STRINGRIGHT,	/* activation flags */
	STRGADGET+REQGADGET,	/* gadget type flags */
	(APTR)&ColourBorder16,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	NULL,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	(APTR)&ColourColourAtTypeSInfo,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

UBYTE ColourColourDefColSIBuff[4];
struct StringInfo ColourColourDefColSInfo = {
	ColourColourDefColSIBuff,	/* buffer where text will be edited */
	UNDOBUFFER,	/* optional undo buffer */
	0,	/* character position in buffer */
	4,	/* maximum number of characters to allow */
	0,	/* first displayed character buffer position */
	0,0,0,0,0,	/* Intuition initialized and maintained variables */
	0,	/* Rastport of gadget */
	0,	/* initial value for integer gadgets */
	NULL	/* alternate keymap (fill in if you set the flag) */
};

SHORT ColourBorderVectors17[] = {
	0,0,
	25,0,
	25,9,
	0,9,
	0,0
};
struct Border ColourBorder17 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	1,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	ColourBorderVectors17,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct Gadget ColourDefCol = {
	&ColourAtType,	/* next gadget */
	252,137,	/* origin XY of hit box relative to window TopLeft */
	24,8,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY+LONGINT,	/* activation flags */
	STRGADGET+REQGADGET,	/* gadget type flags */
	(APTR)&ColourBorder17,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	NULL,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	(APTR)&ColourColourDefColSInfo,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

UBYTE ColourColourZoColSIBuff[4];
struct StringInfo ColourColourZoColSInfo = {
	ColourColourZoColSIBuff,	/* buffer where text will be edited */
	UNDOBUFFER,	/* optional undo buffer */
	0,	/* character position in buffer */
	4,	/* maximum number of characters to allow */
	0,	/* first displayed character buffer position */
	0,0,0,0,0,	/* Intuition initialized and maintained variables */
	0,	/* Rastport of gadget */
	0,	/* initial value for integer gadgets */
	NULL	/* alternate keymap (fill in if you set the flag) */
};

SHORT ColourBorderVectors18[] = {
	0,0,
	25,0,
	25,9,
	0,9,
	0,0
};
struct Border ColourBorder18 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	1,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	ColourBorderVectors18,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct Gadget ColourZoCol = {
	&ColourDefCol,	/* next gadget */
	252,117,	/* origin XY of hit box relative to window TopLeft */
	24,8,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY+LONGINT,	/* activation flags */
	STRGADGET+REQGADGET,	/* gadget type flags */
	(APTR)&ColourBorder18,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	NULL,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	(APTR)&ColourColourZoColSInfo,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

UBYTE ColourColourTyColSIBuff[4];
struct StringInfo ColourColourTyColSInfo = {
	ColourColourTyColSIBuff,	/* buffer where text will be edited */
	UNDOBUFFER,	/* optional undo buffer */
	0,	/* character position in buffer */
	4,	/* maximum number of characters to allow */
	0,	/* first displayed character buffer position */
	0,0,0,0,0,	/* Intuition initialized and maintained variables */
	0,	/* Rastport of gadget */
	0,	/* initial value for integer gadgets */
	NULL	/* alternate keymap (fill in if you set the flag) */
};

SHORT ColourBorderVectors19[] = {
	0,0,
	25,0,
	25,9,
	0,9,
	0,0
};
struct Border ColourBorder19 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	1,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	ColourBorderVectors19,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct Gadget ColourTyCol = {
	&ColourZoCol,	/* next gadget */
	252,97,	/* origin XY of hit box relative to window TopLeft */
	24,8,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY+LONGINT,	/* activation flags */
	STRGADGET+REQGADGET,	/* gadget type flags */
	(APTR)&ColourBorder19,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	NULL,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	(APTR)&ColourColourTyColSInfo,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

UBYTE ColourColourAtColSIBuff[4];
struct StringInfo ColourColourAtColSInfo = {
	ColourColourAtColSIBuff,	/* buffer where text will be edited */
	UNDOBUFFER,	/* optional undo buffer */
	0,	/* character position in buffer */
	4,	/* maximum number of characters to allow */
	0,	/* first displayed character buffer position */
	0,0,0,0,0,	/* Intuition initialized and maintained variables */
	0,	/* Rastport of gadget */
	0,	/* initial value for integer gadgets */
	NULL	/* alternate keymap (fill in if you set the flag) */
};

SHORT ColourBorderVectors20[] = {
	0,0,
	25,0,
	25,9,
	0,9,
	0,0
};
struct Border ColourBorder20 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	1,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	ColourBorderVectors20,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct Gadget ColourAtCol = {
	&ColourTyCol,	/* next gadget */
	252,77,	/* origin XY of hit box relative to window TopLeft */
	24,8,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY+LONGINT,	/* activation flags */
	STRGADGET+REQGADGET,	/* gadget type flags */
	(APTR)&ColourBorder20,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	NULL,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	(APTR)&ColourColourAtColSInfo,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

SHORT ColourBorderVectors21[] = {
	0,0,
	61,0,
	61,21,
	0,21,
	0,0
};
struct Border ColourBorder21 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	1,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	ColourBorderVectors21,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct IntuiText ColourIText13 = {
	1,0,JAM1,	/* front and back text pens, drawmode and fill byte */
	6,7,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"Do It!",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct Gadget ColourDoIt = {
	&ColourAtCol,	/* next gadget */
	110,160,	/* origin XY of hit box relative to window TopLeft */
	60,20,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY,	/* activation flags */
	BOOLGADGET+REQGADGET,	/* gadget type flags */
	(APTR)&ColourBorder21,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	&ColourIText13,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	NULL,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};


struct IntuiText IText28 = {
	3,1,COMPLEMENT,	/* front and back text pens, drawmode and fill byte */
	19,0,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"Matt",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct MenuItem SubItem2 = {
	NULL,	/* next SubItem structure */
	89,7,	/* XY of Item hitbox relative to TopLeft of parent hitbox */
	59,8,	/* hit box width and height */
	CHECKIT+ITEMTEXT+ITEMENABLED+HIGHCOMP,	/* Item flags */
	0x0001,	/* each bit mutually-excludes a same-level Item */
	(APTR)&IText28,	/* Item render  (IntuiText or Image or NULL) */
	NULL,	/* Select render */
	NULL,	/* alternate command-key */
	NULL,	/* no SubItem list for SubItems */
	MENUNULL	/* filled in by Intuition for drag selections */
};

struct IntuiText IText29 = {
	3,1,COMPLEMENT,	/* front and back text pens, drawmode and fill byte */
	19,0,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"Shiny",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct MenuItem SubItem1 = {
	&SubItem2,	/* next SubItem structure */
	89,-1,	/* XY of Item hitbox relative to TopLeft of parent hitbox */
	59,8,	/* hit box width and height */
	CHECKIT+ITEMTEXT+ITEMENABLED+HIGHCOMP+CHECKED,	/* Item flags */
	0x0002,	/* each bit mutually-excludes a same-level Item */
	(APTR)&IText29,	/* Item render  (IntuiText or Image or NULL) */
	NULL,	/* Select render */
	NULL,	/* alternate command-key */
	NULL,	/* no SubItem list for SubItems */
	MENUNULL	/* filled in by Intuition for drag selections */
};

struct IntuiText IText30 = {
	3,1,COMPLEMENT,	/* front and back text pens, drawmode and fill byte */
	0,0,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"Surface",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct MenuItem MenuItem4 = {
	NULL,	/* next MenuItem structure */
	0,24,	/* XY of Item hitbox relative to TopLeft of parent hitbox */
	104,8,	/* hit box width and height */
	ITEMTEXT+ITEMENABLED+HIGHCOMP,	/* Item flags */
	0,	/* each bit mutually-excludes a same-level Item */
	(APTR)&IText30,	/* Item render  (IntuiText or Image or NULL) */
	NULL,	/* Select render */
	NULL,	/* alternate command-key */
	&SubItem1,	/* SubItem list */
	MENUNULL	/* filled in by Intuition for drag selections */
};

struct IntuiText IText31 = {
	3,1,COMPLEMENT,	/* front and back text pens, drawmode and fill byte */
	0,0,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"Lights",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct MenuItem MenuItem3 = {
	&MenuItem4,	/* next MenuItem structure */
	0,16,	/* XY of Item hitbox relative to TopLeft of parent hitbox */
	104,8,	/* hit box width and height */
	ITEMTEXT+ITEMENABLED+HIGHCOMP,	/* Item flags */
	0,	/* each bit mutually-excludes a same-level Item */
	(APTR)&IText31,	/* Item render  (IntuiText or Image or NULL) */
	NULL,	/* Select render */
	NULL,	/* alternate command-key */
	NULL,	/* SubItem list */
	MENUNULL	/* filled in by Intuition for drag selections */
};

struct IntuiText IText32 = {
	3,1,COMPLEMENT,	/* front and back text pens, drawmode and fill byte */
	0,0,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"Ambient Light",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct MenuItem MenuItem2 = {
	&MenuItem3,	/* next MenuItem structure */
	0,8,	/* XY of Item hitbox relative to TopLeft of parent hitbox */
	104,8,	/* hit box width and height */
	ITEMTEXT+ITEMENABLED+HIGHCOMP,	/* Item flags */
	0,	/* each bit mutually-excludes a same-level Item */
	(APTR)&IText32,	/* Item render  (IntuiText or Image or NULL) */
	NULL,	/* Select render */
	NULL,	/* alternate command-key */
	NULL,	/* SubItem list */
	MENUNULL	/* filled in by Intuition for drag selections */
};

struct IntuiText IText33 = {
	3,1,COMPLEMENT,	/* front and back text pens, drawmode and fill byte */
	0,0,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"Background",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct MenuItem MenuItem1 = {
	&MenuItem2,	/* next MenuItem structure */
	0,0,	/* XY of Item hitbox relative to TopLeft of parent hitbox */
	104,8,	/* hit box width and height */
	ITEMTEXT+ITEMENABLED+HIGHCOMP,	/* Item flags */
	0,	/* each bit mutually-excludes a same-level Item */
	(APTR)&IText33,	/* Item render  (IntuiText or Image or NULL) */
	NULL,	/* Select render */
	NULL,	/* alternate command-key */
	NULL,	/* SubItem list */
	MENUNULL	/* filled in by Intuition for drag selections */
};

struct Menu Menu4 = {
	NULL,	/* next Menu structure */
	226,0,	/* XY origin of Menu hit box relative to screen TopLeft */
	87,0,	/* Menu hit box width and height */
	MENUENABLED,	/* Menu flags */
	"Attributes",	/* text of Menu name */
	&MenuItem1	/* MenuItem linked list pointer */
};

struct IntuiText IText34 = {
	3,1,COMPLEMENT,	/* front and back text pens, drawmode and fill byte */
	19,0,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"Shade",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct MenuItem SubItem4 = {
	NULL,	/* next SubItem structure */
	36,7,	/* XY of Item hitbox relative to TopLeft of parent hitbox */
	59,8,	/* hit box width and height */
	CHECKIT+ITEMTEXT+ITEMENABLED+HIGHCOMP,	/* Item flags */
	0x0001,	/* each bit mutually-excludes a same-level Item */
	(APTR)&IText34,	/* Item render  (IntuiText or Image or NULL) */
	NULL,	/* Select render */
	NULL,	/* alternate command-key */
	NULL,	/* no SubItem list for SubItems */
	MENUNULL	/* filled in by Intuition for drag selections */
};

struct IntuiText IText35 = {
	3,1,COMPLEMENT,	/* front and back text pens, drawmode and fill byte */
	19,0,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"RT",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct MenuItem SubItem3 = {
	&SubItem4,	/* next SubItem structure */
	36,-1,	/* XY of Item hitbox relative to TopLeft of parent hitbox */
	59,8,	/* hit box width and height */
	CHECKIT+ITEMTEXT+ITEMENABLED+HIGHCOMP+CHECKED,	/* Item flags */
	0x0002,	/* each bit mutually-excludes a same-level Item */
	(APTR)&IText35,	/* Item render  (IntuiText or Image or NULL) */
	NULL,	/* Select render */
	NULL,	/* alternate command-key */
	NULL,	/* no SubItem list for SubItems */
	MENUNULL	/* filled in by Intuition for drag selections */
};

struct IntuiText IText36 = {
	3,1,COMPLEMENT,	/* front and back text pens, drawmode and fill byte */
	19,0,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"Mode",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct MenuItem MenuItem8 = {
	NULL,	/* next MenuItem structure */
	0,24,	/* XY of Item hitbox relative to TopLeft of parent hitbox */
	51,8,	/* hit box width and height */
	CHECKIT+ITEMTEXT+ITEMENABLED+HIGHCOMP,	/* Item flags */
	0,	/* each bit mutually-excludes a same-level Item */
	(APTR)&IText36,	/* Item render  (IntuiText or Image or NULL) */
	NULL,	/* Select render */
	NULL,	/* alternate command-key */
	&SubItem3,	/* SubItem list */
	MENUNULL	/* filled in by Intuition for drag selections */
};

struct IntuiText IText37 = {
	3,1,COMPLEMENT,	/* front and back text pens, drawmode and fill byte */
	19,0,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"Eighth",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct MenuItem SubItem8 = {
	NULL,	/* next SubItem structure */
	36,23,	/* XY of Item hitbox relative to TopLeft of parent hitbox */
	75,8,	/* hit box width and height */
	CHECKIT+ITEMTEXT+ITEMENABLED+HIGHCOMP,	/* Item flags */
	0x0007,	/* each bit mutually-excludes a same-level Item */
	(APTR)&IText37,	/* Item render  (IntuiText or Image or NULL) */
	NULL,	/* Select render */
	NULL,	/* alternate command-key */
	NULL,	/* no SubItem list for SubItems */
	MENUNULL	/* filled in by Intuition for drag selections */
};

struct IntuiText IText38 = {
	3,1,COMPLEMENT,	/* front and back text pens, drawmode and fill byte */
	19,0,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"Quarter",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct MenuItem SubItem7 = {
	&SubItem8,	/* next SubItem structure */
	36,15,	/* XY of Item hitbox relative to TopLeft of parent hitbox */
	75,8,	/* hit box width and height */
	CHECKIT+ITEMTEXT+ITEMENABLED+HIGHCOMP,	/* Item flags */
	0x000B,	/* each bit mutually-excludes a same-level Item */
	(APTR)&IText38,	/* Item render  (IntuiText or Image or NULL) */
	NULL,	/* Select render */
	NULL,	/* alternate command-key */
	NULL,	/* no SubItem list for SubItems */
	MENUNULL	/* filled in by Intuition for drag selections */
};

struct IntuiText IText39 = {
	3,1,COMPLEMENT,	/* front and back text pens, drawmode and fill byte */
	19,0,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"Half",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct MenuItem SubItem6 = {
	&SubItem7,	/* next SubItem structure */
	36,7,	/* XY of Item hitbox relative to TopLeft of parent hitbox */
	75,8,	/* hit box width and height */
	CHECKIT+ITEMTEXT+ITEMENABLED+HIGHCOMP,	/* Item flags */
	0x000D,	/* each bit mutually-excludes a same-level Item */
	(APTR)&IText39,	/* Item render  (IntuiText or Image or NULL) */
	NULL,	/* Select render */
	NULL,	/* alternate command-key */
	NULL,	/* no SubItem list for SubItems */
	MENUNULL	/* filled in by Intuition for drag selections */
};

struct IntuiText IText40 = {
	3,1,COMPLEMENT,	/* front and back text pens, drawmode and fill byte */
	19,0,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"Full",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct MenuItem SubItem5 = {
	&SubItem6,	/* next SubItem structure */
	36,-1,	/* XY of Item hitbox relative to TopLeft of parent hitbox */
	75,8,	/* hit box width and height */
	CHECKIT+ITEMTEXT+ITEMENABLED+HIGHCOMP+CHECKED,	/* Item flags */
	0x000E,	/* each bit mutually-excludes a same-level Item */
	(APTR)&IText40,	/* Item render  (IntuiText or Image or NULL) */
	NULL,	/* Select render */
	NULL,	/* alternate command-key */
	NULL,	/* no SubItem list for SubItems */
	MENUNULL	/* filled in by Intuition for drag selections */
};

struct IntuiText IText41 = {
	3,1,COMPLEMENT,	/* front and back text pens, drawmode and fill byte */
	19,0,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"Size",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct MenuItem MenuItem7 = {
	&MenuItem8,	/* next MenuItem structure */
	0,16,	/* XY of Item hitbox relative to TopLeft of parent hitbox */
	51,8,	/* hit box width and height */
	CHECKIT+ITEMTEXT+ITEMENABLED+HIGHCOMP,	/* Item flags */
	0,	/* each bit mutually-excludes a same-level Item */
	(APTR)&IText41,	/* Item render  (IntuiText or Image or NULL) */
	NULL,	/* Select render */
	NULL,	/* alternate command-key */
	&SubItem5,	/* SubItem list */
	MENUNULL	/* filled in by Intuition for drag selections */
};

struct IntuiText IText42 = {
	3,1,COMPLEMENT,	/* front and back text pens, drawmode and fill byte */
	19,0,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"EHB",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct MenuItem MenuItem6 = {
	&MenuItem7,	/* next MenuItem structure */
	0,8,	/* XY of Item hitbox relative to TopLeft of parent hitbox */
	51,8,	/* hit box width and height */
	CHECKIT+ITEMTEXT+ITEMENABLED+HIGHCOMP,	/* Item flags */
	0x0001,	/* each bit mutually-excludes a same-level Item */
	(APTR)&IText42,	/* Item render  (IntuiText or Image or NULL) */
	NULL,	/* Select render */
	NULL,	/* alternate command-key */
	NULL,	/* SubItem list */
	MENUNULL	/* filled in by Intuition for drag selections */
};

struct IntuiText IText43 = {
	3,1,COMPLEMENT,	/* front and back text pens, drawmode and fill byte */
	19,0,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"HAM",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct MenuItem MenuItem5 = {
	&MenuItem6,	/* next MenuItem structure */
	0,0,	/* XY of Item hitbox relative to TopLeft of parent hitbox */
	51,8,	/* hit box width and height */
	CHECKIT+ITEMTEXT+ITEMENABLED+HIGHCOMP+CHECKED,	/* Item flags */
	0x0002,	/* each bit mutually-excludes a same-level Item */
	(APTR)&IText43,	/* Item render  (IntuiText or Image or NULL) */
	NULL,	/* Select render */
	NULL,	/* alternate command-key */
	NULL,	/* SubItem list */
	MENUNULL	/* filled in by Intuition for drag selections */
};

struct Menu Menu3 = {
	&Menu4,	/* next Menu structure */
	156,0,	/* XY origin of Menu hit box relative to screen TopLeft */
	63,0,	/* Menu hit box width and height */
	MENUENABLED,	/* Menu flags */
	"Display",	/* text of Menu name */
	&MenuItem5	/* MenuItem linked list pointer */
};

struct IntuiText IText44 = {
	3,1,COMPLEMENT,	/* front and back text pens, drawmode and fill byte */
	0,0,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"Colouring",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct MenuItem MenuItem11 = {
	NULL,	/* next MenuItem structure */
	0,16,	/* XY of Item hitbox relative to TopLeft of parent hitbox */
	72,8,	/* hit box width and height */
	ITEMTEXT+ITEMENABLED+HIGHCOMP,	/* Item flags */
	0,	/* each bit mutually-excludes a same-level Item */
	(APTR)&IText44,	/* Item render  (IntuiText or Image or NULL) */
	NULL,	/* Select render */
	NULL,	/* alternate command-key */
	NULL,	/* SubItem list */
	MENUNULL	/* filled in by Intuition for drag selections */
};

struct IntuiText IText45 = {
	3,1,COMPLEMENT,	/* front and back text pens, drawmode and fill byte */
	0,0,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"Set View",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct MenuItem MenuItem10 = {
	&MenuItem11,	/* next MenuItem structure */
	0,8,	/* XY of Item hitbox relative to TopLeft of parent hitbox */
	72,8,	/* hit box width and height */
	ITEMTEXT+ITEMENABLED+HIGHCOMP,	/* Item flags */
	0,	/* each bit mutually-excludes a same-level Item */
	(APTR)&IText45,	/* Item render  (IntuiText or Image or NULL) */
	NULL,	/* Select render */
	NULL,	/* alternate command-key */
	NULL,	/* SubItem list */
	MENUNULL	/* filled in by Intuition for drag selections */
};

struct IntuiText IText46 = {
	3,1,COMPLEMENT,	/* front and back text pens, drawmode and fill byte */
	0,0,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	" MOG ",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct MenuItem SubItem10 = {
	NULL,	/* next SubItem structure */
	57,7,	/* XY of Item hitbox relative to TopLeft of parent hitbox */
	40,8,	/* hit box width and height */
	ITEMTEXT+ITEMENABLED+HIGHCOMP,	/* Item flags */
	0,	/* each bit mutually-excludes a same-level Item */
	(APTR)&IText46,	/* Item render  (IntuiText or Image or NULL) */
	NULL,	/* Select render */
	NULL,	/* alternate command-key */
	NULL,	/* no SubItem list for SubItems */
	MENUNULL	/* filled in by Intuition for drag selections */
};

struct IntuiText IText47 = {
	3,1,COMPLEMENT,	/* front and back text pens, drawmode and fill byte */
	0,0,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	" PDB ",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct MenuItem SubItem9 = {
	&SubItem10,	/* next SubItem structure */
	57,-1,	/* XY of Item hitbox relative to TopLeft of parent hitbox */
	40,8,	/* hit box width and height */
	ITEMTEXT+ITEMENABLED+HIGHCOMP,	/* Item flags */
	0,	/* each bit mutually-excludes a same-level Item */
	(APTR)&IText47,	/* Item render  (IntuiText or Image or NULL) */
	NULL,	/* Select render */
	NULL,	/* alternate command-key */
	NULL,	/* no SubItem list for SubItems */
	MENUNULL	/* filled in by Intuition for drag selections */
};

struct IntuiText IText48 = {
	3,1,COMPLEMENT,	/* front and back text pens, drawmode and fill byte */
	0,0,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"Load",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct MenuItem MenuItem9 = {
	&MenuItem10,	/* next MenuItem structure */
	0,0,	/* XY of Item hitbox relative to TopLeft of parent hitbox */
	72,8,	/* hit box width and height */
	ITEMTEXT+ITEMENABLED+HIGHCOMP,	/* Item flags */
	0,	/* each bit mutually-excludes a same-level Item */
	(APTR)&IText48,	/* Item render  (IntuiText or Image or NULL) */
	NULL,	/* Select render */
	NULL,	/* alternate command-key */
	&SubItem9,	/* SubItem list */
	MENUNULL	/* filled in by Intuition for drag selections */
};

struct Menu Menu2 = {
	&Menu3,	/* next Menu structure */
	70,0,	/* XY origin of Menu hit box relative to screen TopLeft */
	79,0,	/* Menu hit box width and height */
	MENUENABLED,	/* Menu flags */
	"Structure",	/* text of Menu name */
	&MenuItem9	/* MenuItem linked list pointer */
};

struct IntuiText IText49 = {
	3,1,COMPLEMENT,	/* front and back text pens, drawmode and fill byte */
	0,0,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"Quit",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct MenuItem MenuItem18 = {
	NULL,	/* next MenuItem structure */
	0,48,	/* XY of Item hitbox relative to TopLeft of parent hitbox */
	136,8,	/* hit box width and height */
	ITEMTEXT+COMMSEQ+ITEMENABLED+HIGHCOMP,	/* Item flags */
	0,	/* each bit mutually-excludes a same-level Item */
	(APTR)&IText49,	/* Item render  (IntuiText or Image or NULL) */
	NULL,	/* Select render */
	'Q',	/* alternate command-key */
	NULL,	/* SubItem list */
	MENUNULL	/* filled in by Intuition for drag selections */
};

struct IntuiText IText50 = {
	3,1,COMPLEMENT,	/* front and back text pens, drawmode and fill byte */
	0,0,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"About",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct MenuItem MenuItem17 = {
	&MenuItem18,	/* next MenuItem structure */
	0,40,	/* XY of Item hitbox relative to TopLeft of parent hitbox */
	136,8,	/* hit box width and height */
	ITEMTEXT+ITEMENABLED+HIGHCOMP,	/* Item flags */
	0,	/* each bit mutually-excludes a same-level Item */
	(APTR)&IText50,	/* Item render  (IntuiText or Image or NULL) */
	NULL,	/* Select render */
	NULL,	/* alternate command-key */
	NULL,	/* SubItem list */
	MENUNULL	/* filled in by Intuition for drag selections */
};

struct IntuiText IText51 = {
	3,1,COMPLEMENT,	/* front and back text pens, drawmode and fill byte */
	0,0,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"Remove Image",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct MenuItem MenuItem16 = {
	&MenuItem17,	/* next MenuItem structure */
	0,32,	/* XY of Item hitbox relative to TopLeft of parent hitbox */
	136,8,	/* hit box width and height */
	ITEMTEXT+HIGHCOMP,	/* Item flags */
	0,	/* each bit mutually-excludes a same-level Item */
	(APTR)&IText51,	/* Item render  (IntuiText or Image or NULL) */
	NULL,	/* Select render */
	NULL,	/* alternate command-key */
	NULL,	/* SubItem list */
	MENUNULL	/* filled in by Intuition for drag selections */
};

struct IntuiText IText52 = {
	3,1,COMPLEMENT,	/* front and back text pens, drawmode and fill byte */
	0,0,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"Save IFF",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct MenuItem MenuItem15 = {
	&MenuItem16,	/* next MenuItem structure */
	0,24,	/* XY of Item hitbox relative to TopLeft of parent hitbox */
	136,8,	/* hit box width and height */
	ITEMTEXT+HIGHCOMP,	/* Item flags */
	0,	/* each bit mutually-excludes a same-level Item */
	(APTR)&IText52,	/* Item render  (IntuiText or Image or NULL) */
	NULL,	/* Select render */
	NULL,	/* alternate command-key */
	NULL,	/* SubItem list */
	MENUNULL	/* filled in by Intuition for drag selections */
};

struct IntuiText IText53 = {
	3,1,COMPLEMENT,	/* front and back text pens, drawmode and fill byte */
	0,0,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"Render",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct MenuItem MenuItem14 = {
	&MenuItem15,	/* next MenuItem structure */
	0,16,	/* XY of Item hitbox relative to TopLeft of parent hitbox */
	136,8,	/* hit box width and height */
	ITEMTEXT+COMMSEQ+HIGHCOMP,	/* Item flags */
	0,	/* each bit mutually-excludes a same-level Item */
	(APTR)&IText53,	/* Item render  (IntuiText or Image or NULL) */
	NULL,	/* Select render */
	'R',	/* alternate command-key */
	NULL,	/* SubItem list */
	MENUNULL	/* filled in by Intuition for drag selections */
};

struct IntuiText IText54 = {
	3,1,COMPLEMENT,	/* front and back text pens, drawmode and fill byte */
	0,0,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"Preview",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct MenuItem MenuItem13 = {
	&MenuItem14,	/* next MenuItem structure */
	0,8,	/* XY of Item hitbox relative to TopLeft of parent hitbox */
	136,8,	/* hit box width and height */
	ITEMTEXT+HIGHCOMP,	/* Item flags */
	0,	/* each bit mutually-excludes a same-level Item */
	(APTR)&IText54,	/* Item render  (IntuiText or Image or NULL) */
	NULL,	/* Select render */
	NULL,	/* alternate command-key */
	NULL,	/* SubItem list */
	MENUNULL	/* filled in by Intuition for drag selections */
};

struct IntuiText IText55 = {
	3,1,COMPLEMENT,	/* front and back text pens, drawmode and fill byte */
	0,0,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"Open",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct MenuItem MenuItem12 = {
	&MenuItem13,	/* next MenuItem structure */
	0,0,	/* XY of Item hitbox relative to TopLeft of parent hitbox */
	136,8,	/* hit box width and height */
	ITEMTEXT+COMMSEQ+ITEMENABLED+HIGHCOMP,	/* Item flags */
	0,	/* each bit mutually-excludes a same-level Item */
	(APTR)&IText55,	/* Item render  (IntuiText or Image or NULL) */
	NULL,	/* Select render */
	'O',	/* alternate command-key */
	NULL,	/* SubItem list */
	MENUNULL	/* filled in by Intuition for drag selections */
};

struct Menu Menu1 = {
	&Menu2,	/* next Menu structure */
	0,0,	/* XY origin of Menu hit box relative to screen TopLeft */
	63,0,	/* Menu hit box width and height */
	MENUENABLED,	/* Menu flags */
	"Project",	/* text of Menu name */
	&MenuItem12	/* MenuItem linked list pointer */
};

#define MenuList4 Menu1


UBYTE BackgroundBackgroundTopBSIBuff[8];
struct StringInfo BackgroundBackgroundTopBSInfo = {
	BackgroundBackgroundTopBSIBuff,	/* buffer where text will be edited */
	UNDOBUFFER,	/* optional undo buffer */
	0,	/* character position in buffer */
	8,	/* maximum number of characters to allow */
	0,	/* first displayed character buffer position */
	0,0,0,0,0,	/* Intuition initialized and maintained variables */
	0,	/* Rastport of gadget */
	0,	/* initial value for integer gadgets */
	NULL	/* alternate keymap (fill in if you set the flag) */
};

SHORT BackgroundBorderVectors23[] = {
	0,0,
	33,0,
	33,9,
	0,9,
	0,0
};
struct Border BackgroundBorder23 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	1,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	BackgroundBorderVectors23,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct Gadget BackgroundTopB = {
	NULL,	/* next gadget */
	177,115,	/* origin XY of hit box relative to window TopLeft */
	32,8,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY+STRINGCENTER,	/* activation flags */
	STRGADGET+REQGADGET,	/* gadget type flags */
	(APTR)&BackgroundBorder23,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	NULL,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	(APTR)&BackgroundBackgroundTopBSInfo,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

UBYTE BackgroundBackgroundTopGSIBuff[8];
struct StringInfo BackgroundBackgroundTopGSInfo = {
	BackgroundBackgroundTopGSIBuff,	/* buffer where text will be edited */
	UNDOBUFFER,	/* optional undo buffer */
	0,	/* character position in buffer */
	8,	/* maximum number of characters to allow */
	0,	/* first displayed character buffer position */
	0,0,0,0,0,	/* Intuition initialized and maintained variables */
	0,	/* Rastport of gadget */
	0,	/* initial value for integer gadgets */
	NULL	/* alternate keymap (fill in if you set the flag) */
};

SHORT BackgroundBorderVectors24[] = {
	0,0,
	33,0,
	33,9,
	0,9,
	0,0
};
struct Border BackgroundBorder24 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	1,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	BackgroundBorderVectors24,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct Gadget BackgroundTopG = {
	&BackgroundTopB,	/* next gadget */
	135,115,	/* origin XY of hit box relative to window TopLeft */
	32,8,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY+STRINGCENTER,	/* activation flags */
	STRGADGET+REQGADGET,	/* gadget type flags */
	(APTR)&BackgroundBorder24,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	NULL,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	(APTR)&BackgroundBackgroundTopGSInfo,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

UBYTE BackgroundBackgroundTopRSIBuff[8];
struct StringInfo BackgroundBackgroundTopRSInfo = {
	BackgroundBackgroundTopRSIBuff,	/* buffer where text will be edited */
	UNDOBUFFER,	/* optional undo buffer */
	0,	/* character position in buffer */
	8,	/* maximum number of characters to allow */
	0,	/* first displayed character buffer position */
	0,0,0,0,0,	/* Intuition initialized and maintained variables */
	0,	/* Rastport of gadget */
	0,	/* initial value for integer gadgets */
	NULL	/* alternate keymap (fill in if you set the flag) */
};

SHORT BackgroundBorderVectors25[] = {
	0,0,
	33,0,
	33,9,
	0,9,
	0,0
};
struct Border BackgroundBorder25 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	1,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	BackgroundBorderVectors25,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct Gadget BackgroundTopR = {
	&BackgroundTopG,	/* next gadget */
	93,115,	/* origin XY of hit box relative to window TopLeft */
	32,8,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY+STRINGCENTER,	/* activation flags */
	STRGADGET+REQGADGET,	/* gadget type flags */
	(APTR)&BackgroundBorder25,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	NULL,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	(APTR)&BackgroundBackgroundTopRSInfo,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

SHORT BackgroundBorderVectors26[] = {
	0,0,
	61,0,
	61,21,
	0,21,
	0,0
};
struct Border BackgroundBorder26 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	1,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	BackgroundBorderVectors26,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct IntuiText BackgroundIText56 = {
	1,0,JAM1,	/* front and back text pens, drawmode and fill byte */
	21,7,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"OK",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct Gadget BackgroundOK = {
	&BackgroundTopR,	/* next gadget */
	20,155,	/* origin XY of hit box relative to window TopLeft */
	60,20,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY+ENDGADGET,	/* activation flags */
	BOOLGADGET+REQGADGET,	/* gadget type flags */
	(APTR)&BackgroundBorder26,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	&BackgroundIText56,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	NULL,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

SHORT BackgroundBorderVectors27[] = {
	0,0,
	61,0,
	61,21,
	0,21,
	0,0
};
struct Border BackgroundBorder27 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	1,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	BackgroundBorderVectors27,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct IntuiText BackgroundIText57 = {
	1,0,JAM1,	/* front and back text pens, drawmode and fill byte */
	6,7,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"CANCEL",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct Gadget BackgroundCANCEL = {
	&BackgroundOK,	/* next gadget */
	220,155,	/* origin XY of hit box relative to window TopLeft */
	60,20,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY+ENDGADGET,	/* activation flags */
	BOOLGADGET+REQGADGET,	/* gadget type flags */
	(APTR)&BackgroundBorder27,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	&BackgroundIText57,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	NULL,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

#define BackgroundGadgetList5 BackgroundCANCEL


UBYTE AmbientAmbientAmbBSIBuff[8];
struct StringInfo AmbientAmbientAmbBSInfo = {
	AmbientAmbientAmbBSIBuff,	/* buffer where text will be edited */
	UNDOBUFFER,	/* optional undo buffer */
	0,	/* character position in buffer */
	8,	/* maximum number of characters to allow */
	0,	/* first displayed character buffer position */
	0,0,0,0,0,	/* Intuition initialized and maintained variables */
	0,	/* Rastport of gadget */
	0,	/* initial value for integer gadgets */
	NULL	/* alternate keymap (fill in if you set the flag) */
};

SHORT AmbientBorderVectors28[] = {
	0,0,
	41,0,
	41,9,
	0,9,
	0,0
};
struct Border AmbientBorder28 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	1,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	AmbientBorderVectors28,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct Gadget AmbientAmbB = {
	NULL,	/* next gadget */
	120,120,	/* origin XY of hit box relative to window TopLeft */
	40,8,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY+STRINGCENTER,	/* activation flags */
	STRGADGET+REQGADGET,	/* gadget type flags */
	(APTR)&AmbientBorder28,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	NULL,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	(APTR)&AmbientAmbientAmbBSInfo,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

UBYTE AmbientAmbientAmbGSIBuff[8];
struct StringInfo AmbientAmbientAmbGSInfo = {
	AmbientAmbientAmbGSIBuff,	/* buffer where text will be edited */
	UNDOBUFFER,	/* optional undo buffer */
	0,	/* character position in buffer */
	8,	/* maximum number of characters to allow */
	0,	/* first displayed character buffer position */
	0,0,0,0,0,	/* Intuition initialized and maintained variables */
	0,	/* Rastport of gadget */
	0,	/* initial value for integer gadgets */
	NULL	/* alternate keymap (fill in if you set the flag) */
};

SHORT AmbientBorderVectors29[] = {
	0,0,
	41,0,
	41,9,
	0,9,
	0,0
};
struct Border AmbientBorder29 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	1,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	AmbientBorderVectors29,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct Gadget AmbientAmbG = {
	&AmbientAmbB,	/* next gadget */
	120,106,	/* origin XY of hit box relative to window TopLeft */
	40,8,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY+STRINGCENTER,	/* activation flags */
	STRGADGET+REQGADGET,	/* gadget type flags */
	(APTR)&AmbientBorder29,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	NULL,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	(APTR)&AmbientAmbientAmbGSInfo,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

UBYTE AmbientAmbientAmbRSIBuff[8];
struct StringInfo AmbientAmbientAmbRSInfo = {
	AmbientAmbientAmbRSIBuff,	/* buffer where text will be edited */
	UNDOBUFFER,	/* optional undo buffer */
	0,	/* character position in buffer */
	8,	/* maximum number of characters to allow */
	0,	/* first displayed character buffer position */
	0,0,0,0,0,	/* Intuition initialized and maintained variables */
	0,	/* Rastport of gadget */
	0,	/* initial value for integer gadgets */
	NULL	/* alternate keymap (fill in if you set the flag) */
};

SHORT AmbientBorderVectors30[] = {
	0,0,
	41,0,
	41,9,
	0,9,
	0,0
};
struct Border AmbientBorder30 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	1,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	AmbientBorderVectors30,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct Gadget AmbientAmbR = {
	&AmbientAmbG,	/* next gadget */
	120,92,	/* origin XY of hit box relative to window TopLeft */
	40,8,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY+STRINGCENTER,	/* activation flags */
	STRGADGET+REQGADGET,	/* gadget type flags */
	(APTR)&AmbientBorder30,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	NULL,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	(APTR)&AmbientAmbientAmbRSInfo,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

SHORT AmbientBorderVectors31[] = {
	0,0,
	61,0,
	61,21,
	0,21,
	0,0
};
struct Border AmbientBorder31 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	1,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	AmbientBorderVectors31,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct IntuiText AmbientIText64 = {
	1,0,JAM1,	/* front and back text pens, drawmode and fill byte */
	7,7,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"CANCEL",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct Gadget AmbientCANCEL = {
	&AmbientAmbR,	/* next gadget */
	215,155,	/* origin XY of hit box relative to window TopLeft */
	60,20,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY+ENDGADGET,	/* activation flags */
	BOOLGADGET+REQGADGET,	/* gadget type flags */
	(APTR)&AmbientBorder31,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	&AmbientIText64,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	NULL,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};


UBYTE LightLightCurrentSIBuff[2];
struct StringInfo LightLightCurrentSInfo = {
	LightLightCurrentSIBuff,	/* buffer where text will be edited */
	NULL,	/* optional undo buffer */
	0,	/* character position in buffer */
	2,	/* maximum number of characters to allow */
	0,	/* first displayed character buffer position */
	0,0,0,0,0,	/* Intuition initialized and maintained variables */
	0,	/* Rastport of gadget */
	0,	/* initial value for integer gadgets */
	NULL	/* alternate keymap (fill in if you set the flag) */
};

SHORT LightBorderVectors33[] = {
	0,0,
	17,0,
	17,9,
	0,9,
	0,0
};
struct Border LightBorder33 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	3,2,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	LightBorderVectors33,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct Gadget LightCurrent = {
	NULL,	/* next gadget */
	232,160,	/* origin XY of hit box relative to window TopLeft */
	16,8,	/* hit box width and height */
	GADGHBOX+GADGHIMAGE,	/* gadget flags */
	STRINGCENTER+LONGINT,	/* activation flags */
	STRGADGET+REQGADGET,	/* gadget type flags */
	(APTR)&LightBorder33,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	NULL,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	(APTR)&LightLightCurrentSInfo,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

SHORT LightBorderVectors34[] = {
	0,0,
	46,0,
	46,12,
	0,12,
	0,0
};
struct Border LightBorder34 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	1,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	LightBorderVectors34,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct IntuiText LightIText73 = {
	2,0,JAM1,	/* front and back text pens, drawmode and fill byte */
	7,2,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"KILL",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct Gadget LightKill = {
	&LightCurrent,	/* next gadget */
	131,149,	/* origin XY of hit box relative to window TopLeft */
	45,11,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY,	/* activation flags */
	BOOLGADGET+REQGADGET,	/* gadget type flags */
	(APTR)&LightBorder34,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	&LightIText73,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	NULL,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

SHORT LightBorderVectors35[] = {
	0,0,
	46,0,
	46,12,
	0,12,
	0,0
};
struct Border LightBorder35 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	1,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	LightBorderVectors35,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct IntuiText LightIText74 = {
	2,0,JAM1,	/* front and back text pens, drawmode and fill byte */
	7,2,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"NEXT",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct Gadget LightNext = {
	&LightKill,	/* next gadget */
	165,129,	/* origin XY of hit box relative to window TopLeft */
	45,11,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY,	/* activation flags */
	BOOLGADGET+REQGADGET,	/* gadget type flags */
	(APTR)&LightBorder35,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	&LightIText74,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	NULL,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

SHORT LightBorderVectors36[] = {
	0,0,
	46,0,
	46,12,
	0,12,
	0,0
};
struct Border LightBorder36 = {
	-1,-1,	/* XY origin relative to container TopLeft */
	1,0,JAM1,	/* front pen, back pen and drawmode */
	5,	/* number of XY vectors */
	LightBorderVectors36,	/* pointer to XY vectors */
	NULL	/* next border in list */
};

struct IntuiText LightIText75 = {
	2,0,JAM1,	/* front and back text pens, drawmode and fill byte */
	7,2,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"PREV",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct Gadget LightPrev = {
	&LightNext,	/* next gadget */
	95,129,	/* origin XY of hit box relative to window TopLeft */
	45,11,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY,	/* activation flags */
	BOOLGADGET+REQGADGET,	/* gadget type flags */
	(APTR)&LightBorder36,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	&LightIText75,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	NULL,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

UBYTE LightLightRadSIBuff[8];


UBYTE LightLightBSIBuff[8];


UBYTE LightLightGSIBuff[8];


UBYTE LightLightRSIBuff[8];


UBYTE LightLightPosZSIBuff[8];


UBYTE LightLightPosYSIBuff[8];


UBYTE LightLightPosXSIBuff[8];


void HandleEvent(APTR object)
{
  if (object == (APTR)&MenuItem12) { OpenFile(object); return; }
  if (object == (APTR)&MenuItem13) { Preview(object); return; }
  if (object == (APTR)&MenuItem14) { Render(object); return; }
  if (object == (APTR)&MenuItem15) { SaveIFF(object); return; }
  if (object == (APTR)&MenuItem16) { RemoveImage(object); return; }
  if (object == (APTR)&MenuItem17) { About(object); return; }
  if (object == (APTR)&MenuItem18) { QuitProgram(object); return; }
  if (object == (APTR)&SubItem9) { LoadPDB(object); return; }
  if (object == (APTR)&SubItem10) { LoadMOG(object); return; }
  if (object == (APTR)&MenuItem10) { ApplyMatrix(object); return; }
  if (object == (APTR)&MenuItem11) { DoColouring(object); return; }
  if (object == (APTR)&MenuItem5) { SetHAM(object); return; }
  if (object == (APTR)&MenuItem6) { SetEHB(object); return; }
  if (object == (APTR)&SubItem5) { SetFullSize(object); return; }
  if (object == (APTR)&SubItem6) { SetHalfSize(object); return; }
  if (object == (APTR)&SubItem7) { SetQuarterSize(object); return; }
  if (object == (APTR)&SubItem8) { SetEighthSize(object); return; }
  if (object == (APTR)&SubItem3) { SetRT(object); return; }
  if (object == (APTR)&SubItem4) { SetShade(object); return; }
  if (object == (APTR)&MenuItem1) { SetBackground(object); return; }
  if (object == (APTR)&MenuItem2) { SetAmbient(object); return; }
  if (object == (APTR)&MenuItem3) { SetLights(object); return; }
  if (object == (APTR)&SubItem1) { SetSurfaceShiny(object); return; }
  if (object == (APTR)&SubItem2) { SetSurfaceMatt(object); return; }
}
#define HANDLEEVENT HandleEvent

/* end of PowerWindows source generation */
