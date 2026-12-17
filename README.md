
# Quadtree Image Compression

An image compression and reconstruction application
using the Quadtree data structure implemented in C++,
with an interactive interface built using Python
and Streamlit.

## Features

- RGB and grayscale image support
- Recursive Quadtree-based image compression
- Adjustable compression threshold
- Custom QTC binary file format
- Independent compression and decompression
- Original and reconstructed image comparison
- Compression ratio and storage reduction analysis
- MSE and PSNR calculation
- Execution time measurement
- Download compressed and reconstructed images

## Technologies Used

- C++17
- Python
- NumPy
- Pillow
- Streamlit

## How It Works

The image is recursively divided into four regions.
The average RGB colour and deviation are calculated
for each region.

If the deviation is within the selected threshold,
the region is represented using its average colour.
Otherwise, it is divided further.

The resulting Quadtree is stored in a custom binary
QTC file. The compressed file can be decoded to
reconstruct the image without the original image.

## Project Structure

- QuadTree.h - Class and node definitions
- QuadTree.cpp - Compression and reconstruction
- main.cpp - C++ command-line program
- image_utils.py - Python and C++ integration
- app.py - Streamlit user interface
- requirements.txt - Python dependencies
- to.jpeg - Sample image

## Installation and Usage

Clone the repository:

```bash
git clone https://github.com/Ironmananand/image-compression.git
cd image-compression
```

Install Python dependencies:

```bash
python -m pip install -r requirements.txt
```

Compile the C++ program using a C++17 compiler:

```bash
g++ -std=c++17 -O2 main.cpp QuadTree.cpp -o compressor.exe
```

Run the application:

```bash
python -m streamlit run app.py
```

Open http://localhost:8501 in your browser.

## Experimental Results

Test image dimensions: 1280 x 851 pixels.

| Threshold | Compression Ratio | Storage Reduction | PSNR |
|-----------|------------------:|------------------:|-----:|
| 3 | 2.10x | 52.44% | 42.79 dB |
| 15 | 15.14x | 93.40% | 27.58 dB |
| 30 | 27.67x | 96.39% | 22.59 dB |

Storage reduction is calculated relative to the
uncompressed RGB image data, not the original
JPEG file size.

## Limitations

- Higher thresholds may produce visible block artifacts.
- Lower thresholds may produce larger compressed files.
- Compression performance depends on image complexity.
- The current setup is configured for Windows.

## Author

Anand Patel
