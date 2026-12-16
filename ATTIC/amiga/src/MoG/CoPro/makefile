#
#  makefile to create a maths coprocessor 68030 optimised version of MoG
#
#

COPT = MATH=8 DEFINE=FPU CODE=FAR CPU=68030 PRECISION=DOUBLE OBJNAME=user:mog/current/copro/
POPT = DEFINE=DOPROTOS GENPROTO

OFILES1 = main.o interface.o gadgets.o rou1.o rou2a.o rou2b.o rou3.o fileio.o usersource.o
IFILES = mog.h includes.h
PFILES = main_protos.h FileIO_protos.h rou1_protos.h rou2a_protos.h rou2b_protos.h rou3_protos.h usersource_protos.h 

#
# The executable 'mog' depends on the object files
# Link these with the library files.
#
mog         : $(OFILES1) 
   slink with linkfile
   copy MoG user:mog/CoPro/MoG

#
# 'mog.o' depends on the source file and its includes
#
main.o      : /main.c $(IFILES) menudefs.h
   sc $(COPT) /main.c
interface.o :  /interface.c
   sc $(COPT) /interface.c
rou1.o :  /rou1.c $(IFILES) menudefs.h
   sc $(COPT) /rou1.c
rou2a.o :  /rou2a.c $(IFILES) menudefs.h
   sc $(COPT) /rou2a.c
rou2b.o :  /rou2b.c $(IFILES) menudefs.h
   sc $(COPT) /rou2b.c
rou3.o :  /rou3.c $(IFILES)
   sc $(COPT) /rou3.c
fileio.o : /fileio.c $(IFILES)
   sc $(COPT) /fileio.c
gadgets.o : /gadgets.c
   sc $(COPT) /gadgets.c
usersource.o : /usersource.c
   sc $(COPT) /usersource.c
#
# The protos include file is recreated thus:
#
protos : $(PFILES)


main_protos.h :   /main.c
   sc $(POPT) OBJNAME=main_protos.h /main
FileIO_protos.h :   /FileIO.c
   sc $(POPT) OBJNAME=FileIO_protos.h /FileIO
rou1_protos.h :   /rou1.c
   sc $(POPT) OBJNAME=rou1_protos.h /rou1
rou2a_protos.h :   /rou2a.c
   sc $(POPT) OBJNAME=rou2a_protos.h /rou2a
rou2b_protos.h :   /rou2b.c
   sc $(POPT) OBJNAME=rou2b_protos.h /rou2b
rou3_protos.h :   /rou3.c
   sc $(POPT) OBJNAME=rou3_protos.h /rou3
usersource_protos.h : /usersource.c
   sc $(POPT) OBJNAME=usersource_protos.h /usersource.c

#
#  Finally get rid of the .o files
#
clean :
   DELETE main.o
   DELETE Interface.o
   DELETE rou1.o
   DELETE rou2a.o
   DELETE rou2b.o
   DELETE rou3.o
   DELETE FileIO.o
   DELETE gadgets.o
   DELETE usersource.o

