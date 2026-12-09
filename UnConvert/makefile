COPT =
POPT = -dDOPROTOS

OFILES1 = main.o interface.o rou1.o rou2.o
LFILES = LIB:lcm.lib LIB:amiga.lib LIB:lc.lib M:PDlib.lib M:Amihelp.lib M:amlib.lib M:biop.lib
IFILES = unconvert.h includes.h
PFILES = main_protos.h rou1_protos.h rou2_protos.h

#
# The executable 'unconvert' depends on the object files
# Link these with the library files.
#
unconvert         : $(OFILES1) 
   link FROM LIB:c.o lib:tinymain.o $(OFILES1) TO unconvert LIB $(LFILES) VERBOSE
   copy UnConvert user:mog/distribution/UnConvert

#
# .o files depend on the source file and its includes
#
main.o      : main.c $(IFILES) 
   lc $(COPT) main.c
interface.o :  interface.c
   lc $(COPT) interface.c
rou1.o :  rou1.c $(IFILES) 
   lc $(COPT) rou1.c
rou2.o :  rou2.c $(IFILES) 
   lc $(COPT) rou2.c
#
# The protos include file is recreated thus:
#
protos : $(PFILES)


main_protos.h :   main.c $(IFILES)
   lc $(POPT) -omain_protos.h -pr main
rou1_protos.h :   rou1.c $(IFILES)
   lc $(POPT) -orou1_protos.h -pr rou1
rou2_protos.h :   rou2.c $(IFILES)
   lc $(POPT) -orou2_protos.h -pr rou2

#
#  Finally get rid of the .o files
#
clean :
   DELETE main.o
   DELETE rou1.o
   DELETE rou2.o
   DELETE Interface.o


