# HyprlandHdrFix
A fix for Hyprland HDR

## Usage

You will need to change the paths in the [luminance.c](luminance.c) to your corresponding paths and also make a monitors.lua like this.


    hl.monitor({
     output = "eDP-1",
     mode = "preferred",
     position = "auto",
        scale = "1.20",
        cm = "hdr",
        bitdepth = 10,
        sdrbrightness = 1.4,
        sdrsaturation = 1.35,
        sdr_max_luminance = 136,})

The script will update the sdr_max_luminance automatically based on the current monitor brightness.

