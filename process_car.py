#!/usr/bin/env python3
"""
Process SEAT Leon FR photo - Pure polygon mask (no GrabCut).
Image: 3840x5120 (portrait). Car faces left (3-door hatch).
Correct coordinate ranges from scan data:
  Roof: y≈0.375-0.405
  Bottom sill: y≈0.624
  Front: x≈0.04
  Rear: x≈0.95
  Wheels: y≈0.64-0.78
"""

import cv2
import numpy as np
import os

img_path = "C:/EdenFR/car_original.jpg"
img_cv = cv2.imread(img_path)
h, w = img_cv.shape[:2]
print(f"Image: {w}x{h}")

car_polygon_rel = [
    # ===== TOP OUTLINE (front bumper up, across roof, down to rear) =====

    # Front bumper bottom (start)
    (0.050, 0.624),
    # Front bumper rising
    (0.042, 0.618),
    (0.040, 0.605),
    (0.040, 0.585),
    (0.042, 0.565),
    (0.048, 0.545),
    # Headlight / front corner
    (0.058, 0.528),
    (0.068, 0.515),
    (0.080, 0.503),
    (0.092, 0.493),
    # Hood line (going up-right)
    (0.108, 0.483),
    (0.125, 0.475),
    (0.145, 0.468),
    (0.165, 0.462),
    (0.185, 0.457),
    (0.205, 0.452),
    (0.225, 0.447),
    (0.245, 0.440),
    (0.255, 0.430),
    # A-pillar (windshield base to roof)
    (0.262, 0.420),
    (0.268, 0.410),
    (0.275, 0.398),
    (0.282, 0.390),
    (0.290, 0.382),
    (0.300, 0.378),
    (0.310, 0.379),
    (0.320, 0.382),
    (0.330, 0.386),
    # Roof line
    (0.340, 0.390),
    (0.360, 0.393),
    (0.380, 0.395),
    (0.400, 0.398),
    (0.420, 0.399),
    (0.440, 0.400),
    (0.460, 0.399),
    (0.480, 0.398),
    (0.500, 0.396),
    (0.520, 0.393),
    (0.540, 0.391),
    (0.560, 0.389),
    (0.580, 0.388),
    (0.600, 0.387),
    (0.620, 0.386),
    (0.640, 0.387),
    (0.660, 0.389),
    (0.680, 0.393),
    (0.700, 0.396),
    # C-pillar descent
    (0.710, 0.397),
    (0.720, 0.398),
    (0.730, 0.400),
    (0.740, 0.402),
    (0.750, 0.405),
    (0.760, 0.410),
    (0.770, 0.416),
    # Rear hatch / spoiler area
    (0.780, 0.424),
    (0.790, 0.430),
    (0.800, 0.432),
    (0.810, 0.430),
    # Rear hatch descending
    (0.820, 0.432),
    (0.830, 0.436),
    (0.840, 0.440),
    (0.850, 0.446),
    (0.860, 0.452),
    (0.870, 0.460),
    # Taillight / rear bumper
    (0.880, 0.470),
    (0.890, 0.482),
    (0.900, 0.496),
    (0.910, 0.512),
    (0.920, 0.530),
    (0.928, 0.550),
    (0.935, 0.572),
    (0.940, 0.595),
    (0.942, 0.615),
    (0.940, 0.624),

    # ===== UNDERSIDE (right to left) =====

    # --- Rear wheel arch ---
    (0.916, 0.626),
    (0.898, 0.630),
    (0.882, 0.640),
    (0.866, 0.650),
    (0.852, 0.662),
    (0.840, 0.678),
    (0.830, 0.696),
    (0.822, 0.714),
    (0.816, 0.732),
    (0.814, 0.748),
    (0.818, 0.762),
    (0.826, 0.772),
    (0.838, 0.776),
    (0.852, 0.772),
    (0.864, 0.762),
    (0.874, 0.746),
    (0.882, 0.728),
    (0.890, 0.708),
    (0.896, 0.688),
    (0.900, 0.668),
    (0.904, 0.648),
    (0.906, 0.628),

    # --- Sill between wheels ---
    (0.860, 0.624),
    (0.770, 0.624),
    (0.680, 0.624),
    (0.580, 0.624),
    (0.480, 0.624),
    (0.380, 0.624),

    # --- Front wheel arch ---
    (0.325, 0.626),
    (0.310, 0.630),
    (0.295, 0.642),
    (0.280, 0.654),
    (0.266, 0.670),
    (0.254, 0.688),
    (0.244, 0.706),
    (0.236, 0.724),
    (0.232, 0.740),
    (0.232, 0.754),
    (0.238, 0.766),
    (0.248, 0.772),
    (0.262, 0.770),
    (0.274, 0.760),
    (0.284, 0.744),
    (0.292, 0.726),
    (0.298, 0.706),
    (0.302, 0.688),
    (0.306, 0.668),
    (0.308, 0.650),
    (0.308, 0.628),

    # --- Front sill ---
    (0.260, 0.624),
    (0.200, 0.624),
    (0.150, 0.624),
    (0.120, 0.624),
    (0.090, 0.624),
    (0.060, 0.624),
    (0.050, 0.624),
]

# Convert to pixel coordinates
poly_pts = np.array([(int(x * w), int(y * h)) for x, y in car_polygon_rel], dtype=np.int32)

# Create mask from polygon
mask = np.zeros((h, w), dtype=np.uint8)
cv2.fillPoly(mask, [poly_pts], 255)

# --- Simple edge cleanup: remove bright pixels at very edge ---
gray = cv2.cvtColor(img_cv, cv2.COLOR_BGR2GRAY)
kernel = cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (7, 7))
eroded = cv2.erode(mask, kernel, iterations=1)
inner_edge = mask - eroded

# Remove bright background pixels at the polygon edge
# Threshold 160: windshield glass is ~130, background wall is ~170+
edge_refined = mask.copy()
remove = (inner_edge > 0) & (gray > 160)
edge_refined[remove] = 0

# Extra cleanup: remove pavement in wheel arch areas (lower threshold)
# Pavement has br~130-200 while tires are br<80
# Front wheel arch region
fw_region = np.zeros((h, w), dtype=bool)
fw_region[int(0.64*h):int(0.78*h), int(0.14*w):int(0.35*w)] = True
# Rear wheel arch region
rw_region = np.zeros((h, w), dtype=bool)
rw_region[int(0.64*h):int(0.78*h), int(0.66*w):int(0.92*w)] = True
# In wheel areas, remove pixels that are too bright for tire/wheel (br > 110)
wheel_remove = (fw_region | rw_region) & (inner_edge > 0) & (gray > 110)
edge_refined[wheel_remove] = 0

# Anti-alias the edges
mask_smooth = cv2.GaussianBlur(edge_refined.astype(np.float32), (5, 5), 1.5)
mask_final = np.clip(mask_smooth, 0, 255).astype(np.uint8)
mask_final[mask_final < 12] = 0
mask_final[mask_final > 243] = 255

print(f"Foreground pixels: {np.count_nonzero(mask_final)}")

# Apply mask
img_rgba = cv2.cvtColor(img_cv, cv2.COLOR_BGR2BGRA)
img_rgba[:, :, 3] = mask_final

# Crop to bounding box
coords = cv2.findNonZero(mask_final)
if coords is not None:
    bx, by, bw_c, bh_c = cv2.boundingRect(coords)
    pad = 3
    bx = max(0, bx - pad)
    by = max(0, by - pad)
    bw_c = min(w - bx, bw_c + 2*pad)
    bh_c = min(h - by, bh_c + 2*pad)
    img_rgba = img_rgba[by:by+bh_c, bx:bx+bw_c]
    print(f"Cropped: {img_rgba.shape[1]}x{img_rgba.shape[0]}")

# Resize
target_w = 580
ratio = target_w / img_rgba.shape[1]
target_h = int(img_rgba.shape[0] * ratio)
img_rgba = cv2.resize(img_rgba, (target_w, target_h), interpolation=cv2.INTER_LANCZOS4)
print(f"Final: {target_w}x{target_h}")

# Save
png_path = "C:/EdenFR/car_processed.png"
cv2.imwrite(png_path, img_rgba)
fsize = os.path.getsize(png_path)
print(f"Saved: {fsize} bytes ({fsize//1024} KB)")

# Generate C++ header
png_data = open(png_path, "rb").read()
header_path = "C:/EdenFR/src/CarImageData.h"
with open(header_path, "w") as f:
    f.write("#pragma once\n#include <cstdint>\n\n")
    f.write(f"// SEAT Leon FR 2015 cutout - {target_w}x{target_h} PNG\n")
    f.write(f"static const unsigned int carImageDataSize = {len(png_data)};\n")
    f.write("static const uint8_t carImageData[] = {\n")
    for i in range(0, len(png_data), 16):
        chunk = png_data[i:i+16]
        hex_vals = ", ".join(f"0x{b:02x}" for b in chunk)
        f.write(f"    {hex_vals},\n" if i+16 < len(png_data) else f"    {hex_vals}\n")
    f.write("};\n")

print(f"Header: {header_path}")
print("Done!")
