
#ifndef QUADTREE_H
#define QUADTREE_H

#include <vector>
#include <memory>
#include <array>
#include <cstdint>

// Represents an RGB pixel
struct Pixel
{
    uint8_t r, g, b;
};

// Represents a region of the image
struct QuadNode
{
    int x, y;
    int width, height;

    Pixel color{};
    bool isLeaf = true;

    // Four child quadrants
    std::array<std::unique_ptr<QuadNode>, 4> children;
};

class QuadTree
{
private:
    int width, height;
    double threshold;

    std::vector<Pixel> pixels;
    std::unique_ptr<QuadNode> root;

    // Recursively construct the tree
    std::unique_ptr<QuadNode> build(
        int x, int y, int w, int h
    );

    // Calculate average color
    Pixel averageColor(
        int x, int y, int w, int h
    ) const;

    // Calculate standard deviation
    double deviation(
        int x, int y, int w, int h,
        Pixel average
    ) const;

    // Reconstruct pixels from leaf nodes
    void reconstructNode(
        const QuadNode* node,
        std::vector<Pixel>& output
    ) const;

    // Count leaf nodes
    int countLeaves(const QuadNode* node) const;

public:
    QuadTree(
        int width,
        int height,
        const std::vector<Pixel>& pixels,
        double threshold
    );

    void compress();

    std::vector<Pixel> reconstruct() const;

    int getLeafCount() const;
};

#endif
