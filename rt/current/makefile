# COPT = -ff -r0 -b0
# COPT = -r0 -b0 -v
# COPT = -f8
# COPT = -d3 -f8 -dFPU
COPT = -d3
POPT = -dDOPROTOS

OFILES1 = main.o interface.o rou1.o rou2.o rt.o 
# LFILES = LIB:lcmffp.lib LIB:amiga.lib LIB:lc.lib PDlib.lib
LFILES = LIB:lcm.lib LIB:amiga.lib LIB:lc.lib M:PDlib.lib M:Amihelp.lib M:amlib.lib M:biop.lib m:maths.lib
# LFILES = LIB:lcm881.lib LIB:amiga.lib LIB:lc.lib M:PDlib.lib M:Amihelpfpu.lib M:amlibfpu.lib M:biopfpu.lib m:mathsfpu.lib
IFILES = cpk.h includes.h
PFILES = main_protos.h rou1_protos.h rou2_protos.h rt_protos.h

#
# The executable 'cpk' depends on the object files
# Link these with the library files.
#
cpk         : $(OFILES1) 
   link FROM LIB:c.o LIB:tinymain.o $(OFILES1) TO cpk LIB $(LFILES) VERBOSE

#
# 'cpk.o' depends on the source file and its includes
#
main.o      : main.c $(IFILES) # menudefs.h
   lc $(COPT) main.c
interface.o :  interface.c
   lc $(COPT) interface.c
rou1.o :  rou1.c $(IFILES) menudefs.h
   lc $(COPT) rou1.c
rou2.o :  rou2.c $(IFILES) # menudefs.h
   lc $(COPT) rou2.c
rt.o :  rt.c $(IFILES) menudefs.h
   lc $(COPT) rt.c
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
rt_protos.h :   rt.c
   lc $(POPT) -ort_protos.h -pr rt

#
#  Finally get rid of the .o files
#
clean :
   DELETE mog.o
   DELETE Interface.o
   DELETE rou1.o
   DELETE rou2.o
   DELETE rt.o

