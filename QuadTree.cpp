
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


