
#include "QuadTree.h"
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <chrono>
#include <iomanip>
#include <stdexcept>

int main(int argc, char* argv[])
{
    try
    {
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

        auto compressionEnd =
            std::chrono::steady_clock::now();

        // Reconstruct compressed image
        std::vector<Pixel> reconstructed =
            tree.reconstruct();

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

        return 0;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error: "
                  << e.what() << "\n";

        return 1;
    }
}
