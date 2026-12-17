
import io

import streamlit as st
from PIL import Image

from image_utils import compress_image, decompress_image


# Page configuration
st.set_page_config(
    page_title="Quadtree Image Compressor",
    page_icon="🖼️",
    layout="wide"
)

st.title("Quadtree Image Compressor")

st.write(
    "Image compression and reconstruction using "
    "a Quadtree implemented in C++."
)

# Sidebar controls
st.sidebar.header("Compression Settings")

threshold = st.sidebar.slider(
    "Compression Threshold",
    min_value=0,
    max_value=100,
    value=5,
    step=1
)

st.sidebar.info(
    "Lower threshold gives better image quality. "
    "Higher threshold gives more compression."
)

# Upload image
uploaded_file = st.file_uploader(
    "Upload an image",
    type=["jpg", "jpeg", "png", "bmp"]
)

if uploaded_file is not None:

    try:

        image = Image.open(uploaded_file).convert("RGB")

        width, height = image.size

        st.caption(
            f"Image dimensions: {width} x {height} pixels"
        )

        # Run compression
        with st.spinner("Compressing image..."):

            reconstructed, compressed_data, stats = (
                compress_image(image, threshold)
            )

        # Display images side by side
        col1, col2 = st.columns(2)

        with col1:

            st.subheader("Original Image")

            st.image(
                image,
                width="stretch"
            )

        with col2:

            st.subheader("Reconstructed Image")

            st.image(
                reconstructed,
                width="stretch"
            )

        st.divider()

        # Display compression statistics
        st.subheader("Compression Statistics")

        c1, c2, c3, c4 = st.columns(4)

        c1.metric(
            "Original RGB Size",
            f"{stats['original_bytes'] / 1024:.2f} KB"
        )

        c2.metric(
            "Compressed QTC Size",
            f"{stats['compressed_bytes'] / 1024:.2f} KB"
        )

        c3.metric(
            "Compression Ratio",
            f"{stats['compression_ratio']:.2f}x"
        )

        c4.metric(
            "Storage Reduction",
            f"{stats['storage_reduction']:.2f}%"
        )

        st.caption(
            "Storage comparison is based on raw RGB "
            "data, not the uploaded JPEG or PNG file."
        )

        # Display image quality metrics
        st.subheader("Image Quality")

        c1, c2, c3 = st.columns(3)

        c1.metric(
            "Mean Squared Error",
            f"{stats['mse']:.4f}"
        )

        c2.metric(
            "PSNR",
            f"{stats['psnr']:.2f} dB"
        )

        c3.metric(
            "Leaf Nodes",
            f"{int(stats['leaf_nodes']):,}"
        )

        # Display execution time
        st.subheader("Performance")

        c1, c2, c3 = st.columns(3)

        c1.metric(
            "Compression Time",
            f"{stats['compression_time_ms']:.2f} ms"
        )

        c2.metric(
            "Reconstruction Time",
            f"{stats['reconstruction_time_ms']:.2f} ms"
        )

        c3.metric(
            "Region Reduction",
            f"{stats['region_reduction']:.2f}%"
        )

        st.divider()

        # Convert reconstructed image to PNG
        buffer = io.BytesIO()

        reconstructed.save(buffer, format="PNG")

        # Download buttons
        st.subheader("Download Files")

        c1, c2 = st.columns(2)

        with c1:

            st.download_button(
                label="Download Reconstructed Image",
                data=buffer.getvalue(),
                file_name="reconstructed.png",
                mime="image/png"
            )

        with c2:

            st.download_button(
                label="Download Compressed QTC File",
                data=compressed_data,
                file_name="compressed.qtc",
                mime="application/octet-stream"
            )

    except Exception as e:

        st.error(f"Error: {e}")

else:

    st.info("Upload an image to start compression.")



st.divider()

st.header("Decompress QTC File")

st.write(
    "Upload a previously compressed QTC file "
    "to reconstruct the image."
)

qtc_file = st.file_uploader(
    "Upload compressed file",
    type=["qtc"],
    key="qtc_upload"
)

if qtc_file is not None:

    try:

        with st.spinner("Decompressing image..."):

            decoded_image = decompress_image(
                qtc_file.getvalue()
            )

        st.success("Image decompressed successfully!")

        st.image(
            decoded_image,
            width="stretch"
        )

        buffer = io.BytesIO()

        decoded_image.save(
            buffer,
            format="PNG"
        )

        st.download_button(
            label="Download Decompressed Image",
            data=buffer.getvalue(),
            file_name="decompressed.png",
            mime="image/png"
        )

    except Exception as e:

        st.error(f"Error: {e}")
