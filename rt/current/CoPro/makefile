COPT = -dFPU -f8d -m3
POPT = -dDOPROTOS

OFILES1 = main.o interface.o rou1.o rou2.o rt.o 
LFILES = LIB:lcm881.lib LIB:amiga.lib LIB:lc.lib M:fpu.lib M:PDlib.lib M:Amihelp.lib M:amlib.lib 
IFILES = cpk.h includes.h
PFILES = main_protos.h rou1_protos.h rou2_protos.h rt_protos.h

#
# The executable 'cpk' depends on the object files
# Link these with the library files.
#
cpk         : $(OFILES1) 
   link FROM LIB:c.o LIB:tinymain.o $(OFILES1) TO cpk LIB $(LFILES) VERBOSE
   copy CPK user:mog/CoPro/CPK
#
# 'cpk.o' depends on the source file and its includes
#
main.o      : /main.c $(IFILES) # menudefs.h
   lc $(COPT) -omain.o /main.c
interface.o :  /interface.c
   lc $(COPT) -ointerface.o /interface.c
rou1.o :  /rou1.c $(IFILES) menudefs.h
   lc $(COPT) -orou1.o /rou1.c
rou2.o :  /rou2.c $(IFILES) # menudefs.h
   lc $(COPT) -orou2.o /rou2.c
rt.o :  /rt.c $(IFILES) menudefs.h
   lc $(COPT) -ort.o /rt.c
#
# The protos include file is recreated thus:
#
protos : $(PFILES)


main_protos.h :   /main.c
   lc $(POPT) -omain_protos.h -pr /main
rou1_protos.h :   /rou1.c
   lc $(POPT) -orou1_protos.h -pr /rou1
rou2_protos.h :   /rou2.c
   lc $(POPT) -orou2_protos.h -pr /rou2
rt_protos.h :   /rt.c
   lc $(POPT) -ort_protos.h -pr /rt

#
#  Finally get rid of the .o files
#
clean :
   DELETE main.o
   DELETE Interface.o
   DELETE rou1.o
   DELETE rou2.o
   DELETE rt.o

