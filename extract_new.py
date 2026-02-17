#!/usr/bin/env python3
"""
Extract wheels from new car photo (already has transparent background).
Create: car body (without wheels) + front wheel + rear wheel.
"""
import cv2
import numpy as np
import os

img = cv2.imread("C:/EdenFR/car_new.png", cv2.IMREAD_UNCHANGED)
h, w = img.shape[:2]
print(f"Original image: {w}x{h}")

alpha = img[:, :, 3]
gray = cv2.cvtColor(img[:, :, :3], cv2.COLOR_BGR2GRAY)

# Wheel positions from Hough detection:
# Front (left) wheel: center=(0.1809, 0.5565), radius=0.0597
# Rear (right) wheel: center=(0.8191, 0.5507), radius=0.0547

# Use slightly generous radius for full tire capture
fw_cx_rel, fw_cy_rel, fw_r_rel = 0.1809, 0.5565, 0.0597
rw_cx_rel, rw_cy_rel, rw_r_rel = 0.8191, 0.5507, 0.0547

# Add padding to capture full tire
fw_r_padded = fw_r_rel * 1.25
rw_r_padded = rw_r_rel * 1.25

fw_cx = int(fw_cx_rel * w)
fw_cy = int(fw_cy_rel * h)
fw_r = int(fw_r_padded * w)
rw_cx = int(rw_cx_rel * w)
rw_cy = int(rw_cy_rel * h)
rw_r = int(rw_r_padded * w)

print(f"Front wheel: center=({fw_cx},{fw_cy}), radius={fw_r}")
print(f"Rear wheel: center=({rw_cx},{rw_cy}), radius={rw_r}")

def extract_wheel(img, cx, cy, r, name):
    """Extract wheel as circular RGBA image."""
    h_img, w_img = img.shape[:2]
    x1 = max(0, cx - r)
    y1 = max(0, cy - r)
    x2 = min(w_img, cx + r)
    y2 = min(h_img, cy + r)

    crop = img[y1:y2, x1:x2].copy()
    crop_h, crop_w = crop.shape[:2]

    # Make square
    size = max(crop_w, crop_h)
    square = np.zeros((size, size, 4), dtype=np.uint8)
    ox = (size - crop_w) // 2
    oy = (size - crop_h) // 2
    square[oy:oy+crop_h, ox:ox+crop_w] = crop

    # Create circular alpha mask
    circ_alpha = np.zeros((size, size), dtype=np.uint8)
    center = (size // 2, size // 2)
    cv2.circle(circ_alpha, center, size // 2 - 1, 255, -1)

    # Smooth circle edge
    circ_smooth = cv2.GaussianBlur(circ_alpha.astype(np.float32), (5, 5), 1.5)
    circ_alpha = np.clip(circ_smooth, 0, 255).astype(np.uint8)

    # Combine: keep original alpha where it exists, mask to circle
    square[:, :, 3] = np.minimum(square[:, :, 3], circ_alpha)

    print(f"  {name}: {size}x{size}")
    return square

front_wheel = extract_wheel(img, fw_cx, fw_cy, fw_r, "Front")
rear_wheel = extract_wheel(img, rw_cx, rw_cy, rw_r, "Rear")

# Create car body with wheels removed
body = img.copy()

# Erase wheel circles from body (set alpha to 0)
body_alpha = body[:, :, 3].copy()
cv2.circle(body_alpha, (fw_cx, fw_cy), fw_r, 0, -1)
cv2.circle(body_alpha, (rw_cx, rw_cy), rw_r, 0, -1)
body[:, :, 3] = body_alpha

# Crop body to bounding box of visible pixels
body_alpha = body[:, :, 3]
coords = cv2.findNonZero(body_alpha)
if coords is not None:
    bx, by, bw_c, bh_c = cv2.boundingRect(coords)
    pad = 2
    bx = max(0, bx - pad)
    by = max(0, by - pad)
    bw_c = min(w - bx, bw_c + 2*pad)
    bh_c = min(h - by, bh_c + 2*pad)
    crop_x, crop_y = bx, by
    body = body[by:by+bh_c, bx:bx+bw_c]
    print(f"\nBody cropped: {body.shape[1]}x{body.shape[0]}")
    print(f"Crop offset: ({crop_x}, {crop_y})")

# Calculate wheel centers relative to cropped body
body_h, body_w = body.shape[:2]
fw_rel_x = (fw_cx - crop_x) / body_w
fw_rel_y = (fw_cy - crop_y) / body_h
rw_rel_x = (rw_cx - crop_x) / body_w
rw_rel_y = (rw_cy - crop_y) / body_h
fw_rel_r = fw_r / body_w
rw_rel_r = rw_r / body_w

print(f"\nWheel positions relative to body image:")
print(f"  Front: center=({fw_rel_x:.4f}, {fw_rel_y:.4f}), radius={fw_rel_r:.4f}")
print(f"  Rear:  center=({rw_rel_x:.4f}, {rw_rel_y:.4f}), radius={rw_rel_r:.4f}")

# Resize to target width for the plugin (keep good quality)
target_w = 680
ratio = target_w / body_w
target_h = int(body_h * ratio)
body_resized = cv2.resize(body, (target_w, target_h), interpolation=cv2.INTER_LANCZOS4)

# Resize wheels proportionally
wheel_r_front_px = int(fw_rel_r * target_w)
wheel_r_rear_px = int(rw_rel_r * target_w)
wheel_size_front = wheel_r_front_px * 2
wheel_size_rear = wheel_r_rear_px * 2

front_wheel_resized = cv2.resize(front_wheel, (wheel_size_front, wheel_size_front),
                                  interpolation=cv2.INTER_LANCZOS4)
rear_wheel_resized = cv2.resize(rear_wheel, (wheel_size_rear, wheel_size_rear),
                                 interpolation=cv2.INTER_LANCZOS4)

print(f"\nFinal body: {target_w}x{target_h}")
print(f"Front wheel: {wheel_size_front}x{wheel_size_front}")
print(f"Rear wheel: {wheel_size_rear}x{wheel_size_rear}")

# Save
cv2.imwrite("C:/EdenFR/car_body.png", body_resized)
cv2.imwrite("C:/EdenFR/wheel_front_final.png", front_wheel_resized)
cv2.imwrite("C:/EdenFR/wheel_rear_final.png", rear_wheel_resized)

print(f"\nSaved car_body.png: {os.path.getsize('C:/EdenFR/car_body.png')//1024} KB")
print(f"Saved wheel_front_final.png: {os.path.getsize('C:/EdenFR/wheel_front_final.png')//1024} KB")
print(f"Saved wheel_rear_final.png: {os.path.getsize('C:/EdenFR/wheel_rear_final.png')//1024} KB")

print(f"\n=== C++ CONSTANTS ===")
print(f"Body size: {target_w}x{target_h}")
print(f"Front wheel center (relative to body): ({fw_rel_x:.4f}, {fw_rel_y:.4f})")
print(f"Front wheel radius (relative to body width): {fw_rel_r:.4f}")
print(f"Rear wheel center (relative to body): ({rw_rel_x:.4f}, {rw_rel_y:.4f})")
print(f"Rear wheel radius (relative to body width): {rw_rel_r:.4f}")
