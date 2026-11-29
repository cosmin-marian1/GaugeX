// Turntable assembly for the demo GIF: body + back plate + bright-green
// display glass, so the projector can detect the screen ellipses per frame.
// Pass -D 'YAW=<deg>' to turn the model (camera stays front).
include <params.scad>
include <body.scad>
include <back_plate.scad>

YAW = is_undef(YAW) ? 0 : YAW;

module t_display() {
    color([0, 1, 0]) translate([0, 0, -3.0])
        cylinder(h = 1.5, d = DISPLAY_GLASS_D, $fn = 64);
    color([0.07, 0.08, 0.09]) translate([0, 0, -DISPLAY_TH - 1.5])
        cylinder(h = DISPLAY_TH - 1.5, d = DISPLAY_PCB_D, $fn = 64);
}

module t_displays() {
    for (i = [0:N_GAUGES-1]) {
        cx = (i - (N_GAUGES-1)/2) * TUBE_PITCH;
        translate([cx, 0, 0]) t_display();
    }
}

module assembly_tt() {
    color([0.32, 0.34, 0.37]) body();
    rotate([-TILT_ANGLE, 0, 0]) t_displays();
    color([0.42, 0.44, 0.47]) back_plate();
}

rotate([0, YAW, 0]) assembly_tt();
