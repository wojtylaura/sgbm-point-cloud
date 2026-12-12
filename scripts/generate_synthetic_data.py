import os
import sys

import cv2
import numpy as np

IMAGE_WIDTH = 640
IMAGE_HEIGHT = 480
FOCAL_LENGTH = 500.0
BASELINE = 100.0
MAX_DISPARITY = 80


def make_texture(random_generator):
    noise = random_generator.integers(0, 256, (IMAGE_HEIGHT, IMAGE_WIDTH + 2 * MAX_DISPARITY, 3), dtype=np.uint8)
    return cv2.GaussianBlur(noise, (3, 3), 0)


def main():
    output_folder = sys.argv[1] if len(sys.argv) > 1 else os.path.join("data", "synthetic")
    os.makedirs(output_folder, exist_ok=True)
    random_generator = np.random.default_rng(42)

    rows, cols = np.mgrid[0:IMAGE_HEIGHT, 0:IMAGE_WIDTH + 2 * MAX_DISPARITY]
    cols = cols - MAX_DISPARITY

    layers = [
        (20, np.ones_like(rows, dtype=bool)),
        (40, (cols > 120) & (cols < 320) & (rows > 100) & (rows < 380)),
        (60, (cols - 450) ** 2 + (rows - 240) ** 2 < 90 ** 2),
    ]
    textures = [make_texture(random_generator) for _ in layers]

    left_image = np.zeros((IMAGE_HEIGHT, IMAGE_WIDTH, 3), np.uint8)
    right_image = np.zeros_like(left_image)
    disparity = np.zeros((IMAGE_HEIGHT, IMAGE_WIDTH), np.float32)
    image_columns = np.arange(IMAGE_WIDTH)

    for (layer_disparity, layer_mask), texture in zip(layers, textures):
        left_index = image_columns + MAX_DISPARITY
        left_mask = layer_mask[:, left_index]
        left_image[left_mask] = texture[:, left_index][left_mask]
        disparity[left_mask] = layer_disparity

        right_index = image_columns + layer_disparity + MAX_DISPARITY
        right_mask = layer_mask[:, right_index]
        right_image[right_mask] = texture[:, right_index][right_mask]

    cv2.imwrite(os.path.join(output_folder, "im0.png"), left_image)
    cv2.imwrite(os.path.join(output_folder, "im1.png"), right_image)

    center_x = IMAGE_WIDTH / 2.0
    center_y = IMAGE_HEIGHT / 2.0
    camera_matrix = f"[{FOCAL_LENGTH} 0 {center_x}; 0 {FOCAL_LENGTH} {center_y}; 0 0 1]"
    with open(os.path.join(output_folder, "calib.txt"), "w") as calibration_file:
        calibration_file.write(f"cam0={camera_matrix}\n")
        calibration_file.write(f"cam1={camera_matrix}\n")
        calibration_file.write("doffs=0\n")
        calibration_file.write(f"baseline={BASELINE}\n")
        calibration_file.write(f"width={IMAGE_WIDTH}\n")
        calibration_file.write(f"height={IMAGE_HEIGHT}\n")
        calibration_file.write(f"ndisp={MAX_DISPARITY}\n")

    with open(os.path.join(output_folder, "disp0.pfm"), "wb") as pfm_file:
        pfm_file.write(f"Pf\n{IMAGE_WIDTH} {IMAGE_HEIGHT}\n-1.0\n".encode("ascii"))
        pfm_file.write(np.flipud(disparity).astype("<f4").tobytes())

    print(f"Zapisano dane do: {output_folder}")


if __name__ == "__main__":
    main()
