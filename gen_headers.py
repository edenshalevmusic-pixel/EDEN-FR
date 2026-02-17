#!/usr/bin/env python3
"""Generate C++ headers for car body and wheel images."""
import os

def gen_header(png_path, header_path, var_name, description):
    png_data = open(png_path, "rb").read()
    with open(header_path, "w") as f:
        f.write("#pragma once\n#include <cstdint>\n\n")
        f.write(f"// {description}\n")
        f.write(f"static const unsigned int {var_name}Size = {len(png_data)};\n")
        f.write(f"static const uint8_t {var_name}[] = {{\n")
        for i in range(0, len(png_data), 16):
            chunk = png_data[i:i+16]
            hex_vals = ", ".join(f"0x{b:02x}" for b in chunk)
            f.write(f"    {hex_vals},\n" if i+16 < len(png_data) else f"    {hex_vals}\n")
        f.write("};\n")
    fsize = os.path.getsize(header_path)
    print(f"{header_path}: {fsize//1024} KB ({len(png_data)} bytes PNG)")

gen_header("C:/EdenFR/car_body.png", "C:/EdenFR/src/CarImageData.h",
           "carImageData", "SEAT Leon FR 2015 - car body without wheels")

gen_header("C:/EdenFR/wheel_front_final.png", "C:/EdenFR/src/WheelFrontData.h",
           "wheelFrontData", "SEAT Leon FR 2015 - front wheel (circular)")

gen_header("C:/EdenFR/wheel_rear_final.png", "C:/EdenFR/src/WheelRearData.h",
           "wheelRearData", "SEAT Leon FR 2015 - rear wheel (circular)")

print("Done!")
