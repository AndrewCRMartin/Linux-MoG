#
#           Makefile for MakeMoG
#
#
#COPT = -d3
POPT = -dDOPROTOS

OFILES = main.o makemog.o readpdb.o readcssr.o
LFILES = LIB:lcm.lib LIB:lc.lib LIB:amiga.lib 
IFILES = makemog.h
PFILES = main_protos.h makemog_protos.h readpdb_protos.h readcssr_protos.h

#
# The executable 'makemog' depends on the object files
# Link these with the library files.
#
makemog         : $(OFILES) 
   link FROM LIB:c.o $(OFILES) TO makemog LIB $(LFILES) VERBOSE

#
# .o files depend on the source file and its includes
#
main.o      : main.c $(IFILES) 
   lc $(COPT) main.c
makemog.o :  makemog.c $(IFILES) 
   lc $(COPT) makemog.c
readpdb.o :  readpdb.c
   lc $(COPT) readpdb.c
readcssr.o :  readcssr.c
   lc $(COPT) readcssr.c
#
# The protos include file is recreated thus:
#
protos : $(PFILES)


main_protos.h :   main.c $(IFILES)
   lc $(POPT) -omain_protos.h -pr main
makemog_protos.h :   makemog.c $(IFILES)
   lc $(POPT) -omakemog_protos.h -pr makemog
readpdb_protos.h :   readpdb.c $(IFILES)
   lc $(POPT) -oreadpdb_protos.h -pr readpdb
readcssr_protos.h :   readcssr.c $(IFILES)
   lc $(POPT) -oreadcssr_protos.h -pr readcssr

#
#  Finally get rid of the .o files
#
clean :
   DELETE main.o
   DELETE makemog.o
   DELETE readpdb.o
   DELETE readcssr.o


