// DabWrong compact shell (parametric, OpenSCAD 2021.01+)
// One small rectangular box: the Atom Matrix presses into the top,
// the GY-906-DCI sensor is enclosed beside it, its tube looking up
// through the top at a slight tilt. A push-in lid closes the bottom
// and holds the sensor board up. A small slip-on hood shades the lens.
//
// Parts: shell, lid, hood. Render one with -D 'part="shell"'.
// Units mm. Check the MEASURE values with calipers.

part = "assembly"; // assembly | shell | lid | hood | section | plate

$fn = 72;

// ---------- Atom Matrix (M5Stack docs: 24.0 x 24.0 x 13.8 mm) ----------
atom_w       = 24.0;
atom_h       = 13.8;
atom_fit     = 0.2;    // gap per side; ribs on two walls take up the rest
rib_r        = 0.6;    // crush ribs, trim with a knife if too tight
rib_in       = 0.35;
pocket_depth = 10;     // Atom stands 3.8 mm proud of the top
ledge_w      = 2.5;    // ledge the Atom rests on; centre of its back stays open
ledge_t      = 1.6;
usb_notch_w  = 13;     // slot in the end wall for the USB-C plug
grove_notch  = true;   // slot in the inner wall, if the Grove port faces the sensor

// ---------- GY-906-DCI board (MEASURE) ----------
pcb_l   = 17.0;        // Tinytronics 17 x 12; other sellers 16.5 x 11.5
pcb_w   = 12.0;
pcb_t   = 1.6;
bore_d  = 9.4;         // TO-39 base 8.9 mm, can 8.1 mm
can_h   = 20;          // MEASURE: tube height above the board
under_clear = 5;       // room under the board for the soldered wires
sensor_tilt = 12;      // degrees, leaning away from the Atom

// ---------- shell ----------
wall    = 2.0;
top_t   = 2.0;
part_t  = 1.6;         // wall between sensor bay and Atom
bay_x   = 22;
boss_od = 17;
lens_recess = 0.8;     // tube top sits this far below the top surface
cbore_d = 13.8 + 0.3;  // socket for the hood
cbore_h = 2.5;
corner_r = 3;

// ---------- lid ----------
lid_t   = 1.6;
lip_h   = 2.5;
lip_fit = 0.2;
riser_h = 0;           // add a solid plinth under the lid to lift the lens
pusher_od = 11;
pusher_id = 7.5;       // clears the sensor's own pins under the can

// ---------- hood ----------
hood_spigot_od = 13.8;
hood_od   = 17;
hood_ext  = 10;        // how far the hood rises past the top surface
hood_bore = bore_d + 2;
weep_w    = 3;

// ---------- derived ----------
s_in  = atom_w + 2*atom_fit;
W_in  = s_in;
W     = W_in + 2*wall;
px0   = wall + bay_x + part_t;              // Atom pocket starts here
L     = px0 + s_in + wall;
xa_off= wall + 9;                           // where the bore leaves the top
t     = sensor_tilt;
// distance along the axis from top surface down to the board's underside
z_bb  = lens_recess + can_h + pcb_t;
H     = ceil(z_bb*cos(t) + under_clear + (pcb_w/2+2.5)*sin(t) + 0.5);
z_l   = H - pocket_depth;                   // Atom seat height

echo(str("Shell outside: ", L, " x ", W, " x ", H + lid_t + riser_h, " mm (with lid)"));
echo(str("Lens about ", H + lid_t + riser_h - lens_recess, " mm above the desk; hood tip about ", H + lid_t + riser_h + hood_ext, " mm"));

module rbox(x, y, h, r) {
  translate([r, r, 0]) linear_extrude(h) offset(r) square([x-2*r, y-2*r]);
}
// sensor frame: origin where the axis leaves the top surface, +z along the axis
module sframe() { translate([xa_off, W/2, H]) rotate([0, -t, 0]) children(); }

module shell() {
  difference() {
    union() {
      difference() {
        rbox(L, W, H, corner_r);
        // hollow inside, open at the bottom
        translate([wall, wall, -1]) cube([L-2*wall, W_in, H - top_t + 1]);
      }
      // wall between sensor bay and Atom
      translate([wall + bay_x, wall, 0]) cube([part_t, W_in, H]);
      // tube boss hanging from the top, its lower face is the board seat
      intersection() {
        sframe() translate([0,0,-(lens_recess + can_h)]) cylinder(d=boss_od, h=can_h + 10);
        translate([wall, wall, 0]) cube([bay_x, W_in, H]);
      }
      // Atom ledge. It starts 0.5 mm inside the inner wall so the two fuse
      // into one solid; flush faces left a non-manifold edge in the STL.
      translate([px0, wall, z_l - ledge_t]) difference() {
        translate([-0.5, 0, 0]) cube([s_in + 0.5, W_in, ledge_t]);
        translate([ledge_w, ledge_w, -1]) cube([s_in - 2*ledge_w, W_in - 2*ledge_w, ledge_t + 2]);
      }
    }
    // Atom pocket, open to the top
    translate([px0, wall, z_l]) cube([s_in, W_in, pocket_depth + 1]);
    // USB-C slot in the end wall
    translate([L - wall - 1, W/2 - usb_notch_w/2, z_l - 4]) cube([wall + 2, usb_notch_w, pocket_depth + 5]);
    // Grove slot in the inner wall
    if (grove_notch)
      translate([wall + bay_x - 1, W/2 - usb_notch_w/2, z_l - 2]) cube([part_t + 2, usb_notch_w, pocket_depth + 3]);
    // wire pass at the bottom of the inner wall
    translate([wall + bay_x - 1, W/2 - 5, -1]) cube([part_t + 2, 10, 7]);
    // tube bore and hood socket
    sframe() {
      translate([0,0,-(lens_recess + can_h) - 1]) cylinder(d=bore_d, h=can_h + 20);
      translate([0,0,-cbore_h]) cylinder(d=cbore_d, h=cbore_h + 5);
    }
  }
  // crush ribs on the front and back pocket walls
  for (yy = [wall - (rib_r - rib_in), wall + W_in + (rib_r - rib_in)],
       xx = [px0 + s_in*0.3, px0 + s_in*0.7])
    translate([xx, yy, z_l]) cylinder(r=rib_r, h=pocket_depth - 0.5, $fn=16);
}

module lid() {
  translate([0, 0, -lid_t - riser_h]) rbox(L, W, lid_t + riser_h, corner_r);
  // lip that pushes into the shell
  difference() {
    translate([wall + lip_fit, wall + lip_fit, 0]) cube([L - 2*wall - 2*lip_fit, W_in - 2*lip_fit, lip_h]);
    translate([wall + lip_fit + 1.2, wall + lip_fit + 1.2, -1]) cube([L - 2*wall - 2*lip_fit - 2.4, W_in - 2*lip_fit - 2.4, lip_h + 2]);
    // gap where the inner wall comes down
    translate([wall + bay_x - 0.3, 0, -1]) cube([part_t + 0.6, W, lip_h + 2]);
  }
  // pusher that holds the board up against the boss
  intersection() {
    difference() {
      sframe() translate([0,0,-z_bb - 40]) cylinder(d=pusher_od, h=40);
      sframe() translate([0,0,-z_bb - 41]) cylinder(d=pusher_id, h=42);
    }
    translate([0, 0, 0]) cube([L, W, H]);
  }
}

module hood() {
  difference() {
    union() {
      cylinder(d=hood_spigot_od, h=cbore_h + 3);           // spigot into the socket
      difference() {                                        // collar and shade
        translate([0,0,cbore_h - 3]) cylinder(d=hood_od, h=hood_ext + 3);
        // underside follows the flat top of the shell, so it sits flush
        translate([0,0,cbore_h]) rotate([0, t, 0]) translate([-50,-50,-100]) cube([100,100,100]);
      }
    }
    translate([0,0,-1]) cylinder(d=hood_bore, h=cbore_h + hood_ext + 2);
    // weep slot on the low side, just above the top surface
    translate([-hood_od/2, 0, cbore_h + weep_w/2]) cube([hood_od, weep_w, weep_w], center=true);
  }
}

// ---------- dummies ----------
module atom_dummy() {
  color([0.15,0.15,0.15]) translate([-atom_w/2,-atom_w/2,0]) cube([atom_w, atom_w, atom_h-0.6]);
  color([0.85,0.85,0.85,0.6]) translate([-atom_w/2,-atom_w/2,atom_h-0.6]) cube([atom_w, atom_w, 0.6]);
  for (i=[-2:2], j=[-2:2]) color(([i,j]==[0,0]) ? [1,0.3,0.1] : [0.2,1,0.3])
    translate([i*4.2, j*4.2, atom_h-0.5]) cube([1.6,1.6,0.6], center=true);
}
module sensor_dummy() {
  sframe() {
    color([0.1,0.2,0.6]) translate([-pcb_w/2, -pcb_l/2, -z_bb]) cube([pcb_w, pcb_l, pcb_t]);
    color([0.05,0.05,0.05]) translate([0,0,-z_bb + pcb_t]) cylinder(d=8.1, h=can_h);
  }
}

module assembly(cut=false) {
  difference() {
    union() {
      color([0.95,0.55,0.15]) shell();
      color([0.3,0.55,0.9]) lid();
      color([0.85,0.2,0.2]) sframe() translate([0,0,-cbore_h]) hood();
      sensor_dummy();
      translate([px0 + s_in/2, W/2, z_l]) atom_dummy();
    }
    if (cut) translate([-10, W/2, -20]) cube([L + 20, W, 80]);
  }
}

module plate() {
  translate([0, 0, H]) mirror([0,0,1]) shell();              // top face down
  translate([0, W + 6, lid_t + riser_h]) lid();
  translate([L + 14, W/2, cbore_h + hood_ext]) mirror([0,0,1]) hood();  // rim down
}

if (part == "assembly") assembly();
else if (part == "section") assembly(true);
else if (part == "shell") translate([0,0,H]) mirror([0,0,1]) shell();  // print top face down
else if (part == "lid") translate([0,0,lid_t + riser_h]) lid();
else if (part == "hood") translate([0,0,cbore_h + hood_ext]) mirror([0,0,1]) hood();  // print rim down
else if (part == "plate") plate();
