// Fit check for the DabWrong StickC stand. Each case renders the overlap
// between two parts in their assembled positions. An empty result means
// they don't collide; touching faces give zero volume and also pass.
// Run by tools/housing/export_stickc_stand.sh with the same -D overrides.

include <dabwrong_stickc_stand.scad>

part  = "none";
which = "cap";    // cap | sensor | sensor_cap | stickc | gauge

// stand-ins shrunk 0.05 mm so contact isn't a clash
module sensor_fit(e = 0.05) lframe() {
  translate([-pcb_w/2 + e, -pcb_l/2 + e, z_board_bot + e]) cube([pcb_w - 2*e, pcb_l - 2*e, pcb_t - 2*e]);
  translate([0, 0, z_board_top]) cylinder(d = 8.9, h = 0.6);   // TO-39 base flange
  translate([0, 0, z_board_top]) cylinder(d = 8.1, h = can_h - e);
}
module stickc_fit(e = 0.05) sframe()
  translate([-stick_t + e, -stick_w/2 + e, e]) cube([stick_t - 2*e, stick_w - 2*e, stick_l - 2*e]);

if (which == "cap")        intersection() { stand(); lframe() cap(); }
if (which == "sensor")     intersection() { stand(); sensor_fit(); }
if (which == "sensor_cap") intersection() { lframe() cap(); sensor_fit(); }
if (which == "stickc")     intersection() { stand(); stickc_fit(); }
if (which == "gauge")      intersection() { lframe() cap(); lframe() gauge(); }
