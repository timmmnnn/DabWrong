// DabWrong housing and sensor mount (parametric, OpenSCAD 2021.01+)
// Parts: base (Atom Matrix cradle + tilted sensor cup), sensor pod,
// pod cap, drip hood. Render one part at a time with -D 'part="base"'.
//
// Units mm. Check the "MEASURE" values with calipers once the parts arrive.

part = "assembly"; // assembly | base | pod | cap | hood | plate

$fn = 72;

// ---------- M5Stack Atom Matrix (M5Stack docs: 24.0 x 24.0 x 13.8 mm) ----------
atom_w      = 24.0;
atom_h      = 13.8;
atom_fit    = 0.35;   // gap each way around the Atom; raise if too tight
cradle_wall = 2.4;
cradle_depth= 8.0;    // how deep the Atom sits; 13.8 - 8 = 5.8 mm stands proud
corner_leg  = 5.0;    // length of each L-shaped corner post; sides open between
ledge       = 3.0;    // support ledge under the Atom's edges; centre of back is open
floor_t     = 1.6;
cradle_tilt = 30;     // LED face tilted toward you (degrees)
sep         = 55;     // sensor axis to Atom centre, keeps the Atom out of the heat

// ---------- GY-906-DCI board (MEASURE) ----------
pcb_l   = 17.0;       // Tinytronics: 17 x 12 mm; other sellers: 16.5 x 11.5 mm
pcb_w   = 12.0;
pcb_t   = 1.6;
can_max_offset = 2.5; // how far the can may sit off the board centre
underside_clear = 2.5;// parts on the underside of the board
bore_d  = 9.4;        // TO-39 base is 8.9 mm across (can 8.1 mm); 0.5 mm clearance
can_h   = 20;         // MEASURE: height of the black tube above the board
plug_cavity = 17;     // room under the board: header spacer 2.5 + Dupont plug 14
                      // set to 6 if you solder the Grove wires straight to the pads

// ---------- sensor pod ----------
pod_wall  = 2.0;
pocket_d  = sqrt(pow(pcb_l+0.5,2)+pow(pcb_w+0.5,2)) + 2*can_max_offset; // ~26.6
pod_od    = pocket_d + 2*pod_wall;
roof_t    = 2.0;
neck_wall = 2.4;
neck_od   = bore_d + 2*neck_wall;
cap_insert= 3.0;
cap_flange= 1.2;
cav_h     = cap_insert + plug_cavity + underside_clear + pcb_t + 0.3; // PCB top here
neck_top  = cav_h + can_h;     // level with the top of the tube
sensor_tilt = 12;              // degrees off vertical, leaning away from the Atom

// ---------- drip hood ----------
hood_fit     = 0.3;
hood_wall    = 1.8;
hood_overlap = 10;
hood_ext     = 12;             // how far the hood reaches past the lens
hood_bore    = bore_d + 2;     // well outside the 5 degree view at this length
weep_w       = 3.0;

// ---------- base ----------
base_t   = 5;
boss_d   = 40;
boss_h   = 10;                 // raise to lift the lens; lens height is printed in the console
cup_h    = 8;
cup_fit  = 0.5;
collar_od= pod_od + cup_fit + 2*2.4;
slot_w   = 11;                 // wire slot and groove width
groove_d = 2.5;
base_x0  = -boss_d/2 - 4;
base_x1  = sep + (atom_w + 2*cradle_wall)/2 + 4;
base_y   = 48;
cradle_z = base_t + 10;
foot_d   = 10.5; foot_h = 1.0; // recesses for 10 mm rubber bumpers

// ---------- derived info ----------
lens_h = boss_h + cap_flange + neck_top*cos(sensor_tilt); // approx, above desk
echo(str("Pod outer diameter: ", pod_od, " mm"));
echo(str("Lens height above desk (approx): ", lens_h, " mm"));
echo(str("Hood tip height above desk (approx): ", lens_h + hood_ext*cos(sensor_tilt), " mm"));
echo(str("Aim point is ", 60*tan(sensor_tilt), " mm sideways from the lens at 60 mm up"));

module rrect(x, y, h, r=5) {
  linear_extrude(h) offset(r) square([x-2*r, y-2*r], center=true);
}

// ================= SENSOR POD (printed upright, neck up) =================
module pod() {
  difference() {
    union() {
      cylinder(d=pod_od, h=cav_h + roof_t);
      // 45 degree shoulder so the neck prints without support
      translate([0,0,cav_h + roof_t - 0.01])
        cylinder(d1=pod_od, d2=neck_od, h=(pod_od-neck_od)/2);
      cylinder(d=neck_od, h=neck_top);
    }
    translate([0,0,-0.1]) cylinder(d=pocket_d, h=cav_h + 0.1);  // board + plugs
    translate([0,0,-1]) cylinder(d=bore_d, h=neck_top + 2);      // tube bore
    // small chamfer at the bore mouth
    translate([0,0,neck_top-1]) cylinder(d1=bore_d, d2=bore_d+2, h=1.01);
  }
}

// ================= POD CAP (push-in, wires out the middle) =================
module cap() {
  difference() {
    union() {
      cylinder(d=pod_od, h=cap_flange);
      cylinder(d=pocket_d - 0.3, h=cap_flange + cap_insert);
    }
    translate([0,0,-1]) linear_extrude(10) offset(1.5) square([12-3, 5-3], center=true);
    // grip notch to pull it out with a fingernail
    translate([pod_od/2, 0, -0.1]) cylinder(d=4, h=cap_flange+0.2);
  }
}

// ================= DRIP HOOD (slips over the neck, sits on its top) =================
module hood() {
  id_sleeve = neck_od + hood_fit;
  od = id_sleeve + 2*hood_wall;
  lip = 1.6;
  difference() {
    cylinder(d=od, h=hood_overlap + lip + hood_ext);
    translate([0,0,-0.1]) cylinder(d=id_sleeve, h=hood_overlap + 0.1);
    translate([0,0,-1]) cylinder(d=hood_bore, h=hood_overlap + lip + hood_ext + 2);
    // weep slot on the low side (the hood leans toward -X)
    translate([-od/2, 0, hood_overlap + lip + weep_w/2])
      cube([od, weep_w, weep_w], center=true);
  }
}

// ================= BASE =================
module tilted_cup_frame() {
  translate([0,0,boss_h]) rotate([0,-sensor_tilt,0]) children();
}
module cradle_frame() {
  translate([sep,0,cradle_z]) rotate([cradle_tilt,0,0]) children();
}

s_in  = atom_w + atom_fit*2;
s_out = s_in + 2*cradle_wall;

module cradle_cuts() {
  // Atom pocket
  translate([-s_in/2, -s_in/2, 0]) cube([s_in, s_in, 50]);
  // open sides between corner posts (USB-C, Grove, pins on any side)
  gap = s_in - 2*corner_leg;
  for (a=[0,90]) rotate([0,0,a]) {
    translate([-gap/2, -s_out, -floor_t - 2]) cube([gap, 2*s_out, 60]);
  }
  // open back, only an edge ledge holds the Atom
  // (14 mm deep, room for a plug on the back and the cable bend into the groove)
  translate([-(s_in-2*ledge)/2, -(s_in-2*ledge)/2, -14]) cube([s_in-2*ledge, s_in-2*ledge, 60]);
}

module base() {
  difference() {
    union() {
      // plate
      translate([(base_x0+base_x1)/2, 0, 0]) rrect(base_x1-base_x0, base_y, base_t);
      // sensor boss rising into the tilted cup
      hull() {
        cylinder(d=boss_d, h=base_t);
        tilted_cup_frame() cylinder(d=collar_od, h=0.01);
      }
      tilted_cup_frame() cylinder(d=collar_od, h=cup_h);
      // Atom cradle on its wedge
      hull() {
        translate([sep - s_out/2, -s_out/2*cos(cradle_tilt) - 2, 0]) cube([s_out, s_out*cos(cradle_tilt) + 4, base_t]);
        cradle_frame() translate([-s_out/2, -s_out/2, -floor_t]) cube([s_out, s_out, 0.01]);
      }
      cradle_frame() translate([-s_out/2, -s_out/2, -floor_t]) cube([s_out, s_out, floor_t + cradle_depth]);
    }
    // pod socket
    tilted_cup_frame() translate([0,0,0.01]) cylinder(d=pod_od + cup_fit, h=cup_h + 1);
    // wire path: down from the cup centre, along the groove, under the cradle
    translate([-slot_w/2, -slot_w/2, base_t - groove_d]) cube([sep - s_in/2 + ledge + slot_w/2 + 1, slot_w, boss_h + 30]);
    // Atom cradle openings, kept above the plate floor
    intersection() {
      cradle_frame() cradle_cuts();
      translate([base_x0-10, -100, base_t]) cube([300, 200, 100]);
    }
    // rubber-foot recesses underneath
    for (p = [[base_x0+8, -base_y/2+8], [base_x0+8, base_y/2-8],
              [base_x1-8, -base_y/2+8], [base_x1-8, base_y/2-8]])
      translate([p[0], p[1], -0.01]) cylinder(d=foot_d, h=foot_h);
  }
}

// ================= DUMMIES FOR THE ASSEMBLY VIEW =================
module atom_dummy() {
  color([0.15,0.15,0.15]) translate([-atom_w/2,-atom_w/2,0]) cube([atom_w, atom_w, atom_h-0.6]);
  color([0.85,0.85,0.85,0.5]) translate([-atom_w/2,-atom_w/2,atom_h-0.6]) cube([atom_w, atom_w, 0.6]);
  for (i=[-2:2], j=[-2:2]) color(([i,j]==[0,0]) ? [1,0.3,0.1] : [0.2,1,0.3])
    translate([i*4.2, j*4.2, atom_h-0.5]) cube([1.6,1.6,0.6], center=true);
}
module sensor_dummy() {
  z_pcb = cav_h - pcb_t;
  color([0.1,0.2,0.6]) translate([-pcb_l/2,-pcb_w/2,z_pcb]) cube([pcb_l, pcb_w, pcb_t]);
  color([0.25,0.25,0.25]) translate([0,0,cav_h]) cylinder(d=8.9, h=0.8);
  color([0.05,0.05,0.05]) translate([0,0,cav_h]) cylinder(d=8.1, h=can_h);
}

module assembly() {
  color([0.95,0.55,0.15]) base();
  tilted_cup_frame() {
    color([0.3,0.55,0.9]) translate([0,0,cap_flange]) { pod(); sensor_dummy(); }
    color([0.25,0.45,0.75]) cap();
    color([0.9,0.2,0.2]) translate([0,0,cap_flange + neck_top - hood_overlap]) hood();
  }
  cradle_frame() translate([0,0,0]) atom_dummy();
}

// all printable parts laid out flat on one plate
module plate() {
  base();
  translate([-5, base_y/2 + pod_od/2 + 6, 0]) pod();
  translate([pod_od + 3, base_y/2 + pod_od/2 + 6, 0]) cap();
  translate([2*pod_od + 6, base_y/2 + pod_od/2 + 6, 0]) hood();
}

if (part == "assembly") assembly();
else if (part == "base") base();
else if (part == "pod") pod();
else if (part == "cap") cap();
else if (part == "hood") hood();
else if (part == "plate") plate();
