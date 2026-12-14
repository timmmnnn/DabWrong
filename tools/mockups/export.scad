use <../../hardware/housing/dabwrong_shell.scad>
which = "shell";
if (which=="shell") shell();
if (which=="lid") lid();
if (which=="hood") sframe() translate([0,0,-2.5]) hood();
if (which=="pcb") sframe() translate([-6, -8.5, -22.4]) cube([12, 17, 1.6]);
if (which=="can") sframe() translate([0,0,-22.4+1.6]) { cylinder(d=8.9,h=1.2,$fn=64); cylinder(d=8.1,h=20,$fn=64); }
