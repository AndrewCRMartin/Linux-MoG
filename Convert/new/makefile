# COPT = -ff -r0 -b0
# COPT = -r0 -b0 -v
# COPT = -f8
COPT =
POPT = -dDOPROTOS

OFILES1 = main.o interface.o rou1.o rou2.o
# LFILES = LIB:lcmffp.lib LIB:amiga.lib LIB:sc.lib PDlib.lib
LFILES = LIB:scm.lib LIB:amiga.lib LIB:sc.lib M:PDlib.lib M:Amihelp.lib M:amlib.lib M:biop.lib
IFILES = convert.h includes.h
PFILES = main_protos.h rou1_protos.h rou2_protos.h

#
# The executable 'convert' depends on the object files
# Link these with the library files.
#
convert         : $(OFILES1) 
   slink FROM LIB:c.o LIB:tinymain.o $(OFILES1) TO convert LIB $(LFILES) VERBOSE
#   copy Convert user:mog/distribution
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


