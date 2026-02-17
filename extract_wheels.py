#!/usr/bin/env python3
"""
Extract wheels from car photo as separate circular images,
and create car body with wheels removed (inpainted).
"""
import cv2
import numpy as np
import os

img_path = "C:/EdenFR/car_original.jpg"
img = cv2.imread(img_path)
h, w = img.shape[:2]
print(f"Image: {w}x{h}")

# From scan data, wheel centers and radii (relative coordinates):
# Front wheel: center ~(0.270, 0.715), radius ~0.055 (in x-units)
# Rear wheel: center ~(0.850, 0.715), radius ~0.055

# Let's do a precise scan to find exact wheel centers
gray = cv2.cvtColor(img, cv2.COLOR_BGR2GRAY)

# Front wheel - scan for darkest circular region around expected center
# The wheel hub/center is the darkest point
print("\n=== FRONT WHEEL PRECISE CENTER ===")
# Scan brightness in the front wheel area
min_br = 255
min_pos = (0, 0)
for ry_100 in range(680, 760):
    ry = ry_100 / 1000.0
    for rx_100 in range(220, 310):
        rx = rx_100 / 1000.0
        y_px = int(ry * h)
        x_px = int(rx * w)
        # Average a small area
        region = gray[max(0,y_px-5):y_px+5, max(0,x_px-5):x_px+5]
        avg_br = np.mean(region)
        if avg_br < min_br:
            min_br = avg_br
            min_pos = (rx, ry)

print(f"  Darkest point: x={min_pos[0]:.3f}, y={min_pos[1]:.3f}, br={min_br:.0f}")

# For the wheel, let's find the actual circular boundary
# Scan outward from center in 8 directions to find where brightness jumps
def find_wheel_radius(gray, cx_rel, cy_rel, w, h):
    """Find wheel radius by scanning outward from center."""
    cx = int(cx_rel * w)
    cy = int(cy_rel * h)
    radii = []
    for angle_deg in range(0, 360, 15):
        angle = np.radians(angle_deg)
        for r in range(10, int(0.08 * w)):
            x = int(cx + r * np.cos(angle))
            y = int(cy + r * np.sin(angle))
            if 0 <= x < w and 0 <= y < h:
                br = int(gray[y, x])
                # Wheel edge: transition from dark (<100) to bright (>150)
                if br > 160:
                    radii.append(r)
                    break
    if radii:
        # Use median to filter outliers
        return int(np.median(radii))
    return int(0.05 * w)

# Get front wheel center more precisely using Hough circles
# First, let's just use our scan data and manually set good values
# From the polygon data:
# Front wheel arch: spans x=0.232-0.308, y=0.628-0.776
# Center approx: x=0.270, y=0.702
# Rear wheel arch: spans x=0.814-0.906, y=0.628-0.776
# Center approx: x=0.860, y=0.702

# These are the arch boundaries. The actual wheel center is inside.
# Let's use Hough Circle detection for precision
wheel_area_front = gray[int(0.63*h):int(0.79*h), int(0.18*w):int(0.36*w)]
wheel_area_rear = gray[int(0.63*h):int(0.79*h), int(0.76*w):int(0.94*w)]

# Blur for Hough
front_blur = cv2.GaussianBlur(wheel_area_front, (9, 9), 2)
rear_blur = cv2.GaussianBlur(wheel_area_rear, (9, 9), 2)

# Try Hough circles
min_r = int(0.03 * w)  # ~115 px
max_r = int(0.06 * w)  # ~230 px

circles_f = cv2.HoughCircles(front_blur, cv2.HOUGH_GRADIENT, 1.2, 100,
                              param1=80, param2=40, minRadius=min_r, maxRadius=max_r)
circles_r = cv2.HoughCircles(rear_blur, cv2.HOUGH_GRADIENT, 1.2, 100,
                              param1=80, param2=40, minRadius=min_r, maxRadius=max_r)

if circles_f is not None:
    c = circles_f[0][0]
    # Convert back to full image coordinates
    fx = (c[0] + 0.18*w) / w
    fy = (c[1] + 0.63*h) / h
    fr = c[2] / w
    print(f"Front wheel Hough: center=({fx:.4f}, {fy:.4f}), radius={fr:.4f} ({c[2]:.0f}px)")
else:
    print("Front wheel: Hough failed, using manual estimate")
    fx, fy, fr = 0.270, 0.710, 0.050

if circles_r is not None:
    c = circles_r[0][0]
    rx_c = (c[0] + 0.76*w) / w
    ry_c = (c[1] + 0.63*h) / h
    rr = c[2] / w
    print(f"Rear wheel Hough: center=({rx_c:.4f}, {ry_c:.4f}), radius={rr:.4f} ({c[2]:.0f}px)")
else:
    print("Rear wheel: Hough failed, using manual estimate")
    rx_c, ry_c, rr = 0.855, 0.710, 0.050

# Use slightly generous radius to capture full wheel including tire
# Add ~15% padding
fr_padded = fr * 1.15
rr_padded = rr * 1.15

print(f"\nFront wheel: center=({fx:.4f}, {fy:.4f}), radius={fr_padded:.4f}")
print(f"Rear wheel: center=({rx_c:.4f}, {ry_c:.4f}), radius={rr_padded:.4f}")

# Extract wheel images as squares with alpha channel (circular mask)
def extract_wheel(img, cx_rel, cy_rel, radius_rel, w, h, name):
    """Extract a wheel as a circular RGBA image."""
    cx = int(cx_rel * w)
    cy = int(cy_rel * h)
    r = int(radius_rel * w)

    # Crop square region around wheel
    x1 = max(0, cx - r)
    y1 = max(0, cy - r)
    x2 = min(w, cx + r)
    y2 = min(h, cy + r)

    crop = img[y1:y2, x1:x2].copy()
    crop_h, crop_w = crop.shape[:2]

    # Make it square (use the larger dimension)
    size = max(crop_w, crop_h)
    square = np.zeros((size, size, 3), dtype=np.uint8)
    ox = (size - crop_w) // 2
    oy = (size - crop_h) // 2
    square[oy:oy+crop_h, ox:ox+crop_w] = crop

    # Create circular alpha mask
    alpha = np.zeros((size, size), dtype=np.uint8)
    center = (size // 2, size // 2)
    cv2.circle(alpha, center, size // 2 - 2, 255, -1)

    # Anti-alias the circle edge
    alpha_smooth = cv2.GaussianBlur(alpha.astype(np.float32), (5, 5), 1.5)
    alpha = np.clip(alpha_smooth, 0, 255).astype(np.uint8)

    # Combine to RGBA
    rgba = cv2.cvtColor(square, cv2.COLOR_BGR2BGRA)
    rgba[:, :, 3] = alpha

    print(f"  {name}: {size}x{size} from ({x1},{y1})-({x2},{y2})")
    return rgba, (cx, cy, r)

front_wheel, fw_info = extract_wheel(img, fx, fy, fr_padded, w, h, "Front")
rear_wheel, rw_info = extract_wheel(img, rx_c, ry_c, rr_padded, w, h, "Rear")

# Save wheel images
cv2.imwrite("C:/EdenFR/wheel_front.png", front_wheel)
cv2.imwrite("C:/EdenFR/wheel_rear.png", rear_wheel)
print(f"\nSaved wheel_front.png: {front_wheel.shape}")
print(f"Saved wheel_rear.png: {rear_wheel.shape}")

# Now create the car body with wheels removed
# Inpaint the wheel areas
body = img.copy()
inpaint_mask = np.zeros((h, w), dtype=np.uint8)

# Mark wheel circles for inpainting (slightly larger than extraction)
cv2.circle(inpaint_mask, (fw_info[0], fw_info[1]), fw_info[2] + 5, 255, -1)
cv2.circle(inpaint_mask, (rw_info[0], rw_info[1]), rw_info[2] + 5, 255, -1)

# Inpaint using Telea method
body_inpainted = cv2.inpaint(body, inpaint_mask, 15, cv2.INPAINT_TELEA)

# Now apply the same polygon mask as process_car.py but without wheel areas
# (we want the car body outline but with empty wheel wells)
car_polygon_rel = [
    # ===== TOP OUTLINE (front bumper up, across roof, down to rear) =====
    (0.050, 0.624),
    (0.042, 0.618), (0.040, 0.605), (0.040, 0.585), (0.042, 0.565), (0.048, 0.545),
    (0.058, 0.528), (0.068, 0.515), (0.080, 0.503), (0.092, 0.493),
    (0.108, 0.483), (0.125, 0.475), (0.145, 0.468), (0.165, 0.462),
    (0.185, 0.457), (0.205, 0.452), (0.225, 0.447), (0.245, 0.440), (0.255, 0.430),
    (0.262, 0.420), (0.268, 0.410), (0.275, 0.398), (0.282, 0.390),
    (0.290, 0.382), (0.300, 0.378), (0.310, 0.379), (0.320, 0.382), (0.330, 0.386),
    (0.340, 0.390), (0.360, 0.393), (0.380, 0.395), (0.400, 0.398),
    (0.420, 0.399), (0.440, 0.400), (0.460, 0.399), (0.480, 0.398),
    (0.500, 0.396), (0.520, 0.393), (0.540, 0.391), (0.560, 0.389),
    (0.580, 0.388), (0.600, 0.387), (0.620, 0.386), (0.640, 0.387),
    (0.660, 0.389), (0.680, 0.393), (0.700, 0.396),
    (0.710, 0.397), (0.720, 0.398), (0.730, 0.400), (0.740, 0.402),
    (0.750, 0.405), (0.760, 0.410), (0.770, 0.416),
    (0.780, 0.424), (0.790, 0.430), (0.800, 0.432), (0.810, 0.430),
    (0.820, 0.432), (0.830, 0.436), (0.840, 0.440), (0.850, 0.446),
    (0.860, 0.452), (0.870, 0.460),
    (0.880, 0.470), (0.890, 0.482), (0.900, 0.496), (0.910, 0.512),
    (0.920, 0.530), (0.928, 0.550), (0.935, 0.572), (0.940, 0.595),
    (0.942, 0.615), (0.940, 0.624),
    # ===== UNDERSIDE (right to left) =====
    (0.916, 0.626), (0.898, 0.630), (0.882, 0.640), (0.866, 0.650),
    (0.852, 0.662), (0.840, 0.678), (0.830, 0.696), (0.822, 0.714),
    (0.816, 0.732), (0.814, 0.748), (0.818, 0.762), (0.826, 0.772),
    (0.838, 0.776), (0.852, 0.772), (0.864, 0.762), (0.874, 0.746),
    (0.882, 0.728), (0.890, 0.708), (0.896, 0.688), (0.900, 0.668),
    (0.904, 0.648), (0.906, 0.628),
    (0.860, 0.624), (0.770, 0.624), (0.680, 0.624), (0.580, 0.624),
    (0.480, 0.624), (0.380, 0.624),
    (0.325, 0.626), (0.310, 0.630), (0.295, 0.642), (0.280, 0.654),
    (0.266, 0.670), (0.254, 0.688), (0.244, 0.706), (0.236, 0.724),
    (0.232, 0.740), (0.232, 0.754), (0.238, 0.766), (0.248, 0.772),
    (0.262, 0.770), (0.274, 0.760), (0.284, 0.744), (0.292, 0.726),
    (0.298, 0.706), (0.302, 0.688), (0.306, 0.668), (0.308, 0.650),
    (0.308, 0.628),
    (0.260, 0.624), (0.200, 0.624), (0.150, 0.624),
    (0.120, 0.624), (0.090, 0.624), (0.060, 0.624), (0.050, 0.624),
]

poly_pts = np.array([(int(x * w), int(y * h)) for x, y in car_polygon_rel], dtype=np.int32)

# Create body mask (polygon minus wheel circles)
body_mask = np.zeros((h, w), dtype=np.uint8)
cv2.fillPoly(body_mask, [poly_pts], 255)

# Remove wheel circles from body mask (they'll be drawn separately)
cv2.circle(body_mask, (fw_info[0], fw_info[1]), fw_info[2], 0, -1)
cv2.circle(body_mask, (rw_info[0], rw_info[1]), rw_info[2], 0, -1)

# Edge refinement (same as process_car.py)
kernel = cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (7, 7))
eroded = cv2.erode(body_mask, kernel, iterations=1)
inner_edge = body_mask - eroded
edge_refined = body_mask.copy()
remove = (inner_edge > 0) & (gray > 160)
edge_refined[remove] = 0

# Wheel area cleanup
fw_region = np.zeros((h, w), dtype=bool)
fw_region[int(0.64*h):int(0.78*h), int(0.14*w):int(0.35*w)] = True
rw_region = np.zeros((h, w), dtype=bool)
rw_region[int(0.64*h):int(0.78*h), int(0.66*w):int(0.92*w)] = True
wheel_remove = (fw_region | rw_region) & (inner_edge > 0) & (gray > 110)
edge_refined[wheel_remove] = 0

# Anti-alias
mask_smooth = cv2.GaussianBlur(edge_refined.astype(np.float32), (5, 5), 1.5)
mask_final = np.clip(mask_smooth, 0, 255).astype(np.uint8)
mask_final[mask_final < 12] = 0
mask_final[mask_final > 243] = 255

# Apply to inpainted body
body_rgba = cv2.cvtColor(body_inpainted, cv2.COLOR_BGR2BGRA)
body_rgba[:, :, 3] = mask_final

# Crop to bounding box
coords = cv2.findNonZero(mask_final)
if coords is not None:
    bx, by, bw_c, bh_c = cv2.boundingRect(coords)
    pad = 3
    bx = max(0, bx - pad)
    by = max(0, by - pad)
    bw_c = min(w - bx, bw_c + 2*pad)
    bh_c = min(h - by, bh_c + 2*pad)

    # Remember crop offset for wheel position calculation
    crop_x, crop_y = bx, by
    body_rgba = body_rgba[by:by+bh_c, bx:bx+bw_c]
    print(f"\nBody cropped: {body_rgba.shape[1]}x{body_rgba.shape[0]}")
    print(f"Crop offset: ({crop_x}, {crop_y})")

# Calculate wheel centers relative to cropped body image
fw_rel_x = (fw_info[0] - crop_x) / body_rgba.shape[1]
fw_rel_y = (fw_info[1] - crop_y) / body_rgba.shape[0]
rw_rel_x = (rw_info[0] - crop_x) / body_rgba.shape[1]
rw_rel_y = (rw_info[1] - crop_y) / body_rgba.shape[0]
fw_rel_r = fw_info[2] / body_rgba.shape[1]  # radius relative to body width
rw_rel_r = rw_info[2] / body_rgba.shape[1]

print(f"\nWheel positions relative to body image:")
print(f"  Front: center=({fw_rel_x:.4f}, {fw_rel_y:.4f}), radius={fw_rel_r:.4f}")
print(f"  Rear:  center=({rw_rel_x:.4f}, {rw_rel_y:.4f}), radius={rw_rel_r:.4f}")

# Resize everything to target size
target_w = 660  # slightly wider for the photo-based version
ratio = target_w / body_rgba.shape[1]
target_h = int(body_rgba.shape[0] * ratio)
body_rgba = cv2.resize(body_rgba, (target_w, target_h), interpolation=cv2.INTER_LANCZOS4)

# Resize wheels to match
wheel_display_r_front = int(fw_rel_r * target_w)
wheel_display_r_rear = int(rw_rel_r * target_w)
wheel_size_front = wheel_display_r_front * 2
wheel_size_rear = wheel_display_r_rear * 2

front_wheel_resized = cv2.resize(front_wheel, (wheel_size_front, wheel_size_front),
                                  interpolation=cv2.INTER_LANCZOS4)
rear_wheel_resized = cv2.resize(rear_wheel, (wheel_size_rear, wheel_size_rear),
                                 interpolation=cv2.INTER_LANCZOS4)

print(f"\nFinal body: {target_w}x{target_h}")
print(f"Front wheel: {wheel_size_front}x{wheel_size_front}")
print(f"Rear wheel: {wheel_size_rear}x{wheel_size_rear}")

# Save final images
cv2.imwrite("C:/EdenFR/car_body.png", body_rgba)
cv2.imwrite("C:/EdenFR/wheel_front_final.png", front_wheel_resized)
cv2.imwrite("C:/EdenFR/wheel_rear_final.png", rear_wheel_resized)

print(f"\nSaved car_body.png: {os.path.getsize('C:/EdenFR/car_body.png')//1024} KB")
print(f"Saved wheel_front_final.png: {os.path.getsize('C:/EdenFR/wheel_front_final.png')//1024} KB")
print(f"Saved wheel_rear_final.png: {os.path.getsize('C:/EdenFR/wheel_rear_final.png')//1024} KB")

# Output the key constants needed for C++
print(f"\n=== C++ CONSTANTS ===")
print(f"Body size: {target_w}x{target_h}")
print(f"Front wheel center (relative to body): ({fw_rel_x:.4f}, {fw_rel_y:.4f})")
print(f"Front wheel radius (relative to body width): {fw_rel_r:.4f}")
print(f"Rear wheel center (relative to body): ({rw_rel_x:.4f}, {rw_rel_y:.4f})")
print(f"Rear wheel radius (relative to body width): {rw_rel_r:.4f}")
print(f"Front wheel image: {wheel_size_front}x{wheel_size_front}")
print(f"Rear wheel image: {wheel_size_rear}x{wheel_size_rear}")
