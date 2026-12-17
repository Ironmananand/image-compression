
#include "QuadTree.h"
#include <cmath>
#include <stdexcept>

// Constructor
QuadTree::QuadTree(
    int width,
    int height,
    const std::vector<Pixel>& pixels,
    double threshold
)
    : width(width),
      height(height),
      threshold(threshold),
      pixels(pixels)
{
    if (width <= 0 || height <= 0 ||
        pixels.size() != static_cast<size_t>(width) * height ||
        !std::isfinite(threshold) || threshold < 0)
    {
        throw std::invalid_argument("Invalid image or threshold");
    }
}

// Calculate average RGB color of a region
Pixel QuadTree::averageColor(
    int x, int y, int w, int h
) const
{
    double r = 0, g = 0, b = 0;

    for (int i = y; i < y + h; i++)
    {
        for (int j = x; j < x + w; j++)
        {
            const Pixel& p = pixels[i * width + j];

            r += p.r;
            g += p.g;
            b += p.b;
        }
    }

    double count = static_cast<double>(w) * h;

    return {
        static_cast<uint8_t>(std::round(r / count)),
        static_cast<uint8_t>(std::round(g / count)),
        static_cast<uint8_t>(std::round(b / count))
    };
}

// Calculate RMS color deviation from the average
double QuadTree::deviation(
    int x, int y, int w, int h,
    Pixel average
) const
{
    double total = 0.0;

    for (int i = y; i < y + h; i++)
    {
        for (int j = x; j < x + w; j++)
        {
            const Pixel& p = pixels[i * width + j];

            double dr = p.r - average.r;
            double dg = p.g - average.g;
            double db = p.b - average.b;

            total += dr * dr + dg * dg + db * db;
        }
    }

    return std::sqrt(
        total / (3.0 * w * h)
    );
}

// Recursively build the Quadtree
std::unique_ptr<QuadNode> QuadTree::build(
    int x, int y, int w, int h
)
{
    if (w <= 0 || h <= 0)
        return nullptr;

    auto node = std::make_unique<QuadNode>();

    node->x = x;
    node->y = y;
    node->width = w;
    node->height = h;

    node->color = averageColor(x, y, w, h);

    double error = deviation(
        x, y, w, h, node->color
    );

    // Stop subdivision for uniform regions
    // or individual pixels
    if (error <= threshold || (w == 1 && h == 1))
    {
        node->isLeaf = true;
        return node;
    }

    node->isLeaf = false;

    int leftWidth = w / 2;
    int rightWidth = w - leftWidth;

    int topHeight = h / 2;
    int bottomHeight = h - topHeight;

    // Top-left quadrant
    node->children[0] = build(
        x, y, leftWidth, topHeight
    );

    // Top-right quadrant
    node->children[1] = build(
        x + leftWidth, y,
        rightWidth, topHeight
    );

    // Bottom-left quadrant
    node->children[2] = build(
        x, y + topHeight,
        leftWidth, bottomHeight
    );

    // Bottom-right quadrant
    node->children[3] = build(
        x + leftWidth, y + topHeight,
        rightWidth, bottomHeight
    );

    return node;
}

// Start compression
void QuadTree::compress()
{
    root = build(0, 0, width, height);
}

// Recursively reconstruct the image
void QuadTree::reconstructNode(
    const QuadNode* node,
    std::vector<Pixel>& output
) const
{
    if (!node)
        return;

    if (node->isLeaf)
    {
        for (int i = node->y;
             i < node->y + node->height; i++)
        {
            for (int j = node->x;
                 j < node->x + node->width; j++)
            {
                output[i * width + j] = node->color;
            }
        }

        return;
    }

    for (const auto& child : node->children)
    {
        reconstructNode(child.get(), output);
    }
}

// Return reconstructed image
std::vector<Pixel> QuadTree::reconstruct() const
{
    if (!root)
        throw std::logic_error("Compress the image first");

    std::vector<Pixel> output(pixels.size());

    reconstructNode(root.get(), output);

    return output;
}

// Recursively count leaf nodes
int QuadTree::countLeaves(
    const QuadNode* node
) const
{
    if (!node)
        return 0;

    if (node->isLeaf)
        return 1;

    int count = 0;

    for (const auto& child : node->children)
    {
        count += countLeaves(child.get());
    }

    return count;
}

// Return total leaf count
int QuadTree::getLeafCount() const
{
    return countLeaves(root.get());
}



// Serialize the Quadtree recursively
void QuadTree::serializeNode(
    const QuadNode* node,
    std::ostream& output
) const
{
    if (!node)
        return;

    uint8_t flag = node->isLeaf ? 1 : 0;

    output.put(static_cast<char>(flag));

    if (node->isLeaf)
    {
        output.put(static_cast<char>(node->color.r));
        output.put(static_cast<char>(node->color.g));
        output.put(static_cast<char>(node->color.b));

        return;
    }

    for (const auto& child : node->children)
    {
        serializeNode(child.get(), output);
    }
}

// Save compressed image to a binary file
void QuadTree::saveCompressed(
    const std::string& filename
) const
{
    if (!root)
        throw std::logic_error("Compress the image first");

    std::ofstream output(
        filename, std::ios::binary
    );

    if (!output)
        throw std::runtime_error(
            "Unable to create compressed file"
        );

    // File signature
    output.write("QTC1", 4);

    // Store dimensions in little-endian format
    auto writeInt = [&](uint32_t value)
    {
        for (int i = 0; i < 4; i++)
        {
            output.put(static_cast<char>(
                (value >> (8 * i)) & 0xFF
            ));
        }
    };

    writeInt(static_cast<uint32_t>(width));
    writeInt(static_cast<uint32_t>(height));

    serializeNode(root.get(), output);

    output.close();

    if (!output)
        throw std::runtime_error(
            "Failed to save compressed file"
        );
}

// Deserialize nodes and reconstruct pixels
void QuadTree::deserializeNode(
    std::istream& input,
    int x, int y, int w, int h,
    int imageWidth,
    std::vector<Pixel>& output
)
{
    if (w <= 0 || h <= 0)
        return;

    int flag = input.get();

    if (flag == 1)
    {
        int r = input.get();
        int g = input.get();
        int b = input.get();

        if (r < 0 || g < 0 || b < 0)
            throw std::runtime_error(
                "Incomplete leaf node"
            );

        Pixel color{
            static_cast<uint8_t>(r),
            static_cast<uint8_t>(g),
            static_cast<uint8_t>(b)
        };

        for (int i = y; i < y + h; i++)
        {
            for (int j = x; j < x + w; j++)
            {
                output[
                    static_cast<size_t>(i) *
                    imageWidth + j
                ] = color;
            }
        }

        return;
    }

    if (flag != 0 || (w == 1 && h == 1))
        throw std::runtime_error(
            "Invalid compressed tree"
        );

    int lw = w / 2;
    int rw = w - lw;

    int th = h / 2;
    int bh = h - th;

    deserializeNode(
        input, x, y, lw, th,
        imageWidth, output
    );

    deserializeNode(
        input, x + lw, y, rw, th,
        imageWidth, output
    );

    deserializeNode(
        input, x, y + th, lw, bh,
        imageWidth, output
    );

    deserializeNode(
        input, x + lw, y + th, rw, bh,
        imageWidth, output
    );
}

// Load compressed file and reconstruct image
std::vector<Pixel> QuadTree::loadCompressed(
    const std::string& filename,
    int& width,
    int& height
)
{
    std::ifstream input(
        filename, std::ios::binary
    );

    if (!input)
        throw std::runtime_error(
            "Unable to open compressed file"
        );

    char magic[4];

    input.read(magic, 4);

    if (!input || std::string(magic, 4) != "QTC1")
        throw std::runtime_error(
            "Invalid compressed file format"
        );

    auto readInt = [&]() -> uint32_t
    {
        uint32_t value = 0;

        for (int i = 0; i < 4; i++)
        {
            int byte = input.get();

            if (byte < 0)
                throw std::runtime_error(
                    "Incomplete file header"
                );

            value |= static_cast<uint32_t>(byte)
                     << (8 * i);
        }

        return value;
    };

    uint32_t w = readInt();
    uint32_t h = readInt();

    // Limit dimensions to prevent excessive allocation
    if (w == 0 || h == 0 ||
        w > 10000 || h > 10000 ||
        static_cast<uint64_t>(w) * h > 25000000)
    {
        throw std::runtime_error(
            "Invalid or unsupported image dimensions"
        );
    }

    width = static_cast<int>(w);
    height = static_cast<int>(h);

    std::vector<Pixel> output(
        static_cast<size_t>(width) * height
    );

    deserializeNode(
        input, 0, 0, width, height,
        width, output
    );

    if (input.peek() != std::char_traits<char>::eof())
        throw std::runtime_error(
            "Unexpected trailing data"
        );

    return output;
}
