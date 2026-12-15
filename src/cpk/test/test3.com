size 4
ypos 200
back 0.05 0.05 0.05
PDB user:mog/current/data/test2.pdb
render rt
save newtest1.iff
PDB user:mog/current/data/h3cgen.pdb
render rt
save newtest2.iff
quit
