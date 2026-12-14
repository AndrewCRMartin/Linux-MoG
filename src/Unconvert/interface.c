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

struct Gadget FileName = {
	NULL,	/* next gadget */
	178,71,	/* origin XY of hit box relative to window TopLeft */
	144,10,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY,	/* activation flags */
	STRGADGET,	/* gadget type flags */
	NULL,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	NULL,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	(APTR)&FileNameSInfo,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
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
	205,50,	/* origin XY of hit box relative to window TopLeft */
	90,13,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY,	/* activation flags */
	BOOLGADGET,	/* gadget type flags */
	NULL,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	&IText1,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	NULL,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

struct IntuiText IText2 = {
	3,0,JAM1,	/* front and back text pens, drawmode and fill byte */
	15,3,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"CSSR",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct Gadget CSSR = {
	&Select,	/* next gadget */
	58,70,	/* origin XY of hit box relative to window TopLeft */
	67,13,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY,	/* activation flags */
	BOOLGADGET,	/* gadget type flags */
	NULL,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	&IText2,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	NULL,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

struct IntuiText IText3 = {
	3,0,JAM1,	/* front and back text pens, drawmode and fill byte */
	21,3,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"PDB",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct Gadget PDB = {
	&CSSR,	/* next gadget */
	58,50,	/* origin XY of hit box relative to window TopLeft */
	67,13,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY,	/* activation flags */
	BOOLGADGET,	/* gadget type flags */
	NULL,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	&IText3,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	NULL,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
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
	254,100,	/* origin XY of hit box relative to window TopLeft */
	84,32,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY,	/* activation flags */
	BOOLGADGET,	/* gadget type flags */
	NULL,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	&IText4,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	NULL,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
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
	140,100,	/* origin XY of hit box relative to window TopLeft */
	84,32,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY,	/* activation flags */
	BOOLGADGET,	/* gadget type flags */
	NULL,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	&IText5,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	NULL,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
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
	25,100,	/* origin XY of hit box relative to window TopLeft */
	84,32,	/* hit box width and height */
	NULL,	/* gadget flags */
	RELVERIFY,	/* activation flags */
	BOOLGADGET,	/* gadget type flags */
	NULL,	/* gadget border or image to be rendered */
	NULL,	/* alternate imagery for selection */
	&IText6,	/* first IntuiText structure */
	NULL,	/* gadget mutual-exclude long word */
	NULL,	/* SpecialInfo structure */
	NULL,	/* user-definable data */
	NULL	/* pointer to user-definable data */
};

#define GadgetList1 OK

struct IntuiText IText8 = {
	1,0,JAM1,	/* front and back text pens, drawmode and fill byte */
	202,35,	/* XY origin relative to container TopLeft */
	NULL,	/* font pointer or NULL for default */
	"Convert File",	/* pointer to text */
	NULL	/* next IntuiText structure */
};

struct IntuiText IText7 = {
	1,0,JAM1,	/* front and back text pens, drawmode and fill byte */
	28,35,	/* XY origin relative to container TopLeft */
	&TOPAZ80,	/* font pointer or NULL for default */
	"Create File Type",	/* pointer to text */
	&IText8	/* next IntuiText structure */
};

#define IntuiTextList1 IText7

struct NewWindow NewWindowStructure1 = {
	0,0,	/* window XY origin relative to TopLeft of screen */
	369,148,	/* window width and height */
	0,1,	/* detail and block pens */
	CLOSEWINDOW,	/* IDCMP flags */
	WINDOWDRAG+ACTIVATE+NOCAREREFRESH,	/* other window flags */
	&OK,	/* first gadget in gadget list */
	NULL,	/* custom CHECKMARK imagery */
	"PDB/CSSR File Creation Utility",	/* window title */
	NULL,	/* custom screen pointer */
	NULL,	/* custom bitmap */
	5,5,	/* minimum width and height */
	-1,-1,	/* maximum width and height */
	WBENCHSCREEN	/* destination screen type */
};


/* end of PowerWindows source generation */
