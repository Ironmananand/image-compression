
import subprocess
import tempfile
import math
from pathlib import Path

import numpy as np
from PIL import Image


# Path of the C++ executable
PROJECT_DIR = Path(__file__).resolve().parent
EXECUTABLE = PROJECT_DIR / "compressor.exe"


# Calculate image quality metrics
def calculate_metrics(original, reconstructed):

    original = np.array(original, dtype=np.float64)
    reconstructed = np.array(reconstructed, dtype=np.float64)

    # Mean Squared Error
    mse = np.mean((original - reconstructed) ** 2)

    # Peak Signal-to-Noise Ratio
    if mse == 0:
        psnr = float("inf")
    else:
        psnr = 10 * math.log10((255 ** 2) / mse)

    return float(mse), psnr


# Compress image using the C++ program
def compress_image(image, threshold):

    if not EXECUTABLE.exists():
        raise FileNotFoundError(
            "compressor.exe not found. Compile the C++ code first."
        )

    image = image.convert("RGB")

    width, height = image.size

    if width > 10000 or height > 10000 or width * height > 25000000:
        raise ValueError("Image dimensions are too large.")

    # Create temporary files for C++ communication
    with tempfile.TemporaryDirectory() as temp_dir:

        temp_dir = Path(temp_dir)

        input_path = temp_dir / "input.raw"
        output_path = temp_dir / "output.raw"

        # Save original image as raw RGB data
        input_path.write_bytes(image.tobytes())

        # Execute C++ compression program
        command = [
            str(EXECUTABLE),
            str(input_path),
            str(output_path),
            str(width),
            str(height),
            str(threshold)
        ]

        result = subprocess.run(
            command,
            capture_output=True,
            text=True,
            timeout=120
        )

        if result.returncode != 0:
            raise RuntimeError(result.stderr)

        # Read reconstructed image
        reconstructed = Image.frombytes(
            "RGB",
            (width, height),
            output_path.read_bytes()
        )

        # Read compressed QTC file
        compressed_path = Path(str(output_path) + ".qtc")
        compressed_data = compressed_path.read_bytes()

        # Read statistics printed by C++
        stats = {}

        for line in result.stdout.splitlines():

            if "=" in line:

                key, value = line.split("=", 1)
                stats[key.strip()] = float(value.strip())

        # Calculate image quality
        mse, psnr = calculate_metrics(
            image, reconstructed
        )

        stats["mse"] = mse
        stats["psnr"] = psnr

        return reconstructed, compressed_data, stats



# Decompress an existing QTC file
def decompress_image(compressed_data):

    if not EXECUTABLE.exists():
        raise FileNotFoundError(
            "Compile the C++ code first."
        )

    with tempfile.TemporaryDirectory() as temp_dir:

        temp_dir = Path(temp_dir)

        input_path = temp_dir / "input.qtc"
        output_path = temp_dir / "output.raw"

        # Save uploaded compressed file
        input_path.write_bytes(compressed_data)

        # Call C++ program in decode mode
        command = [
            str(EXECUTABLE),
            "--decode",
            str(input_path),
            str(output_path)
        ]

        result = subprocess.run(
            command,
            capture_output=True,
            text=True,
            timeout=120
        )

        if result.returncode != 0:
            raise RuntimeError(result.stderr)

        # Read image dimensions
        dimensions = {}

        for line in result.stdout.splitlines():

            if "=" in line:

                key, value = line.split("=", 1)
                dimensions[key.strip()] = int(value.strip())

        # Reconstruct image
        image = Image.frombytes(
            "RGB",
            (
                dimensions["width"],
                dimensions["height"]
            ),
            output_path.read_bytes()
        )

        return image
