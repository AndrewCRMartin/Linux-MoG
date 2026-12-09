/************************************************************************/
#include "includes.h"
#include "mog.h"
#include "protos.h"

/************************************************************************/
/* prototypes
*/
void HandleEvent(APTR object);

/************************************************************************/
UBYTE UNDOBUFFER[80];

struct TextAttr TOPAZ80 = {
   (STRPTR)"topaz.font",
   TOPAZ_EIGHTY,0,0
};
struct IntuiText IText1 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Run CPK",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem MenuItem2 = {
   NULL,   /* next MenuItem structure */
   0,8,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   112,8,   /* hit box width and height */
   ITEMTEXT+COMMSEQ+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText1,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   'F',   /* alternate command-key */
   NULL,   /* SubItem list */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct IntuiText IText2 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "CPK Setup",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem MenuItem1 = {
   &MenuItem2,   /* next MenuItem structure */
   0,0,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   112,8,   /* hit box width and height */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText2,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   NULL,   /* alternate command-key */
   NULL,   /* SubItem list */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct Menu Menu6 = {
   NULL,   /* next Menu structure */
   350,0,   /* XY origin of Menu hit box relative to screen TopLeft */
   87,0,   /* Menu hit box width and height */
   MENUENABLED,   /* Menu flags */
   "Space Fill",   /* text of Menu name */
   &MenuItem1   /* MenuItem linked list pointer */
};

struct IntuiText IText3 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Load Palette",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem MenuItem7 = {
   NULL,   /* next MenuItem structure */
   0,32,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   168,8,   /* hit box width and height */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText3,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   NULL,   /* alternate command-key */
   NULL,   /* SubItem list */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct IntuiText IText4 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Save Palette",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem MenuItem6 = {
   &MenuItem7,   /* next MenuItem structure */
   0,24,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   168,8,   /* hit box width and height */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText4,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   NULL,   /* alternate command-key */
   NULL,   /* SubItem list */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct IntuiText IText5 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Set Palette",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem MenuItem5 = {
   &MenuItem6,   /* next MenuItem structure */
   0,16,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   168,8,   /* hit box width and height */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText5,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   NULL,   /* alternate command-key */
   NULL,   /* SubItem list */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct IntuiText IText6 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Read Colour File",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem MenuItem4 = {
   &MenuItem5,   /* next MenuItem structure */
   0,8,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   168,8,   /* hit box width and height */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText6,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   NULL,   /* alternate command-key */
   NULL,   /* SubItem list */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct IntuiText IText7 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Set Colours",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem MenuItem3 = {
   &MenuItem4,   /* next MenuItem structure */
   0,0,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   168,8,   /* hit box width and height */
   ITEMTEXT+COMMSEQ+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText7,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   'C',   /* alternate command-key */
   NULL,   /* SubItem list */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct Menu Menu5 = {
   &Menu6,   /* next Menu structure */
   288,0,   /* XY origin of Menu hit box relative to screen TopLeft */
   55,0,   /* Menu hit box width and height */
   MENUENABLED,   /* Menu flags */
   "Colour",   /* text of Menu name */
   &MenuItem3   /* MenuItem linked list pointer */
};

struct IntuiText IText8 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   19,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Change Label",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem MenuItem14 = {
   NULL,   /* next MenuItem structure */
   0,48,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   163,8,   /* hit box width and height */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText8,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   NULL,   /* alternate command-key */
   NULL,   /* SubItem list */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct IntuiText IText9 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   19,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Kill Unlinked",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem MenuItem13 = {
   &MenuItem14,   /* next MenuItem structure */
   0,40,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   163,8,   /* hit box width and height */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText9,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   NULL,   /* alternate command-key */
   NULL,   /* SubItem list */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct IntuiText IText10 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   19,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Set View",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem MenuItem12 = {
   &MenuItem13,   /* next MenuItem structure */
   0,32,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   163,8,   /* hit box width and height */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText10,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   NULL,   /* alternate command-key */
   NULL,   /* SubItem list */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct IntuiText IText11 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   19,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Break Bond",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem MenuItem11 = {
   &MenuItem12,   /* next MenuItem structure */
   0,24,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   163,8,   /* hit box width and height */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText11,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   NULL,   /* alternate command-key */
   NULL,   /* SubItem list */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct IntuiText IText12 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   19,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Make Bond",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem MenuItem10 = {
   &MenuItem11,   /* next MenuItem structure */
   0,16,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   163,8,   /* hit box width and height */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText12,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   NULL,   /* alternate command-key */
   NULL,   /* SubItem list */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct IntuiText IText13 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   19,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Move Group",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem MenuItem9 = {
   &MenuItem10,   /* next MenuItem structure */
   0,8,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   163,8,   /* hit box width and height */
   CHECKIT+ITEMTEXT+COMMSEQ+MENUTOGGLE+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText13,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   'M',   /* alternate command-key */
   NULL,   /* SubItem list */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct IntuiText IText14 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   19,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Torsion",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem MenuItem8 = {
   &MenuItem9,   /* next MenuItem structure */
   0,0,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   163,8,   /* hit box width and height */
   CHECKIT+ITEMTEXT+MENUTOGGLE+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText14,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   NULL,   /* alternate command-key */
   NULL,   /* SubItem list */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct Menu Menu4 = {
   &Menu5,   /* next Menu structure */
   226,0,   /* XY origin of Menu hit box relative to screen TopLeft */
   55,0,   /* Menu hit box width and height */
   MENUENABLED,   /* Menu flags */
   "Modify",   /* text of Menu name */
   &MenuItem8   /* MenuItem linked list pointer */
};

struct IntuiText IText15 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "View",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem MenuItem18 = {
   NULL,   /* next MenuItem structure */
   0,24,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   104,8,   /* hit box width and height */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText15,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   NULL,   /* alternate command-key */
   NULL,   /* SubItem list */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct IntuiText IText16 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Torsion",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem MenuItem17 = {
   &MenuItem18,   /* next MenuItem structure */
   0,16,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   104,8,   /* hit box width and height */
   ITEMTEXT+COMMSEQ+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText16,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   'T',   /* alternate command-key */
   NULL,   /* SubItem list */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct IntuiText IText17 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Angle",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem MenuItem16 = {
   &MenuItem17,   /* next MenuItem structure */
   0,8,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   104,8,   /* hit box width and height */
   ITEMTEXT+COMMSEQ+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText17,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   'A',   /* alternate command-key */
   NULL,   /* SubItem list */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct IntuiText IText18 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Distance",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem MenuItem15 = {
   &MenuItem16,   /* next MenuItem structure */
   0,0,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   104,8,   /* hit box width and height */
   ITEMTEXT+COMMSEQ+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText18,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   'D',   /* alternate command-key */
   NULL,   /* SubItem list */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct Menu Menu3 = {
   &Menu4,   /* next Menu structure */
   140,0,   /* XY origin of Menu hit box relative to screen TopLeft */
   79,0,   /* Menu hit box width and height */
   MENUENABLED,   /* Menu flags */
   "Calculate",   /* text of Menu name */
   &MenuItem15   /* MenuItem linked list pointer */
};

struct IntuiText IText19 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   19,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Centre on atom",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem MenuItem23 = {
   NULL,   /* next MenuItem structure */
   0,32,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   171,8,   /* hit box width and height */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText19,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   NULL,   /* alternate command-key */
   NULL,   /* SubItem list */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct IntuiText IText20 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   19,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Screen To Back",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem MenuItem22 = {
   &MenuItem23,   /* next MenuItem structure */
   0,24,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   171,8,   /* hit box width and height */
   ITEMTEXT+COMMSEQ+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText20,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   'B',   /* alternate command-key */
   NULL,   /* SubItem list */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct IntuiText IText21 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   19,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Step Size",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem MenuItem21 = {
   &MenuItem22,   /* next MenuItem structure */
   0,16,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   171,8,   /* hit box width and height */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText21,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   NULL,   /* alternate command-key */
   NULL,   /* SubItem list */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct IntuiText IText22 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   19,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Depth Cue",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem MenuItem20 = {
   &MenuItem21,   /* next MenuItem structure */
   0,8,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   171,8,   /* hit box width and height */
   CHECKIT+ITEMTEXT+MENUTOGGLE+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText22,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   NULL,   /* alternate command-key */
   NULL,   /* SubItem list */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct IntuiText IText23 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   19,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Off",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem SubItem3 = {
   NULL,   /* next SubItem structure */
   105,15,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   147,8,   /* hit box width and height */
   ITEMTEXT+COMMSEQ+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText23,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   'L',   /* alternate command-key */
   NULL,   /* no SubItem list for SubItems */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct IntuiText IText24 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   19,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "All Atoms",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem SubItem2 = {
   &SubItem3,   /* next SubItem structure */
   105,7,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   147,8,   /* hit box width and height */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText24,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   NULL,   /* alternate command-key */
   NULL,   /* no SubItem list for SubItems */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct IntuiText IText25 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   19,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Show Coordinates",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem SubItem1 = {
   &SubItem2,   /* next SubItem structure */
   105,-1,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   147,8,   /* hit box width and height */
   CHECKIT+ITEMTEXT+MENUTOGGLE+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText25,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   NULL,   /* alternate command-key */
   NULL,   /* no SubItem list for SubItems */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct IntuiText IText26 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   19,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Labels",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem MenuItem19 = {
   &MenuItem20,   /* next MenuItem structure */
   0,0,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   171,8,   /* hit box width and height */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText26,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   NULL,   /* alternate command-key */
   &SubItem1,   /* SubItem list */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct Menu Menu2 = {
   &Menu3,   /* next Menu structure */
   70,0,   /* XY origin of Menu hit box relative to screen TopLeft */
   63,0,   /* Menu hit box width and height */
   MENUENABLED,   /* Menu flags */
   "Display",   /* text of Menu name */
   &MenuItem19   /* MenuItem linked list pointer */
};

struct IntuiText IText27 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Quit",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem MenuItem35 = {
   NULL,   /* next MenuItem structure */
   0,88,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   136,8,   /* hit box width and height */
   ITEMTEXT+COMMSEQ+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText27,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   'Q',   /* alternate command-key */
   NULL,   /* SubItem list */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct IntuiText IText28 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "User",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem MenuItem34 = {
   &MenuItem35,   /* next MenuItem structure */
   0,80,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   136,8,   /* hit box width and height */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText28,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   NULL,   /* alternate command-key */
   NULL,   /* SubItem list */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct IntuiText IText29 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "About",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem MenuItem33 = {
   &MenuItem34,   /* next MenuItem structure */
   0,72,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   136,8,   /* hit box width and height */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText29,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   NULL,   /* alternate command-key */
   NULL,   /* SubItem list */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct IntuiText IText30 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Write",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem SubItem5 = {
   NULL,   /* next SubItem structure */
   121,7,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   80,8,   /* hit box width and height */
   ITEMTEXT+COMMSEQ+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText30,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   'W',   /* alternate command-key */
   NULL,   /* no SubItem list for SubItems */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct IntuiText IText31 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Read",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem SubItem4 = {
   &SubItem5,   /* next SubItem structure */
   121,-1,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   80,8,   /* hit box width and height */
   ITEMTEXT+COMMSEQ+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText31,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   'R',   /* alternate command-key */
   NULL,   /* no SubItem list for SubItems */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct IntuiText IText32 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Defaults",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem MenuItem32 = {
   &MenuItem33,   /* next MenuItem structure */
   0,64,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   136,8,   /* hit box width and height */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText32,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   NULL,   /* alternate command-key */
   &SubItem4,   /* SubItem list */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct IntuiText IText33 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Convert",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem MenuItem31 = {
   &MenuItem32,   /* next MenuItem structure */
   0,56,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   136,8,   /* hit box width and height */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText33,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   NULL,   /* alternate command-key */
   NULL,   /* SubItem list */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct IntuiText IText34 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Set Convert",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem MenuItem30 = {
   &MenuItem31,   /* next MenuItem structure */
   0,48,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   136,8,   /* hit box width and height */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText34,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   NULL,   /* alternate command-key */
   NULL,   /* SubItem list */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct IntuiText IText35 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Paper",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem MenuItem29 = {
   &MenuItem30,   /* next MenuItem structure */
   0,40,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   136,8,   /* hit box width and height */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText35,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   NULL,   /* alternate command-key */
   NULL,   /* SubItem list */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct IntuiText IText36 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "HPGL",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem SubItem8 = {
   NULL,   /* next SubItem structure */
   121,15,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   120,8,   /* hit box width and height */
   ITEMTEXT+COMMSEQ+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText36,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   'G',   /* alternate command-key */
   NULL,   /* no SubItem list for SubItems */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct IntuiText IText37 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "PostScript",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem SubItem7 = {
   &SubItem8,   /* next SubItem structure */
   121,7,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   120,8,   /* hit box width and height */
   ITEMTEXT+COMMSEQ+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText37,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   'P',   /* alternate command-key */
   NULL,   /* no SubItem list for SubItems */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct IntuiText IText38 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "IFF",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem SubItem6 = {
   &SubItem7,   /* next SubItem structure */
   121,-1,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   120,8,   /* hit box width and height */
   ITEMTEXT+COMMSEQ+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText38,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   'I',   /* alternate command-key */
   NULL,   /* no SubItem list for SubItems */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct IntuiText IText39 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Plot",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem MenuItem28 = {
   &MenuItem29,   /* next MenuItem structure */
   0,32,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   136,8,   /* hit box width and height */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText39,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   NULL,   /* alternate command-key */
   &SubItem6,   /* SubItem list */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct IntuiText IText40 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Save As",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem MenuItem27 = {
   &MenuItem28,   /* next MenuItem structure */
   0,24,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   136,8,   /* hit box width and height */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText40,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   NULL,   /* alternate command-key */
   NULL,   /* SubItem list */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct IntuiText IText41 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Save",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem MenuItem26 = {
   &MenuItem27,   /* next MenuItem structure */
   0,16,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   136,8,   /* hit box width and height */
   ITEMTEXT+COMMSEQ+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText41,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   'S',   /* alternate command-key */
   NULL,   /* SubItem list */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct IntuiText IText42 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Add Fragment",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem MenuItem25 = {
   &MenuItem26,   /* next MenuItem structure */
   0,8,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   136,8,   /* hit box width and height */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText42,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   NULL,   /* alternate command-key */
   NULL,   /* SubItem list */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct IntuiText IText43 = {
   3,1,COMPLEMENT,   /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Open",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct MenuItem MenuItem24 = {
   &MenuItem25,   /* next MenuItem structure */
   0,0,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   136,8,   /* hit box width and height */
   ITEMTEXT+COMMSEQ+ITEMENABLED+HIGHCOMP,   /* Item flags */
   0,   /* each bit mutually-excludes a same-level Item */
   (APTR)&IText43,   /* Item render  (IntuiText or Image or NULL) */
   NULL,   /* Select render */
   'O',   /* alternate command-key */
   NULL,   /* SubItem list */
   MENUNULL   /* filled in by Intuition for drag selections */
};

struct Menu Menu1 = {
   &Menu2,   /* next Menu structure */
   0,0,   /* XY origin of Menu hit box relative to screen TopLeft */
   63,0,   /* Menu hit box width and height */
   MENUENABLED,   /* Menu flags */
   "Project",   /* text of Menu name */
   &MenuItem24   /* MenuItem linked list pointer */
};

#define MenuList1 Menu1

struct NewWindow NewWindowStructure1 = {
   0,0,   /* window XY origin relative to TopLeft of screen */
   600,200,   /* window width and height */
   0,1,   /* detail and block pens */
   MOUSEBUTTONS+MENUPICK+REQCLEAR,   /* IDCMP flags */
   WINDOWSIZING+SIMPLE_REFRESH+BACKDROP+ACTIVATE+NOCAREREFRESH,   /* other window flags */
   NULL,   /* first gadget in gadget list */
   NULL,   /* custom CHECKMARK imagery */
   NULL,   /* window title */
   NULL,   /* custom screen pointer */
   NULL,   /* custom bitmap */
   5,5,   /* minimum width and height */
   (USHORT)-1,(USHORT)-1,   /* maximum width and height */
   WBENCHSCREEN   /* destination screen type */
};

SHORT SetConvertBorderVectors1[] = {
   0,0,
   60,0,
   60,21,
   0,21,
   0,0
};
struct Border SetConvertBorder1 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   SetConvertBorderVectors1,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct IntuiText SetConvertIText44 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   6,6,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "CANCEL",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct Gadget SetConvertCANCEL = {
   NULL,   /* next gadget */
   226,128,   /* origin XY of hit box relative to window TopLeft */
   59,20,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+ENDGADGET,   /* activation flags */
   BOOLGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&SetConvertBorder1,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   &SetConvertIText44,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

SHORT SetConvertBorderVectors2[] = {
   0,0,
   60,0,
   60,21,
   0,21,
   0,0
};
struct Border SetConvertBorder2 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   SetConvertBorderVectors2,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct IntuiText SetConvertIText45 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   21,7,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "OK",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct Gadget SetConvertOK = {
   &SetConvertCANCEL,   /* next gadget */
   26,128,   /* origin XY of hit box relative to window TopLeft */
   59,20,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+ENDGADGET,   /* activation flags */
   BOOLGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&SetConvertBorder2,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   &SetConvertIText45,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

UBYTE SetConvertSetConvertStrSIBuff[80];
struct StringInfo SetConvertSetConvertStrSInfo = {
   SetConvertSetConvertStrSIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   80,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT SetConvertBorderVectors3[] = {
   0,0,
   201,0,
   201,9,
   0,9,
   0,0
};
struct Border SetConvertBorder3 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   SetConvertBorderVectors3,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget SetConvertStr = {
   &SetConvertOK,   /* next gadget */
   57,93,   /* origin XY of hit box relative to window TopLeft */
   200,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+ENDGADGET+STRINGCENTER,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&SetConvertBorder3,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&SetConvertSetConvertStrSInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

#define SetConvertGadgetList2 SetConvertStr

struct IntuiText SetConvertIText48 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   104,62,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "to MoG format:",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct IntuiText SetConvertIText47 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   47,47,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Enter the command to convert",   /* pointer to text */
   &SetConvertIText48   /* next IntuiText structure */
};

struct TextAttr TOPAZ60 = {
   (STRPTR)"topaz.font",
   TOPAZ_SIXTY,0,0
};
struct IntuiText SetConvertIText46 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   49,18,   /* XY origin relative to container TopLeft */
   &TOPAZ60,   /* font pointer or NULL for default */
   "Set Conversion Command",   /* pointer to text */
   &SetConvertIText47   /* next IntuiText structure */
};

#define SetConvertIntuiTextList2 SetConvertIText46

struct Requester SetConvertRequesterStructure2 = {
   NULL,   /* previous requester (filled in by Intuition) */
   50,0,   /* requester XY origin relative to TopLeft of window */
   310,169,   /* requester width and height */
   0,0,   /* relative to these mouse offsets if POINTREL is set */
   &SetConvertGadgetList2,   /* gadget list */
   NULL,   /* box's border */
   &SetConvertIntuiTextList2,   /* requester text */
   NULL,   /* requester flags */
   14,   /* back-plane fill pen */
   NULL,   /* leave these alone */
   NULL,   /* custom bitmap if PREDRAWN is set */
   NULL   /* leave this alone */
};

SHORT AboutBorderVectors4[] = {
   0,0,
   60,0,
   60,21,
   0,21,
   0,0
};
struct Border AboutBorder4 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   AboutBorderVectors4,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct IntuiText AboutIText49 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   21,7,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "OK",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct Gadget AboutOK = {
   NULL,   /* next gadget */
   15,163,   /* origin XY of hit box relative to window TopLeft */
   59,20,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+ENDGADGET,   /* activation flags */
   BOOLGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&AboutBorder4,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   &AboutIText49,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

#define AboutGadgetList3 AboutOK

struct IntuiText AboutIText60 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   40,140,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "unaltered and intact.",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct IntuiText AboutIText59 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   23,130,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "all files are distributed",   /* pointer to text */
   &AboutIText60   /* next IntuiText structure */
};

struct IntuiText AboutIText58 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   4,120,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "freely distributable providing",   /* pointer to text */
   &AboutIText59   /* next IntuiText structure */
};

struct IntuiText AboutIText57 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   32,110,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "version of MoG which is",   /* pointer to text */
   &AboutIText58   /* next IntuiText structure */
};

struct IntuiText AboutIText56 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   32,101,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "This is a demonstration",   /* pointer to text */
   &AboutIText57   /* next IntuiText structure */
};

struct IntuiText AboutIText55 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   64,84,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "V1.08Demo",   /* pointer to text */
   &AboutIText56   /* next IntuiText structure */
};

struct IntuiText AboutIText54 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   143,84,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "© 1993",   /* pointer to text */
   &AboutIText55   /* next IntuiText structure */
};

struct IntuiText AboutIText53 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   64,65,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "SciTech Software",   /* pointer to text */
   &AboutIText54   /* next IntuiText structure */
};

struct IntuiText AboutIText52 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   74,49,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "for the Amiga",   /* pointer to text */
   &AboutIText53   /* next IntuiText structure */
};

struct IntuiText AboutIText51 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   55,39,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Molecular Graphics",   /* pointer to text */
   &AboutIText52   /* next IntuiText structure */
};

struct IntuiText AboutIText50 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   107,16,   /* XY origin relative to container TopLeft */
   &TOPAZ60,   /* font pointer or NULL for default */
   "MoG",   /* pointer to text */
   &AboutIText51   /* next IntuiText structure */
};

#define AboutIntuiTextList3 AboutIText50

struct Requester AboutRequesterStructure3 = {
   NULL,   /* previous requester (filled in by Intuition) */
   25,0,   /* requester XY origin relative to TopLeft of window */
   250,196,   /* requester width and height */
   0,0,   /* relative to these mouse offsets if POINTREL is set */
   &AboutGadgetList3,   /* gadget list */
   NULL,   /* box's border */
   &AboutIntuiTextList3,   /* requester text */
   NULL,   /* requester flags */
   14,   /* back-plane fill pen */
   NULL,   /* leave these alone */
   NULL,   /* custom bitmap if PREDRAWN is set */
   NULL   /* leave this alone */
};

UBYTE SetStepSetStepMagnifySIBuff[20];
struct StringInfo SetStepSetStepMagnifySInfo = {
   SetStepSetStepMagnifySIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   20,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT SetStepBorderVectors5[] = {
   0,0,
   49,0,
   49,9,
   0,9,
   0,0
};
struct Border SetStepBorder5 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   SetStepBorderVectors5,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget SetStepMagnify = {
   NULL,   /* next gadget */
   125,115,   /* origin XY of hit box relative to window TopLeft */
   48,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+ENDGADGET+STRINGCENTER,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&SetStepBorder5,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&SetStepSetStepMagnifySInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

UBYTE SetStepSetStepTranslateSIBuff[20];
struct StringInfo SetStepSetStepTranslateSInfo = {
   SetStepSetStepTranslateSIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   20,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT SetStepBorderVectors6[] = {
   0,0,
   49,0,
   49,9,
   0,9,
   0,0
};
struct Border SetStepBorder6 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   SetStepBorderVectors6,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget SetStepTranslate = {
   &SetStepMagnify,   /* next gadget */
   125,95,   /* origin XY of hit box relative to window TopLeft */
   48,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+ENDGADGET+STRINGCENTER,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&SetStepBorder6,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&SetStepSetStepTranslateSInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

UBYTE SetStepSetStepRotateSIBuff[20];
struct StringInfo SetStepSetStepRotateSInfo = {
   SetStepSetStepRotateSIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   20,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT SetStepBorderVectors7[] = {
   0,0,
   49,0,
   49,9,
   0,9,
   0,0
};
struct Border SetStepBorder7 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   SetStepBorderVectors7,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget SetStepRotate = {
   &SetStepTranslate,   /* next gadget */
   125,75,   /* origin XY of hit box relative to window TopLeft */
   48,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+ENDGADGET+STRINGCENTER,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&SetStepBorder7,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&SetStepSetStepRotateSInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

SHORT SetStepBorderVectors8[] = {
   0,0,
   60,0,
   60,21,
   0,21,
   0,0
};
struct Border SetStepBorder8 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   SetStepBorderVectors8,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct IntuiText SetStepIText61 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   6,6,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "CANCEL",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct Gadget SetStepCANCEL = {
   &SetStepRotate,   /* next gadget */
   230,162,   /* origin XY of hit box relative to window TopLeft */
   59,20,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+ENDGADGET,   /* activation flags */
   BOOLGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&SetStepBorder8,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   &SetStepIText61,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

SHORT SetStepBorderVectors9[] = {
   0,0,
   60,0,
   60,21,
   0,21,
   0,0
};
struct Border SetStepBorder9 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   SetStepBorderVectors9,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct IntuiText SetStepIText62 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   21,6,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "OK",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct Gadget SetStepOK = {
   &SetStepCANCEL,   /* next gadget */
   19,162,   /* origin XY of hit box relative to window TopLeft */
   59,20,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+ENDGADGET,   /* activation flags */
   BOOLGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&SetStepBorder9,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   &SetStepIText62,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

#define SetStepGadgetList4 SetStepOK

struct IntuiText SetStepIText70 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   185,115,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "X",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct IntuiText SetStepIText69 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   185,95,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "units",   /* pointer to text */
   &SetStepIText70   /* next IntuiText structure */
};

struct IntuiText SetStepIText68 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   185,75,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "degrees",   /* pointer to text */
   &SetStepIText69   /* next IntuiText structure */
};

struct IntuiText SetStepIText67 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   49,115,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Magnify:",   /* pointer to text */
   &SetStepIText68   /* next IntuiText structure */
};

struct IntuiText SetStepIText66 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   33,95,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Translate:",   /* pointer to text */
   &SetStepIText67   /* next IntuiText structure */
};

struct IntuiText SetStepIText65 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   57,75,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Rotate:",   /* pointer to text */
   &SetStepIText66   /* next IntuiText structure */
};

struct IntuiText SetStepIText64 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   10,47,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Enter step sizes for transformations",   /* pointer to text */
   &SetStepIText65   /* next IntuiText structure */
};

struct IntuiText SetStepIText63 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   80,20,   /* XY origin relative to container TopLeft */
   &TOPAZ60,   /* font pointer or NULL for default */
   "Set Step Sizes",   /* pointer to text */
   &SetStepIText64   /* next IntuiText structure */
};

#define SetStepIntuiTextList4 SetStepIText63

struct Requester SetStepRequesterStructure4 = {
   NULL,   /* previous requester (filled in by Intuition) */
   50,0,   /* requester XY origin relative to TopLeft of window */
   310,190,   /* requester width and height */
   0,0,   /* relative to these mouse offsets if POINTREL is set */
   &SetStepGadgetList4,   /* gadget list */
   NULL,   /* box's border */
   &SetStepIntuiTextList4,   /* requester text */
   NULL,   /* requester flags */
   14,   /* back-plane fill pen */
   NULL,   /* leave these alone */
   NULL,   /* custom bitmap if PREDRAWN is set */
   NULL   /* leave this alone */
};

UBYTE SetViewSetView3_3SIBuff[20];
struct StringInfo SetViewSetView3_3SInfo = {
   SetViewSetView3_3SIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   20,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT SetViewBorderVectors10[] = {
   0,0,
   49,0,
   49,9,
   0,9,
   0,0
};
struct Border SetViewBorder10 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   SetViewBorderVectors10,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget SetView3_3 = {
   NULL,   /* next gadget */
   195,115,   /* origin XY of hit box relative to window TopLeft */
   48,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+STRINGCENTER,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&SetViewBorder10,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&SetViewSetView3_3SInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

UBYTE SetViewSetView3_2SIBuff[20];
struct StringInfo SetViewSetView3_2SInfo = {
   SetViewSetView3_2SIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   20,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT SetViewBorderVectors11[] = {
   0,0,
   49,0,
   49,9,
   0,9,
   0,0
};
struct Border SetViewBorder11 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   SetViewBorderVectors11,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget SetView3_2 = {
   &SetView3_3,   /* next gadget */
   195,95,   /* origin XY of hit box relative to window TopLeft */
   48,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+STRINGCENTER,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&SetViewBorder11,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&SetViewSetView3_2SInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

UBYTE SetViewSetView3_1SIBuff[20];
struct StringInfo SetViewSetView3_1SInfo = {
   SetViewSetView3_1SIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   20,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT SetViewBorderVectors12[] = {
   0,0,
   49,0,
   49,9,
   0,9,
   0,0
};
struct Border SetViewBorder12 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   SetViewBorderVectors12,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget SetView3_1 = {
   &SetView3_2,   /* next gadget */
   195,75,   /* origin XY of hit box relative to window TopLeft */
   48,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+STRINGCENTER,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&SetViewBorder12,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&SetViewSetView3_1SInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

UBYTE SetViewSetView2_3SIBuff[20];
struct StringInfo SetViewSetView2_3SInfo = {
   SetViewSetView2_3SIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   20,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT SetViewBorderVectors13[] = {
   0,0,
   49,0,
   49,9,
   0,9,
   0,0
};
struct Border SetViewBorder13 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   SetViewBorderVectors13,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget SetView2_3 = {
   &SetView3_1,   /* next gadget */
   125,115,   /* origin XY of hit box relative to window TopLeft */
   48,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+STRINGCENTER,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&SetViewBorder13,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&SetViewSetView2_3SInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

UBYTE SetViewSetView2_2SIBuff[20];
struct StringInfo SetViewSetView2_2SInfo = {
   SetViewSetView2_2SIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   20,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT SetViewBorderVectors14[] = {
   0,0,
   49,0,
   49,9,
   0,9,
   0,0
};
struct Border SetViewBorder14 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   SetViewBorderVectors14,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget SetView2_2 = {
   &SetView2_3,   /* next gadget */
   125,95,   /* origin XY of hit box relative to window TopLeft */
   48,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+STRINGCENTER,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&SetViewBorder14,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&SetViewSetView2_2SInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

UBYTE SetViewSetView2_1SIBuff[20];
struct StringInfo SetViewSetView2_1SInfo = {
   SetViewSetView2_1SIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   20,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT SetViewBorderVectors15[] = {
   0,0,
   49,0,
   49,9,
   0,9,
   0,0
};
struct Border SetViewBorder15 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   SetViewBorderVectors15,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget SetView2_1 = {
   &SetView2_2,   /* next gadget */
   125,75,   /* origin XY of hit box relative to window TopLeft */
   48,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+STRINGCENTER,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&SetViewBorder15,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&SetViewSetView2_1SInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

UBYTE SetViewSetView1_3SIBuff[20];
struct StringInfo SetViewSetView1_3SInfo = {
   SetViewSetView1_3SIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   20,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT SetViewBorderVectors16[] = {
   0,0,
   49,0,
   49,9,
   0,9,
   0,0
};
struct Border SetViewBorder16 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   SetViewBorderVectors16,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget SetView1_3 = {
   &SetView2_1,   /* next gadget */
   55,115,   /* origin XY of hit box relative to window TopLeft */
   48,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+STRINGCENTER,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&SetViewBorder16,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&SetViewSetView1_3SInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

UBYTE SetViewSetView1_2SIBuff[20];
struct StringInfo SetViewSetView1_2SInfo = {
   SetViewSetView1_2SIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   20,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT SetViewBorderVectors17[] = {
   0,0,
   49,0,
   49,9,
   0,9,
   0,0
};
struct Border SetViewBorder17 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   SetViewBorderVectors17,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget SetView1_2 = {
   &SetView1_3,   /* next gadget */
   55,95,   /* origin XY of hit box relative to window TopLeft */
   48,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+STRINGCENTER,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&SetViewBorder17,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&SetViewSetView1_2SInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

UBYTE SetViewSetView1_1SIBuff[20];
struct StringInfo SetViewSetView1_1SInfo = {
   SetViewSetView1_1SIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   20,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT SetViewBorderVectors18[] = {
   0,0,
   49,0,
   49,9,
   0,9,
   0,0
};
struct Border SetViewBorder18 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   SetViewBorderVectors18,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget SetView1_1 = {
   &SetView1_2,   /* next gadget */
   55,75,   /* origin XY of hit box relative to window TopLeft */
   48,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+STRINGCENTER,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&SetViewBorder18,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&SetViewSetView1_1SInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

SHORT SetViewBorderVectors19[] = {
   0,0,
   60,0,
   60,21,
   0,21,
   0,0
};
struct Border SetViewBorder19 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   SetViewBorderVectors19,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct IntuiText SetViewIText71 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   5,6,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "CANCEL",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct Gadget SetViewCANCEL = {
   &SetView1_1,   /* next gadget */
   221,157,   /* origin XY of hit box relative to window TopLeft */
   59,20,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+ENDGADGET,   /* activation flags */
   BOOLGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&SetViewBorder19,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   &SetViewIText71,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

SHORT SetViewBorderVectors20[] = {
   0,0,
   60,0,
   60,21,
   0,21,
   0,0
};
struct Border SetViewBorder20 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   SetViewBorderVectors20,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct IntuiText SetViewIText72 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   21,6,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "OK",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct Gadget SetViewOK = {
   &SetViewCANCEL,   /* next gadget */
   28,157,   /* origin XY of hit box relative to window TopLeft */
   59,20,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+ENDGADGET,   /* activation flags */
   BOOLGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&SetViewBorder20,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   &SetViewIText72,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

#define SetViewGadgetList5 SetViewOK

struct IntuiText SetViewIText75 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   53,54,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "for the view you require.",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct IntuiText SetViewIText74 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   53,43,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Enter the rotation matrix",   /* pointer to text */
   &SetViewIText75   /* next IntuiText structure */
};

struct IntuiText SetViewIText73 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   107,20,   /* XY origin relative to container TopLeft */
   &TOPAZ60,   /* font pointer or NULL for default */
   "Set View",   /* pointer to text */
   &SetViewIText74   /* next IntuiText structure */
};

#define SetViewIntuiTextList5 SetViewIText73

struct Requester SetViewRequesterStructure5 = {
   NULL,   /* previous requester (filled in by Intuition) */
   50,0,   /* requester XY origin relative to TopLeft of window */
   310,190,   /* requester width and height */
   0,0,   /* relative to these mouse offsets if POINTREL is set */
   &SetViewGadgetList5,   /* gadget list */
   NULL,   /* box's border */
   &SetViewIntuiTextList5,   /* requester text */
   NULL,   /* requester flags */
   14,   /* back-plane fill pen */
   NULL,   /* leave these alone */
   NULL,   /* custom bitmap if PREDRAWN is set */
   NULL   /* leave this alone */
};

SHORT PaperBorderVectors21[] = {
   0,0,
   61,0,
   61,22,
   0,22,
   0,0
};
struct Border PaperBorder21 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   1,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   PaperBorderVectors21,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct IntuiText PaperIText76 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   2,7,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Outline",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct Gadget PaperOutline = {
   NULL,   /* next gadget */
   69,140,   /* origin XY of hit box relative to window TopLeft */
   60,21,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+TOGGLESELECT,   /* activation flags */
   BOOLGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&PaperBorder21,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   &PaperIText76,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

UBYTE PaperPaperYOffsetSIBuff[20];
struct StringInfo PaperPaperYOffsetSInfo = {
   PaperPaperYOffsetSIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   20,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT PaperBorderVectors22[] = {
   0,0,
   57,0,
   57,9,
   0,9,
   0,0
};
struct Border PaperBorder22 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   PaperBorderVectors22,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget PaperYOffset = {
   &PaperOutline,   /* next gadget */
   125,91,   /* origin XY of hit box relative to window TopLeft */
   56,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+STRINGCENTER,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&PaperBorder22,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&PaperPaperYOffsetSInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

UBYTE PaperPaperXOffsetSIBuff[20];
struct StringInfo PaperPaperXOffsetSInfo = {
   PaperPaperXOffsetSIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   20,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT PaperBorderVectors23[] = {
   0,0,
   57,0,
   57,9,
   0,9,
   0,0
};
struct Border PaperBorder23 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   PaperBorderVectors23,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget PaperXOffset = {
   &PaperYOffset,   /* next gadget */
   35,91,   /* origin XY of hit box relative to window TopLeft */
   56,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+STRINGCENTER,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&PaperBorder23,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&PaperPaperXOffsetSInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

SHORT PaperBorderVectors24[] = {
   0,0,
   61,0,
   61,21,
   0,21,
   0,0
};
struct Border PaperBorder24 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   PaperBorderVectors24,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct IntuiText PaperIText77 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   7,6,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "CANCEL",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct Gadget PaperCANCEL = {
   &PaperXOffset,   /* next gadget */
   120,170,   /* origin XY of hit box relative to window TopLeft */
   60,20,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+ENDGADGET,   /* activation flags */
   BOOLGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&PaperBorder24,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   &PaperIText77,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

SHORT PaperBorderVectors25[] = {
   0,0,
   61,0,
   61,21,
   0,21,
   0,0
};
struct Border PaperBorder25 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   PaperBorderVectors25,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct IntuiText PaperIText78 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   21,6,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "OK",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct Gadget PaperOK = {
   &PaperCANCEL,   /* next gadget */
   17,170,   /* origin XY of hit box relative to window TopLeft */
   60,20,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+ENDGADGET,   /* activation flags */
   BOOLGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&PaperBorder25,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   &PaperIText78,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

SHORT PaperBorderVectors26[] = {
   0,0,
   61,0,
   61,22,
   0,22,
   0,0
};
struct Border PaperBorder26 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   1,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   PaperBorderVectors26,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct IntuiText PaperIText79 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   15,7,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "EPSF",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct Gadget PaperEPSF = {
   &PaperOK,   /* next gadget */
   69,108,   /* origin XY of hit box relative to window TopLeft */
   60,21,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+TOGGLESELECT,   /* activation flags */
   BOOLGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&PaperBorder26,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   &PaperIText79,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

UBYTE PaperPaperYSizeSIBuff[20];
struct StringInfo PaperPaperYSizeSInfo = {
   PaperPaperYSizeSIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   20,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT PaperBorderVectors27[] = {
   0,0,
   57,0,
   57,9,
   0,9,
   0,0
};
struct Border PaperBorder27 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   PaperBorderVectors27,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget PaperYSize = {
   &PaperEPSF,   /* next gadget */
   125,51,   /* origin XY of hit box relative to window TopLeft */
   56,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+STRINGCENTER,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&PaperBorder27,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&PaperPaperYSizeSInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

UBYTE PaperPaperXSizeSIBuff[20];
struct StringInfo PaperPaperXSizeSInfo = {
   PaperPaperXSizeSIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   20,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT PaperBorderVectors28[] = {
   0,0,
   57,0,
   57,9,
   0,9,
   0,0
};
struct Border PaperBorder28 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   PaperBorderVectors28,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget PaperXSize = {
   &PaperYSize,   /* next gadget */
   35,51,   /* origin XY of hit box relative to window TopLeft */
   56,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+STRINGCENTER,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&PaperBorder28,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&PaperPaperXSizeSInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

#define PaperGadgetList6 PaperXSize

struct IntuiText PaperIText86 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   75,75,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Offset",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct IntuiText PaperIText85 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   106,91,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Y:",   /* pointer to text */
   &PaperIText86   /* next IntuiText structure */
};

struct IntuiText PaperIText84 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   106,51,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Y:",   /* pointer to text */
   &PaperIText85   /* next IntuiText structure */
};

struct IntuiText PaperIText83 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   16,91,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "X:",   /* pointer to text */
   &PaperIText84   /* next IntuiText structure */
};

struct IntuiText PaperIText82 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   16,51,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "X:",   /* pointer to text */
   &PaperIText83   /* next IntuiText structure */
};

struct IntuiText PaperIText81 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   82,34,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Size",   /* pointer to text */
   &PaperIText82   /* next IntuiText structure */
};

struct IntuiText PaperIText80 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   75,11,   /* XY origin relative to container TopLeft */
   &TOPAZ60,   /* font pointer or NULL for default */
   "Paper",   /* pointer to text */
   &PaperIText81   /* next IntuiText structure */
};

#define PaperIntuiTextList6 PaperIText80

struct Requester PaperRequesterStructure6 = {
   NULL,   /* previous requester (filled in by Intuition) */
   150,0,   /* requester XY origin relative to TopLeft of window */
   195,199,   /* requester width and height */
   0,0,   /* relative to these mouse offsets if POINTREL is set */
   &PaperGadgetList6,   /* gadget list */
   NULL,   /* box's border */
   &PaperIntuiTextList6,   /* requester text */
   NULL,   /* requester flags */
   14,   /* back-plane fill pen */
   NULL,   /* leave these alone */
   NULL,   /* custom bitmap if PREDRAWN is set */
   NULL   /* leave this alone */
};

UBYTE ColourColourAtm2SIBuff[8];
struct StringInfo ColourColourAtm2SInfo = {
   ColourColourAtm2SIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   8,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT ColourBorderVectors29[] = {
   0,0,
   41,0,
   41,9,
   0,9,
   0,0
};
struct Border ColourBorder29 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   ColourBorderVectors29,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget ColourAtm2 = {
   NULL,   /* next gadget */
   200,137,   /* origin XY of hit box relative to window TopLeft */
   40,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+STRINGRIGHT,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&ColourBorder29,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&ColourColourAtm2SInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

UBYTE ColourColourAtm1SIBuff[8];
struct StringInfo ColourColourAtm1SInfo = {
   ColourColourAtm1SIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   8,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT ColourBorderVectors30[] = {
   0,0,
   41,0,
   41,9,
   0,9,
   0,0
};
struct Border ColourBorder30 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   ColourBorderVectors30,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget ColourAtm1 = {
   &ColourAtm2,   /* next gadget */
   110,137,   /* origin XY of hit box relative to window TopLeft */
   40,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+STRINGRIGHT,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&ColourBorder30,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&ColourColourAtm1SInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

UBYTE ColourColourRes1SIBuff[8];
struct StringInfo ColourColourRes1SInfo = {
   ColourColourRes1SIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   8,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT ColourBorderVectors31[] = {
   0,0,
   41,0,
   41,9,
   0,9,
   0,0
};
struct Border ColourBorder31 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   ColourBorderVectors31,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget ColourRes1 = {
   &ColourAtm1,   /* next gadget */
   110,117,   /* origin XY of hit box relative to window TopLeft */
   40,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+STRINGRIGHT+LONGINT,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&ColourBorder31,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&ColourColourRes1SInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

UBYTE ColourColourRes2SIBuff[8];
struct StringInfo ColourColourRes2SInfo = {
   ColourColourRes2SIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   8,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT ColourBorderVectors32[] = {
   0,0,
   41,0,
   41,9,
   0,9,
   0,0
};
struct Border ColourBorder32 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   ColourBorderVectors32,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget ColourRes2 = {
   &ColourRes1,   /* next gadget */
   200,117,   /* origin XY of hit box relative to window TopLeft */
   40,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+STRINGRIGHT+LONGINT,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&ColourBorder32,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&ColourColourRes2SInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

UBYTE ColourColourResTypeSIBuff[8];
struct StringInfo ColourColourResTypeSInfo = {
   ColourColourResTypeSIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   8,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT ColourBorderVectors33[] = {
   0,0,
   41,0,
   41,9,
   0,9,
   0,0
};
struct Border ColourBorder33 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   ColourBorderVectors33,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget ColourResType = {
   &ColourRes2,   /* next gadget */
   200,97,   /* origin XY of hit box relative to window TopLeft */
   40,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+STRINGRIGHT,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&ColourBorder33,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&ColourColourResTypeSInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

UBYTE ColourColourAtTypeSIBuff[8];
struct StringInfo ColourColourAtTypeSInfo = {
   ColourColourAtTypeSIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   8,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT ColourBorderVectors34[] = {
   0,0,
   41,0,
   41,9,
   0,9,
   0,0
};
struct Border ColourBorder34 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   ColourBorderVectors34,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget ColourAtType = {
   &ColourResType,   /* next gadget */
   200,77,   /* origin XY of hit box relative to window TopLeft */
   40,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+STRINGRIGHT,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&ColourBorder34,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&ColourColourAtTypeSInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

UBYTE ColourColourLiColSIBuff[4];
struct StringInfo ColourColourLiColSInfo = {
   ColourColourLiColSIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   4,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT ColourBorderVectors35[] = {
   0,0,
   25,0,
   25,9,
   0,9,
   0,0
};
struct Border ColourBorder35 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   ColourBorderVectors35,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget ColourLiCol = {
   &ColourAtType,   /* next gadget */
   252,137,   /* origin XY of hit box relative to window TopLeft */
   24,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+LONGINT,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&ColourBorder35,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&ColourColourLiColSInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

UBYTE ColourColourZoColSIBuff[4];
struct StringInfo ColourColourZoColSInfo = {
   ColourColourZoColSIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   4,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT ColourBorderVectors36[] = {
   0,0,
   25,0,
   25,9,
   0,9,
   0,0
};
struct Border ColourBorder36 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   ColourBorderVectors36,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget ColourZoCol = {
   &ColourLiCol,   /* next gadget */
   252,117,   /* origin XY of hit box relative to window TopLeft */
   24,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+LONGINT,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&ColourBorder36,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&ColourColourZoColSInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

UBYTE ColourColourTyColSIBuff[4];
struct StringInfo ColourColourTyColSInfo = {
   ColourColourTyColSIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   4,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT ColourBorderVectors37[] = {
   0,0,
   25,0,
   25,9,
   0,9,
   0,0
};
struct Border ColourBorder37 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   ColourBorderVectors37,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget ColourTyCol = {
   &ColourZoCol,   /* next gadget */
   252,97,   /* origin XY of hit box relative to window TopLeft */
   24,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+LONGINT,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&ColourBorder37,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&ColourColourTyColSInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

UBYTE ColourColourAtColSIBuff[4];
struct StringInfo ColourColourAtColSInfo = {
   ColourColourAtColSIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   4,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT ColourBorderVectors38[] = {
   0,0,
   25,0,
   25,9,
   0,9,
   0,0
};
struct Border ColourBorder38 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   ColourBorderVectors38,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget ColourAtCol = {
   &ColourTyCol,   /* next gadget */
   252,77,   /* origin XY of hit box relative to window TopLeft */
   24,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+LONGINT,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&ColourBorder38,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&ColourColourAtColSInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

SHORT ColourBorderVectors39[] = {
   0,0,
   61,0,
   61,21,
   0,21,
   0,0
};
struct Border ColourBorder39 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   1,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   ColourBorderVectors39,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct IntuiText ColourIText87 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   6,7,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Do It!",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct Gadget ColourDoIt = {
   &ColourAtCol,   /* next gadget */
   110,160,   /* origin XY of hit box relative to window TopLeft */
   60,20,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY,   /* activation flags */
   BOOLGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&ColourBorder39,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   &ColourIText87,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

SHORT ColourBorderVectors40[] = {
   0,0,
   61,0,
   61,21,
   0,21,
   0,0
};
struct Border ColourBorder40 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   ColourBorderVectors40,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct IntuiText ColourIText88 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   14,7,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "EXIT",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct Gadget ColourOK = {
   &ColourDoIt,   /* next gadget */
   20,160,   /* origin XY of hit box relative to window TopLeft */
   60,20,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+ENDGADGET,   /* activation flags */
   BOOLGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&ColourBorder40,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   &ColourIText88,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

#define ColourGadgetList7 ColourOK

struct IntuiText ColourIText103 = {
   3,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   25,137,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "LINK:",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct IntuiText ColourIText102 = {
   3,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   25,117,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "ZONE:",   /* pointer to text */
   &ColourIText103   /* next IntuiText structure */
};

struct IntuiText ColourIText101 = {
   3,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   25,97,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "TYPE:",   /* pointer to text */
   &ColourIText102   /* next IntuiText structure */
};

struct IntuiText ColourIText100 = {
   3,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   25,77,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "ATOM:",   /* pointer to text */
   &ColourIText101   /* next IntuiText structure */
};

struct IntuiText ColourIText99 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   241,62,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Colour",   /* pointer to text */
   &ColourIText100   /* next IntuiText structure */
};

struct IntuiText ColourIText98 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   163,137,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Atm2",   /* pointer to text */
   &ColourIText99   /* next IntuiText structure */
};

struct IntuiText ColourIText97 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   75,137,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Atm1",   /* pointer to text */
   &ColourIText98   /* next IntuiText structure */
};

struct IntuiText ColourIText96 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   163,117,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Res2",   /* pointer to text */
   &ColourIText97   /* next IntuiText structure */
};

struct IntuiText ColourIText95 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   75,117,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Res1",   /* pointer to text */
   &ColourIText96   /* next IntuiText structure */
};

struct IntuiText ColourIText94 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   99,97,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Residue Type",   /* pointer to text */
   &ColourIText95   /* next IntuiText structure */
};

struct IntuiText ColourIText93 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   123,77,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Atom Type",   /* pointer to text */
   &ColourIText94   /* next IntuiText structure */
};

struct IntuiText ColourIText92 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   48,50,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "click the `Do It!' gadget.",   /* pointer to text */
   &ColourIText93   /* next IntuiText structure */
};

struct IntuiText ColourIText91 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   35,40,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Changes will be made when you",   /* pointer to text */
   &ColourIText92   /* next IntuiText structure */
};

struct IntuiText ColourIText90 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   27,30,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Activate gadget and enter data.",   /* pointer to text */
   &ColourIText91   /* next IntuiText structure */
};

struct IntuiText ColourIText89 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   85,15,   /* XY origin relative to container TopLeft */
   &TOPAZ60,   /* font pointer or NULL for default */
   "Set Colouring",   /* pointer to text */
   &ColourIText90   /* next IntuiText structure */
};

#define ColourIntuiTextList7 ColourIText89

struct Requester ColourRequesterStructure7 = {
   NULL,   /* previous requester (filled in by Intuition) */
   50,0,   /* requester XY origin relative to TopLeft of window */
   300,190,   /* requester width and height */
   0,0,   /* relative to these mouse offsets if POINTREL is set */
   &ColourGadgetList7,   /* gadget list */
   NULL,   /* box's border */
   &ColourIntuiTextList7,   /* requester text */
   NULL,   /* requester flags */
   14,   /* back-plane fill pen */
   NULL,   /* leave these alone */
   NULL,   /* custom bitmap if PREDRAWN is set */
   NULL   /* leave this alone */
};

SHORT CPKBorderVectors41[] = {
   0,0,
   49,0,
   49,11,
   0,11,
   0,0
};
struct Border CPKBorder41 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   CPKBorderVectors41,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct IntuiText CPKIText104 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   12,1,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "1/8",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct Gadget CPKEighth = {
   NULL,   /* next gadget */
   240,87,   /* origin XY of hit box relative to window TopLeft */
   48,10,   /* hit box width and height */
   GADGHBOX,   /* gadget flags */
   RELVERIFY,   /* activation flags */
   BOOLGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&CPKBorder41,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   &CPKIText104,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

SHORT CPKBorderVectors42[] = {
   0,0,
   49,0,
   49,11,
   0,11,
   0,0
};
struct Border CPKBorder42 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   CPKBorderVectors42,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct IntuiText CPKIText105 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   12,1,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "1/4",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct Gadget CPKQuarter = {
   &CPKEighth,   /* next gadget */
   240,73,   /* origin XY of hit box relative to window TopLeft */
   48,10,   /* hit box width and height */
   GADGHBOX,   /* gadget flags */
   RELVERIFY,   /* activation flags */
   BOOLGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&CPKBorder42,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   &CPKIText105,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

SHORT CPKBorderVectors43[] = {
   0,0,
   49,0,
   49,11,
   0,11,
   0,0
};
struct Border CPKBorder43 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   CPKBorderVectors43,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct IntuiText CPKIText106 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   12,1,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "1/2",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct Gadget CPKHalf = {
   &CPKQuarter,   /* next gadget */
   240,59,   /* origin XY of hit box relative to window TopLeft */
   48,10,   /* hit box width and height */
   GADGHBOX,   /* gadget flags */
   RELVERIFY,   /* activation flags */
   BOOLGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&CPKBorder43,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   &CPKIText106,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

SHORT CPKBorderVectors44[] = {
   0,0,
   49,0,
   49,11,
   0,11,
   0,0
};
struct Border CPKBorder44 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   CPKBorderVectors44,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct IntuiText CPKIText107 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   8,1,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Full",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct Gadget CPKFull = {
   &CPKHalf,   /* next gadget */
   240,45,   /* origin XY of hit box relative to window TopLeft */
   48,10,   /* hit box width and height */
   GADGHBOX,   /* gadget flags */
   RELVERIFY,   /* activation flags */
   BOOLGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&CPKBorder44,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   &CPKIText107,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

UBYTE CPKCPKYOffSIBuff[8];
struct StringInfo CPKCPKYOffSInfo = {
   CPKCPKYOffSIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   8,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT CPKBorderVectors45[] = {
   0,0,
   33,0,
   33,9,
   0,9,
   0,0
};
struct Border CPKBorder45 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   CPKBorderVectors45,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget CPKYOff = {
   &CPKFull,   /* next gadget */
   204,156,   /* origin XY of hit box relative to window TopLeft */
   32,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+STRINGCENTER,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&CPKBorder45,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&CPKCPKYOffSInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

UBYTE CPKCPKAmbBSIBuff[8];
struct StringInfo CPKCPKAmbBSInfo = {
   CPKCPKAmbBSIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   8,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT CPKBorderVectors46[] = {
   0,0,
   33,0,
   33,9,
   0,9,
   0,0
};
struct Border CPKBorder46 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   CPKBorderVectors46,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget CPKAmbB = {
   &CPKYOff,   /* next gadget */
   244,129,   /* origin XY of hit box relative to window TopLeft */
   32,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+STRINGCENTER,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&CPKBorder46,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&CPKCPKAmbBSInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

UBYTE CPKCPKBackBSIBuff[8];
struct StringInfo CPKCPKBackBSInfo = {
   CPKCPKBackBSIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   8,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT CPKBorderVectors47[] = {
   0,0,
   33,0,
   33,9,
   0,9,
   0,0
};
struct Border CPKBorder47 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   CPKBorderVectors47,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget CPKBackB = {
   &CPKAmbB,   /* next gadget */
   244,114,   /* origin XY of hit box relative to window TopLeft */
   32,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+STRINGCENTER,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&CPKBorder47,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&CPKCPKBackBSInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

UBYTE CPKCPKAmbGSIBuff[8];
struct StringInfo CPKCPKAmbGSInfo = {
   CPKCPKAmbGSIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   8,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT CPKBorderVectors48[] = {
   0,0,
   33,0,
   33,9,
   0,9,
   0,0
};
struct Border CPKBorder48 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   CPKBorderVectors48,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget CPKAmbG = {
   &CPKBackB,   /* next gadget */
   204,129,   /* origin XY of hit box relative to window TopLeft */
   32,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+STRINGCENTER,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&CPKBorder48,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&CPKCPKAmbGSInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

UBYTE CPKCPKBackGSIBuff[8];
struct StringInfo CPKCPKBackGSInfo = {
   CPKCPKBackGSIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   8,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT CPKBorderVectors49[] = {
   0,0,
   33,0,
   33,9,
   0,9,
   0,0
};
struct Border CPKBorder49 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   CPKBorderVectors49,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget CPKBackG = {
   &CPKAmbG,   /* next gadget */
   204,114,   /* origin XY of hit box relative to window TopLeft */
   32,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+STRINGCENTER,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&CPKBorder49,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&CPKCPKBackGSInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

UBYTE CPKCPKAmbRSIBuff[8];
struct StringInfo CPKCPKAmbRSInfo = {
   CPKCPKAmbRSIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   8,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT CPKBorderVectors50[] = {
   0,0,
   33,0,
   33,9,
   0,9,
   0,0
};
struct Border CPKBorder50 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   CPKBorderVectors50,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget CPKAmbR = {
   &CPKBackG,   /* next gadget */
   164,129,   /* origin XY of hit box relative to window TopLeft */
   32,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+STRINGCENTER,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&CPKBorder50,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&CPKCPKAmbRSInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

UBYTE CPKCPKBackRSIBuff[8];
struct StringInfo CPKCPKBackRSInfo = {
   CPKCPKBackRSIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   8,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT CPKBorderVectors51[] = {
   0,0,
   33,0,
   33,9,
   0,9,
   0,0
};
struct Border CPKBorder51 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   CPKBorderVectors51,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget CPKBackR = {
   &CPKAmbR,   /* next gadget */
   164,114,   /* origin XY of hit box relative to window TopLeft */
   32,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+STRINGCENTER,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&CPKBorder51,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&CPKCPKBackRSInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

SHORT CPKBorderVectors52[] = {
   0,0,
   49,0,
   49,11,
   0,11,
   0,0
};
struct Border CPKBorder52 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   CPKBorderVectors52,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct IntuiText CPKIText108 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   9,1,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Matt",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct Gadget CPKMatt = {
   &CPKBackR,   /* next gadget */
   168,65,   /* origin XY of hit box relative to window TopLeft */
   48,10,   /* hit box width and height */
   GADGHBOX,   /* gadget flags */
   RELVERIFY,   /* activation flags */
   BOOLGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&CPKBorder52,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   &CPKIText108,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

SHORT CPKBorderVectors53[] = {
   0,0,
   49,0,
   49,11,
   0,11,
   0,0
};
struct Border CPKBorder53 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   CPKBorderVectors53,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct IntuiText CPKIText109 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   4,1,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Shiny",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct Gadget CPKShiny = {
   &CPKMatt,   /* next gadget */
   168,45,   /* origin XY of hit box relative to window TopLeft */
   48,10,   /* hit box width and height */
   GADGHBOX,   /* gadget flags */
   RELVERIFY,   /* activation flags */
   BOOLGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&CPKBorder53,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   &CPKIText109,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

SHORT CPKBorderVectors54[] = {
   0,0,
   33,0,
   33,11,
   0,11,
   0,0
};
struct Border CPKBorder54 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   CPKBorderVectors54,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct IntuiText CPKIText110 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   4,1,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "EHB",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct Gadget CPKEHB = {
   &CPKShiny,   /* next gadget */
   110,65,   /* origin XY of hit box relative to window TopLeft */
   32,10,   /* hit box width and height */
   GADGHBOX,   /* gadget flags */
   RELVERIFY,   /* activation flags */
   BOOLGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&CPKBorder54,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   &CPKIText110,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

SHORT CPKBorderVectors55[] = {
   0,0,
   33,0,
   33,11,
   0,11,
   0,0
};
struct Border CPKBorder55 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   CPKBorderVectors55,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct IntuiText CPKIText111 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   4,1,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "HAM",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct Gadget CPKHAM = {
   &CPKEHB,   /* next gadget */
   110,45,   /* origin XY of hit box relative to window TopLeft */
   32,10,   /* hit box width and height */
   GADGHBOX,   /* gadget flags */
   RELVERIFY,   /* activation flags */
   BOOLGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&CPKBorder55,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   &CPKIText111,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

SHORT CPKBorderVectors56[] = {
   0,0,
   73,0,
   73,11,
   0,11,
   0,0
};
struct Border CPKBorder56 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   CPKBorderVectors56,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct IntuiText CPKIText112 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   0,1,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Ray Trace",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct Gadget CPKRayT = {
   &CPKHAM,   /* next gadget */
   15,85,   /* origin XY of hit box relative to window TopLeft */
   72,10,   /* hit box width and height */
   GADGHBOX,   /* gadget flags */
   RELVERIFY,   /* activation flags */
   BOOLGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&CPKBorder56,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   &CPKIText112,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

SHORT CPKBorderVectors57[] = {
   0,0,
   73,0,
   73,11,
   0,11,
   0,0
};
struct Border CPKBorder57 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   CPKBorderVectors57,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct IntuiText CPKIText113 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   16,1,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Shade",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct Gadget CPKShade = {
   &CPKRayT,   /* next gadget */
   15,65,   /* origin XY of hit box relative to window TopLeft */
   72,10,   /* hit box width and height */
   GADGHBOX,   /* gadget flags */
   RELVERIFY,   /* activation flags */
   BOOLGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&CPKBorder57,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   &CPKIText113,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

SHORT CPKBorderVectors58[] = {
   0,0,
   73,0,
   73,11,
   0,11,
   0,0
};
struct Border CPKBorder58 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   CPKBorderVectors58,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct IntuiText CPKIText114 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   8,1,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Preview",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct Gadget CPKPreview = {
   &CPKShade,   /* next gadget */
   15,45,   /* origin XY of hit box relative to window TopLeft */
   72,10,   /* hit box width and height */
   GADGHBOX,   /* gadget flags */
   RELVERIFY,   /* activation flags */
   BOOLGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&CPKBorder58,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   &CPKIText114,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

SHORT CPKBorderVectors59[] = {
   0,0,
   61,0,
   61,21,
   0,21,
   0,0
};
struct Border CPKBorder59 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   CPKBorderVectors59,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct IntuiText CPKIText115 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   21,7,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "OK",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct Gadget CPKOK = {
   &CPKPreview,   /* next gadget */
   15,170,   /* origin XY of hit box relative to window TopLeft */
   60,20,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+ENDGADGET,   /* activation flags */
   BOOLGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&CPKBorder59,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   &CPKIText115,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

SHORT CPKBorderVectors60[] = {
   0,0,
   61,0,
   61,21,
   0,21,
   0,0
};
struct Border CPKBorder60 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   CPKBorderVectors60,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct IntuiText CPKIText116 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   7,7,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "CANCEL",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct Gadget CPKCANCEL = {
   &CPKOK,   /* next gadget */
   220,170,   /* origin XY of hit box relative to window TopLeft */
   60,20,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+ENDGADGET,   /* activation flags */
   BOOLGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&CPKBorder60,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   &CPKIText116,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

#define CPKGadgetList8 CPKCANCEL

struct IntuiText CPKIText128 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   248,30,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Size",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct IntuiText CPKIText127 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   59,156,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Screen Y-Offset:",   /* pointer to text */
   &CPKIText128   /* next IntuiText structure */
};

struct IntuiText CPKIText126 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   255,103,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "B",   /* pointer to text */
   &CPKIText127   /* next IntuiText structure */
};

struct IntuiText CPKIText125 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   215,103,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "G",   /* pointer to text */
   &CPKIText126   /* next IntuiText structure */
};

struct IntuiText CPKIText124 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   175,103,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "R",   /* pointer to text */
   &CPKIText125   /* next IntuiText structure */
};

struct IntuiText CPKIText123 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   21,143,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "(Use values between 0.0 and 1.0)",   /* pointer to text */
   &CPKIText124   /* next IntuiText structure */
};

struct IntuiText CPKIText122 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   38,130,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Ambient Light:",   /* pointer to text */
   &CPKIText123   /* next IntuiText structure */
};

struct IntuiText CPKIText121 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   62,115,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Background:",   /* pointer to text */
   &CPKIText122   /* next IntuiText structure */
};

struct IntuiText CPKIText120 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   165,30,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Surface",   /* pointer to text */
   &CPKIText121   /* next IntuiText structure */
};

struct IntuiText CPKIText119 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   98,30,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Display",   /* pointer to text */
   &CPKIText120   /* next IntuiText structure */
};

struct IntuiText CPKIText118 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   34,30,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Mode",   /* pointer to text */
   &CPKIText119   /* next IntuiText structure */
};

struct IntuiText CPKIText117 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   106,12,   /* XY origin relative to container TopLeft */
   &TOPAZ60,   /* font pointer or NULL for default */
   "CPK Setup",   /* pointer to text */
   &CPKIText118   /* next IntuiText structure */
};

#define CPKIntuiTextList8 CPKIText117

struct Requester CPKRequesterStructure8 = {
   NULL,   /* previous requester (filled in by Intuition) */
   50,0,   /* requester XY origin relative to TopLeft of window */
   300,200,   /* requester width and height */
   0,0,   /* relative to these mouse offsets if POINTREL is set */
   &CPKGadgetList8,   /* gadget list */
   NULL,   /* box's border */
   &CPKIntuiTextList8,   /* requester text */
   NULL,   /* requester flags */
   14,   /* back-plane fill pen */
   NULL,   /* leave these alone */
   NULL,   /* custom bitmap if PREDRAWN is set */
   NULL   /* leave this alone */
};

UBYTE ChangeChangeChainSIBuff[6];
struct StringInfo ChangeChangeChainSInfo = {
   ChangeChangeChainSIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   6,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT ChangeBorderVectors61[] = {
   0,0,
   49,0,
   49,9,
   0,9,
   0,0
};
struct Border ChangeBorder61 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   ChangeBorderVectors61,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget ChangeChain = {
   NULL,   /* next gadget */
   180,100,   /* origin XY of hit box relative to window TopLeft */
   48,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+STRINGCENTER,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&ChangeBorder61,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&ChangeChangeChainSInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

UBYTE ChangeChangeResNumSIBuff[8];
struct StringInfo ChangeChangeResNumSInfo = {
   ChangeChangeResNumSIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   8,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT ChangeBorderVectors62[] = {
   0,0,
   49,0,
   49,9,
   0,9,
   0,0
};
struct Border ChangeBorder62 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   ChangeBorderVectors62,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget ChangeResNum = {
   &ChangeChain,   /* next gadget */
   180,80,   /* origin XY of hit box relative to window TopLeft */
   48,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+STRINGCENTER+LONGINT,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&ChangeBorder62,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&ChangeChangeResNumSInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

UBYTE ChangeChangeResNamSIBuff[6];
struct StringInfo ChangeChangeResNamSInfo = {
   ChangeChangeResNamSIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   6,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT ChangeBorderVectors63[] = {
   0,0,
   49,0,
   49,9,
   0,9,
   0,0
};
struct Border ChangeBorder63 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   ChangeBorderVectors63,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget ChangeResNam = {
   &ChangeResNum,   /* next gadget */
   180,60,   /* origin XY of hit box relative to window TopLeft */
   48,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+STRINGCENTER,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&ChangeBorder63,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&ChangeChangeResNamSInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

UBYTE ChangeChangeAtNamSIBuff[6];
struct StringInfo ChangeChangeAtNamSInfo = {
   ChangeChangeAtNamSIBuff,   /* buffer where text will be edited */
   UNDOBUFFER,   /* optional undo buffer */
   0,   /* character position in buffer */
   6,   /* maximum number of characters to allow */
   0,   /* first displayed character buffer position */
   0,0,0,0,0,   /* Intuition initialized and maintained variables */
   0,   /* Rastport of gadget */
   0,   /* initial value for integer gadgets */
   NULL   /* alternate keymap (fill in if you set the flag) */
};

SHORT ChangeBorderVectors64[] = {
   0,0,
   49,0,
   49,9,
   0,9,
   0,0
};
struct Border ChangeBorder64 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   ChangeBorderVectors64,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct Gadget ChangeAtNam = {
   &ChangeResNam,   /* next gadget */
   180,40,   /* origin XY of hit box relative to window TopLeft */
   48,8,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+STRINGCENTER,   /* activation flags */
   STRGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&ChangeBorder64,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   (APTR)&ChangeChangeAtNamSInfo,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

SHORT ChangeBorderVectors65[] = {
   0,0,
   61,0,
   61,21,
   0,21,
   0,0
};
struct Border ChangeBorder65 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   ChangeBorderVectors65,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct IntuiText ChangeIText129 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   6,7,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "CANCEL",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct Gadget ChangeCANCEL = {
   &ChangeAtNam,   /* next gadget */
   200,130,   /* origin XY of hit box relative to window TopLeft */
   60,20,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+ENDGADGET,   /* activation flags */
   BOOLGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&ChangeBorder65,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   &ChangeIText129,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

SHORT ChangeBorderVectors66[] = {
   0,0,
   61,0,
   61,21,
   0,21,
   0,0
};
struct Border ChangeBorder66 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   ChangeBorderVectors66,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

struct IntuiText ChangeIText130 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   21,7,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "OK",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct Gadget ChangeOK = {
   &ChangeCANCEL,   /* next gadget */
   20,130,   /* origin XY of hit box relative to window TopLeft */
   60,20,   /* hit box width and height */
   NULL,   /* gadget flags */
   RELVERIFY+ENDGADGET,   /* activation flags */
   BOOLGADGET+REQGADGET,   /* gadget type flags */
   (APTR)&ChangeBorder66,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   &ChangeIText130,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

#define ChangeGadgetList9 ChangeOK

struct IntuiText ChangeIText135 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   40,100,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Chain Name:",   /* pointer to text */
   NULL   /* next IntuiText structure */
};

struct IntuiText ChangeIText134 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   40,80,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Residue Number:",   /* pointer to text */
   &ChangeIText135   /* next IntuiText structure */
};

struct IntuiText ChangeIText133 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   40,60,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Residue Name:",   /* pointer to text */
   &ChangeIText134   /* next IntuiText structure */
};

struct IntuiText ChangeIText132 = {
   13,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   40,40,   /* XY origin relative to container TopLeft */
   &TOPAZ80,   /* font pointer or NULL for default */
   "Atom Name:",   /* pointer to text */
   &ChangeIText133   /* next IntuiText structure */
};

struct IntuiText ChangeIText131 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte */
   56,12,   /* XY origin relative to container TopLeft */
   &TOPAZ60,   /* font pointer or NULL for default */
   "Change Atom Label",   /* pointer to text */
   &ChangeIText132   /* next IntuiText structure */
};

#define ChangeIntuiTextList9 ChangeIText131

struct Requester ChangeRequesterStructure9 = {
   NULL,   /* previous requester (filled in by Intuition) */
   50,0,   /* requester XY origin relative to TopLeft of window */
   280,160,   /* requester width and height */
   0,0,   /* relative to these mouse offsets if POINTREL is set */
   &ChangeGadgetList9,   /* gadget list */
   NULL,   /* box's border */
   &ChangeIntuiTextList9,   /* requester text */
   NULL,   /* requester flags */
   14,   /* back-plane fill pen */
   NULL,   /* leave these alone */
   NULL,   /* custom bitmap if PREDRAWN is set */
   NULL   /* leave this alone */
};


void HandleEvent(APTR object)
{
  if (object == (APTR)&MenuItem24) { OpenFile(object); return; }
  if (object == (APTR)&MenuItem25) { AddFile(object); return; }
  if (object == (APTR)&MenuItem26) { Save(object); return; }
  if (object == (APTR)&MenuItem27) { SaveAs(object); return; }
  if (object == (APTR)&SubItem6) { IFFPlot(object); return; }
  if (object == (APTR)&SubItem7) { PSPlot(object); return; }
  if (object == (APTR)&SubItem8) { HPGLPlot(object); return; }
  if (object == (APTR)&MenuItem29) { SetPaper(object); return; }
  if (object == (APTR)&MenuItem30) { SetConvert(object); return; }
  if (object == (APTR)&MenuItem31) { Convert(object); return; }
  if (object == (APTR)&SubItem4) { ReadDef(object); return; }
  if (object == (APTR)&SubItem5) { WriteDef(object); return; }
  if (object == (APTR)&MenuItem33) { About(object); return; }
  if (object == (APTR)&MenuItem34) { User(object); return; }
  if (object == (APTR)&MenuItem35) { QuitProgram(object); return; }
  if (object == (APTR)&SubItem1) { ToggleShowCoords(object); return; }
  if (object == (APTR)&SubItem2) { LabAllAtoms(object); return; }
  if (object == (APTR)&SubItem3) { LabelsOff(object); return; }
  if (object == (APTR)&MenuItem20) { DepthCue(object); return; }
  if (object == (APTR)&MenuItem21) { SetStepSize(object); return; }
  if (object == (APTR)&MenuItem22) { ToBackScreen(object); return; }
  if (object == (APTR)&MenuItem23) { CentreAtom(object); return; }
  if (object == (APTR)&MenuItem15) { CalcDist(object); return; }
  if (object == (APTR)&MenuItem16) { CalcAngle(object); return; }
  if (object == (APTR)&MenuItem17) { CalcTorsion(object); return; }
  if (object == (APTR)&MenuItem18) { CalcView(object); return; }
  if (object == (APTR)&MenuItem8) { SetTor(object); return; }
  if (object == (APTR)&MenuItem9) { MoveAtoms(object); return; }
  if (object == (APTR)&MenuItem10) { BondMake(object); return; }
  if (object == (APTR)&MenuItem11) { BondBreak(object); return; }
  if (object == (APTR)&MenuItem12) { SetView(object); return; }
  if (object == (APTR)&MenuItem13) { KillUnlinked(object); return; }
  if (object == (APTR)&MenuItem14) { ChangeLabel(object); return; }
  if (object == (APTR)&MenuItem3) { SetColours(object); return; }
  if (object == (APTR)&MenuItem4) { ReadCol(object); return; }
  if (object == (APTR)&MenuItem5) { SetPalette(object); return; }
  if (object == (APTR)&MenuItem6) { SavePalette(object); return; }
  if (object == (APTR)&MenuItem7) { LoadPalette(object); return; }
  if (object == (APTR)&MenuItem1) { CPKSetup(object); return; }
  if (object == (APTR)&MenuItem2) { RunCPK(object); return; }
}
#define HANDLEEVENT HandleEvent

/* end of PowerWindows source generation */
