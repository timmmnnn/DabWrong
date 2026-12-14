// Fit check for the DabWrong shell. Each case renders the overlap between
// two parts in their assembled positions. An empty result means they don't
// collide; touching faces give zero volume and also pass.
// Run by tools/housing/export.sh. Pass the same -D overrides as the export.

include <dabwrong_shell.scad>

part  = "none";   // stop the main file drawing anything
which = "lid";    // lid | hood | sensor | sensor_lid

// stand-in GY-906-DCI: board and tube, shrunk 0.05 mm so contact isn't a clash
module sensor_body(e = 0.05) sframe() {
  translate([-pcb_w/2 + e, -pcb_l/2 + e, -z_bb + e]) cube([pcb_w - 2*e, pcb_l - 2*e, pcb_t - 2*e]);
  translate([0, 0, -z_bb + pcb_t]) cylinder(d = 8.9, h = 0.6);   // TO-39 base flange
  translate([0, 0, -z_bb + pcb_t]) cylinder(d = 8.1, h = can_h - e);
}

if (which == "lid")        intersection() { shell(); lid(); }
if (which == "hood")       intersection() { shell(); sframe() translate([0, 0, -cbore_h]) hood(); }
if (which == "sensor")     intersection() { shell(); sensor_body(); }
if (which == "sensor_lid") intersection() { lid(); sensor_body(); }
