# COPT = -ff -r0 -b0
# COPT = -r0 -b0 -v
# COPT = -f8
COPT = -d3
POPT = -dDOPROTOS

OFILES1 = main.o interface.o rou1.o rou2.c
# LFILES = LIB:lcmffp.lib LIB:amiga.lib LIB:lc.lib PDlib.lib
LFILES = LIB:lcm.lib LIB:amiga.lib LIB:lc.lib M:PDlib.lib M:Amihelp.lib M:amlib.lib M:biop.lib
IFILES = build.h includes.h
PFILES = main_protos.h rou1_protos.h rou2_protos.h

#
# The executable 'build' depends on the object files
# Link these with the library files.
#
build         : $(OFILES1) 
   link FROM LIB:c.o $(OFILES1) TO build LIB $(LFILES) VERBOSE

#
# 'build.o' depends on the source file and its includes
#
main.o      : main.c $(IFILES)
   lc $(COPT) main.c
rou1.o      : rou1.c $(IFILES)
   lc $(COPT) rou1.c
rou2.o      : rou2.c $(IFILES)
   lc $(COPT) rou2.c
interface.o :  interface.c
   lc $(COPT) interface.c
#
# The protos include file is recreated thus:
#
protos : $(PFILES)


main_protos.h :   main.c
   lc $(POPT) -omain_protos.h -pr main
rou1_protos.h :   rou1.c
   lc $(POPT) -orou1_protos.h -pr rou1
rou2_protos.h :   rou2.c
   lc $(POPT) -orou2_protos.h -pr rou2

#
#  Finally get rid of the .o files
#
clean :
   DELETE main.o
   DELETE rou1.o
   DELETE rou2.o
   DELETE Interface.o


