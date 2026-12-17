
#include "QuadTree.h"
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <chrono>
#include <iomanip>
#include <stdexcept>
#include <filesystem>

int main(int argc, char* argv[])
{
    try
    {

        // Decompress an existing QTC file
        if (argc == 4 && std::string(argv[1]) == "--decode")
        {
            int width, height;

            // Load compressed image
            std::vector<Pixel> pixels =
                QuadTree::loadCompressed(
                    argv[2], width, height
                );

            // Create raw RGB output file
            std::ofstream output(
                argv[3], std::ios::binary
            );

            if (!output)
            {
                throw std::runtime_error(
                    "Unable to create output file"
                );
            }

            // Write reconstructed pixels
            for (const auto& pixel : pixels)
            {
                output.put(static_cast<char>(pixel.r));
                output.put(static_cast<char>(pixel.g));
                output.put(static_cast<char>(pixel.b));
            }

            output.close();

            if (!output)
            {
                throw std::runtime_error(
                    "Failed to write output file"
                );
            }

            // Return dimensions to Python
            std::cout << "width=" << width << "\n";
            std::cout << "height=" << height << "\n";

            return 0;
        }

        // Validate command-line arguments
        if (argc != 6)
        {
            std::cerr << "Usage: compressor <input> <output> "
                      << "<width> <height> <threshold>\n";

            return 1;
        }

        std::string inputPath = argv[1];
        std::string outputPath = argv[2];

        int width = std::stoi(argv[3]);
        int height = std::stoi(argv[4]);

        double threshold = std::stod(argv[5]);

        if (width <= 0 || height <= 0)
        {
            throw std::invalid_argument(
                "Invalid image dimensions"
            );
        }

        // Open raw RGB input file
        std::ifstream input(
            inputPath, std::ios::binary
        );

        if (!input)
        {
            throw std::runtime_error(
                "Unable to open input file"
            );
        }

        // Allocate memory for image pixels
        size_t pixelCount =
            static_cast<size_t>(width) * height;

        std::vector<Pixel> pixels(pixelCount);

        // Read RGB values
        for (auto& pixel : pixels)
        {
            input.read(
                reinterpret_cast<char*>(&pixel.r), 1
            );

            input.read(
                reinterpret_cast<char*>(&pixel.g), 1
            );

            input.read(
                reinterpret_cast<char*>(&pixel.b), 1
            );

            if (!input)
            {
                throw std::runtime_error(
                    "Invalid or incomplete input file"
                );
            }
        }

        if (input.peek() != EOF)
        {
            throw std::runtime_error(
                "Input size does not match dimensions"
            );
        }

        input.close();

        // Initialize Quadtree
        QuadTree tree(
            width, height, pixels, threshold
        );

        // Measure compression time
        auto start =
            std::chrono::steady_clock::now();

        tree.compress();

        std::string compressedPath = outputPath + ".qtc";

        tree.saveCompressed(compressedPath);

        auto compressionEnd =
            std::chrono::steady_clock::now();

        int decodedWidth, decodedHeight;

        std::vector<Pixel> reconstructed =
            QuadTree::loadCompressed(
                compressedPath,
                decodedWidth,
                decodedHeight
            );

        if (decodedWidth != width || decodedHeight != height)
        {
            throw std::runtime_error(
                "Reconstructed dimensions do not match"
            );
        }

        auto reconstructionEnd =
            std::chrono::steady_clock::now();

        // Calculate execution times in milliseconds
        double compressionTime =
            std::chrono::duration<double, std::milli>(
                compressionEnd - start
            ).count();

        double reconstructionTime =
            std::chrono::duration<double, std::milli>(
                reconstructionEnd - compressionEnd
            ).count();

        // Write reconstructed RGB image
        std::ofstream output(
            outputPath, std::ios::binary
        );

        if (!output)
        {
            throw std::runtime_error(
                "Unable to create output file"
            );
        }

        for (const auto& pixel : reconstructed)
        {
            output.write(
                reinterpret_cast<const char*>(&pixel.r), 1
            );

            output.write(
                reinterpret_cast<const char*>(&pixel.g), 1
            );

            output.write(
                reinterpret_cast<const char*>(&pixel.b), 1
            );
        }

        output.close();

        if (!output)
        {
            throw std::runtime_error(
                "Failed to write output file"
            );
        }

        // Calculate reduction in represented regions
        int leafCount = tree.getLeafCount();

        double regionReduction =
            100.0 * (
                1.0 - static_cast<double>(leafCount)
                / pixelCount
            );

        // Print statistics for Python integration
        std::cout << std::fixed
                  << std::setprecision(4);

        std::cout << "original_pixels="
                  << pixelCount << "\n";

        std::cout << "leaf_nodes="
                  << leafCount << "\n";

        std::cout << "region_reduction="
                  << regionReduction << "\n";

        std::cout << "compression_time_ms="
                  << compressionTime << "\n";

        std::cout << "reconstruction_time_ms="
                  << reconstructionTime << "\n";


        auto compressedBytes =
        std::filesystem::file_size(compressedPath);

        size_t originalBytes = pixelCount * 3;

        double compressionRatio =
            static_cast<double>(originalBytes) /
            compressedBytes;

        double storageReduction =
            100.0 * (
                1.0 - static_cast<double>(compressedBytes)
                / originalBytes
            );

        std::cout << "original_bytes="
                << originalBytes << "\n";

        std::cout << "compressed_bytes="
                << compressedBytes << "\n";

        std::cout << "compression_ratio="
                << compressionRatio << "\n";

        std::cout << "storage_reduction="
                << storageReduction << "\n";
        return 0;
    }
    
    catch (const std::exception& e)
    {
        std::cerr << "Error: "
                  << e.what() << "\n";

        return 1;
    }
}
