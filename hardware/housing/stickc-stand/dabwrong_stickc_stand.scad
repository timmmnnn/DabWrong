// DabWrong StickC stand (parametric, OpenSCAD 2021.01+)
// A desk stand for the M5StickC Plus build that holds the GY-906-DCI
// sensor at the same height and angle under the banger every time, so a
// calibration stays valid from one session to the next.
//
//   stand : base plate, a leaned-back cradle for the StickC Plus and a
//           tilted tower for the sensor board, with a cable channel between
//   cap   : pushes into the tower, clamps the sensor board on its ledges
//           and carries the drip hood around the lens
//   gauge : slips over the hood; its tip marks where the bottom of the
//           banger goes. Set the rig up cold against it, then take it off.
//
// Render one part with -D 'part="stand"'. Units mm.
// Check the MEASURE values with calipers before printing.

part = "assembly"; // assembly | stand | cap | gauge | section | plate | gauge_set

$fn = 64;

// ---------- aim ----------
banger_h = 130;   // MEASURE: height of the bottom of the banger above the desk (Tim: 130)
beam_len = 60;    // lens to the bottom of the banger, along the beam (50 to 70)
tilt     = 12;    // beam leans this far from vertical, away from the StickC
fov      = 5;     // GY-906-DCI field of view, degrees

// ---------- M5StickC Plus (M5Stack: 48.0 x 24.0 x 13.5 mm) ----------
stick_l   = 48.0;
stick_w   = 24.0;
stick_t   = 13.5;
stick_fit = 0.4;  // total clearance across the width
lean      = 20;   // screen leans back this far from vertical
seat_h    = 18;   // room under the StickC for the Grove plug and its cable
seat_lip  = 2.5;  // lip under the back strip of the StickC's bottom end,
                  // clear of the USB-C and Grove sockets in the middle
side_depth = 4;   // side rails cover only the back 4 mm of each side,
                  // so the side buttons stay free
rail_h    = 40;   // how far up the side rails and back plate go

// ---------- GY-906-DCI board (MEASURE) ----------
pcb_l   = 17.0;   // listings: 17 x 11 to 17 x 12
pcb_w   = 12.0;
pcb_t   = 1.6;
pcb_fit = 0.6;    // total clearance each way
can_h   = 20;     // MEASURE: board top to the end of the black tube
bore_d  = 9.4;    // MEASURE: tube base flange (TO-39 is 8.9) + 0.5
top_h   = 3.0;    // room above the board for solder and pin stubs
under_h = 6;      // board bottom to the underside of the jumper plugs, folded
                  // flat under the board (Tim). 22 for plugs left straight down
ledge_w = 0.9;    // board ledges on the long sides ...
ledge_end = 4;    // ... stopping this far short of each end (header end)

// ---------- body ----------
base_t  = 6;
base_w  = 48;
wall    = 2.0;
plug_fit = 0.25;  // cap plug clearance per side
chan_w  = 6;      // cable channel in the base
chan_d  = 4;
hood_h  = 10;     // hood rises this far above the lens
hood_id = bore_d + 1;
hood_od = hood_id + 4;
weep_w  = 3;
lens_drop = 3;    // tower mouth sits this far below the lens

// ---------- gauge ----------
gauge_fit = 0.25;
gauge_rod = 5;

// ---------- derived ----------
cav_l = pcb_l + pcb_fit;          // across the tilt plane (y)
cav_w = pcb_w + pcb_fit;          // in the tilt plane (x)
out_l = cav_l + 2*wall;
out_w = cav_w + 2*wall;
z_board_top = -can_h;             // board top, in the lens frame
z_board_bot = -can_h - pcb_t;
z_mouth     = -lens_drop;
lens_z  = banger_h - beam_len*cos(tilt);
cx      = 24;                     // back-bottom line of the StickC, x
lens_x  = cx + 50;                // lens position, x
spot_x  = lens_x + beam_len*sin(tilt);
base_l  = lens_x + 8;
depth_needed = can_h + pcb_t + under_h;
depth_room   = (lens_z - (base_t - chan_d) - (out_w/2)*sin(tilt)) / cos(tilt);
spot_d  = 2*beam_len*tan(fov/2);

echo(str("Lens ", round(lens_z*10)/10, " mm above the desk; banger bottom ",
         banger_h, " mm up and ", round((spot_x)*10)/10, " mm from the front edge"));
echo(str("Spot on the banger about ", round(spot_d*10)/10, " mm across"));
echo(str("Base ", base_l, " x ", base_w, " mm"));
if (depth_room < depth_needed)
  echo(str("WARNING: only ", round(depth_room*10)/10, " mm below the lens but the sensor and its plugs need ",
           depth_needed, " mm. Lower beam_len, raise banger_h to your real value, or shorten under_h."));

// Lens frame: origin at the lens, +z along the beam, leaning toward +x.
module lframe() translate([lens_x, 0, lens_z]) rotate([0, tilt, 0]) children();

// StickC frame: origin at the back-bottom edge of the StickC, z up its
// length, -x out of the screen, leaned back by `lean`.
module sframe() translate([cx, 0, base_t + seat_h]) rotate([0, lean, 0]) children();

module rbox(s, r = 2) {   // rounded box, centred in x and y, from z=0
  linear_extrude(s[2]) offset(r) offset(-r) square([s[0], s[1]], center = true);
}

module base() {
  difference() {
    translate([0, -base_w/2, 0])
      linear_extrude(base_t) offset(4) offset(-4) square([base_l, base_w]);
    // cable channel from under the StickC to the tower
    translate([cx - 14, -chan_w/2, base_t - chan_d]) cube([lens_x - cx + 4, chan_w, chan_d + 1]);
  }
}

module cradle() {
  sframe() {
    // back plate
    translate([0, -(stick_w + stick_fit)/2 - wall, -9]) cube([3, stick_w + stick_fit + 2*wall, rail_h + 9]);
    // side rails, back strip of each side only
    for (s = [-1, 1])
      translate([-side_depth, s > 0 ? (stick_w + stick_fit)/2 : -(stick_w + stick_fit)/2 - wall, -3])
        cube([side_depth + 0.01, wall, rail_h + 3]);
    // seat lip under the back strip of the bottom end, with a sloped
    // underside so it prints without supports
    hull() {
      translate([-seat_lip, -(stick_w + stick_fit)/2, -3]) cube([seat_lip + 0.01, stick_w + stick_fit, 3]);
      translate([0, -(stick_w + stick_fit)/2, -3 - 2*seat_lip]) cube([0.01, stick_w + stick_fit, 0.01]);
    }
  }
  // wedge from the back plate down to the base
  hull() {
    sframe() translate([0, -(stick_w + stick_fit)/2 - wall, -3]) cube([3, stick_w + stick_fit + 2*wall, 22]);
    translate([cx - 1, -(stick_w + stick_fit)/2 - wall, 0]) cube([20, stick_w + stick_fit + 2*wall, base_t]);
  }
}

module tower_outer() {
  intersection() {
    lframe() translate([0, 0, -200]) rbox([out_w, out_l, 200 + z_mouth], 2);
    translate([0, -50, 0]) cube([400, 100, 400]);
  }
}

module tower_cavity() {
  // board well and the room below it, down into the cable channel
  intersection() {
    lframe() difference() {
      translate([0, 0, -200]) rbox([cav_w, cav_l, 200 + z_mouth + 1], 0.5);
      // ledges under the long edges of the board, clear of the header end
      for (s = [-1, 1])
        translate([s*(cav_w/2 - ledge_w/2), 0, z_board_bot - 3])
          cube([ledge_w + 0.01, cav_l - 2*ledge_end, 6], center = true);
    }
    translate([0, -50, base_t - chan_d]) cube([400, 100, 400]);
  }
  // passage from the bottom of the tower into the channel
  translate([lens_x - 25, -chan_w/2, base_t - chan_d]) cube([13, chan_w, chan_d + 6]);
}

module stand() {
  difference() {
    union() { base(); cradle(); tower_outer(); }
    tower_cavity();
    // keep the StickC's own space clear of the wedge and rails
    sframe() translate([-stick_t, -(stick_w + stick_fit)/2, 0]) cube([stick_t, stick_w + stick_fit, stick_l + 5]);
  }
}

module cap() {   // drawn in the lens frame
  difference() {
    union() {
      // plug: from the board up to the tower mouth
      translate([0, 0, z_board_top]) rbox([cav_w - 2*plug_fit, cav_l - 2*plug_fit, z_mouth - z_board_top + 0.01], 0.5);
      // collar: tapers from the plug to the round hood above the tower
      hull() {
        translate([0, 0, z_mouth]) rbox([cav_w - 2*plug_fit, cav_l - 2*plug_fit, 0.01], 0.5);
        translate([0, 0, z_mouth]) cylinder(d = hood_od, h = -z_mouth);
      }
      // hood
      cylinder(d = hood_od, h = hood_h);
    }
    // underside relief over the board, leaving two pads on the long sides
    difference() {
      translate([0, 0, z_board_top - 1]) rbox([cav_w + 1, cav_l + 1, top_h + 1], 0.1);
      for (s = [-1, 1])
        translate([s*(cav_w/2 - plug_fit - 0.6), 0, z_board_top + top_h/2])
          cube([1.2, cav_l - 2*ledge_end, top_h + 2], center = true);
    }
    // tube bore and hood bore
    translate([0, 0, z_board_top - 1]) cylinder(d = bore_d, h = -z_board_top + 1.01);
    cylinder(d = hood_id, h = hood_h + 1);
    // weep slot on the low side of the hood (+x, away from the StickC)
    translate([hood_id/2 - 1, -weep_w/2, -0.01]) cube([hood_od, weep_w, 2]);
  }
}

module gauge() {   // drawn in the lens frame
  sl = 8;
  difference() {
    translate([0, 0, hood_h - sl]) cylinder(d = hood_od + 2*gauge_fit + 3.2, h = sl + 2);
    translate([0, 0, hood_h - sl - 1]) cylinder(d = hood_od + 2*gauge_fit, h = sl + 1);
  }
  translate([0, 0, hood_h + 1.9]) cylinder(d = gauge_rod, h = beam_len - hood_h - 1.9 - gauge_rod/2);
  translate([0, 0, beam_len - gauge_rod/2]) sphere(d = gauge_rod);
}

// stand-ins for the bought parts (pictures and fit checks only)
module stickc_body() sframe() translate([-stick_t, -stick_w/2, 0]) {
  color("#d9d9d9") cube([stick_t, stick_w, stick_l]);
  color("#111") translate([-0.01, 3, 18]) cube([0.2, stick_w - 6, 26]);   // screen
  color("#ddd") translate([-0.3, stick_w/2 - 5, 5]) cube([0.4, 10, 7]);   // button A
}
module sensor_body() lframe() {
  color("#1f6b3a") translate([-pcb_w/2, -pcb_l/2, z_board_bot]) cube([pcb_w, pcb_l, pcb_t]);
  color("#222") translate([0, 0, z_board_top]) cylinder(d = 8.9, h = can_h);
}
module banger_mark() color("#9cc7ff", 0.5) lframe() translate([0, 0, beam_len]) {
  translate([0, 0, 11]) sphere(d = 22);   // banger bowl, its bottom at the end of the beam
}

if (part == "stand") stand();
if (part == "cap") cap_print();
if (part == "gauge") gauge_print();
if (part == "assembly") assembly();
if (part == "gauge_set") { assembly(); color("#f2c14e") lframe() gauge(); }
if (part == "section") difference() { assembly(); color("#5a5a5a") translate([-10, 0, -10]) cube([300, 100, 300]); }
if (part == "plate") {
  stand();
  translate([base_l + 16, 14, 0]) cap_print();
  translate([base_l + 16, -14, 0]) gauge_print();
}

module cap_print() translate([0, 0, hood_h]) rotate([180, 0, 0]) cap();   // hood rim down
module gauge_print() translate([0, 0, -(hood_h - 8)]) gauge();      // sleeve end down

module assembly() {
  color("#f28c28") stand();
  color("#e53935") lframe() cap();
  stickc_body();
  sensor_body();
  banger_mark();
}
