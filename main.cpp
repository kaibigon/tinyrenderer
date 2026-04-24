#include <cmath>
#include <utility>
#include <random>
#include "tgaimage.h"
#include "model.h"

constexpr TGAColor white   = {255, 255, 255, 255}; // attention, BGRA order
constexpr TGAColor green   = {  0, 255,   0, 255};
constexpr TGAColor red     = {  0,   0, 255, 255};
constexpr TGAColor blue    = {255, 128,  64, 255};
constexpr TGAColor yellow  = {  0, 200, 255, 255};

constexpr int width  = 800;
constexpr int height = 800;

void draw_line_simple(int ax, int ay, int bx, int by, TGAImage &framebuffer, TGAColor color)
{
    for(float t = 0; t < 1; t += .02f)
    {
        int x = ax + (bx - ax) * t;
        int y = ay + (by - ay) * t;
        framebuffer.set(x, y, color);
    }
}

void draw_line_slope(int ax, int ay, int bx, int by, TGAImage &framebuffer, TGAColor color)
{
    int temp;
    if (ax > bx)
    {
        temp = ax;
        ax = bx;
        bx = temp;

        temp = ay;
        ay = by;
        by = temp;
    }

    float slope = (by- ay) / static_cast<float> (bx - ax);
    for(int ix = ax; ix < bx; ix++)
    {
        int iy = std::round(ay + slope * (ix - ax));
        framebuffer.set(ix, iy, color);
    }
}

// draw_line_slope_transpose
void draw_line(int ax, int ay, int bx, int by, TGAImage &framebuffer, TGAColor color)
{
    bool steep = std::abs(ax - bx) < std::abs(ay - by); // if steep (more vertical) -> transpose calculate and then transpose back
    if (steep)
    {
        std::swap(ax, ay);    
        std::swap(bx, by);
    }

    if (ax > bx)
    {
        std::swap(ax, bx);
        std::swap(ay, by);
    }

    float slope = (by- ay) / static_cast<float> (bx - ax);
    for(int ix = ax; ix < bx; ix++)
    {
        int iy = std::round(ay + slope * (ix - ax));
        if(steep)
        {
            framebuffer.set(iy, ix, color);
        }
        else 
        {
            framebuffer.set(ix, iy, color);
        }
    }
}

void draw_triangle_slope(int ax, int ay, int bx, int by, int cx, int cy, TGAImage &framebuffer, TGAColor color)
{
    // TODO: sort in ascending order
    if(ay > by) { std::swap(ax, bx); std::swap(ay, by); };
    if(ay > cy) { std::swap(ax, cx); std::swap(ay, cy); };
    if(by > cy) { std::swap(bx, cx); std::swap(by, cy); };
    draw_line(ax, ay, bx, by, framebuffer, color);
    draw_line(ax, ay, cx, cy, framebuffer, color);
    draw_line(bx, by, cx, cy, framebuffer, color);

    float k1 = (cy - ay) / static_cast<float>(cx - ax);
    float b1 = (ay * cx - ax * cy) / static_cast<float>(cx - ax);

    // fill the gap line (cx, cy), (ax, ay) and (cx, cy), (bx, by)
    float k2 = (cy - by) / static_cast<float>(cx - bx);
    float b2 = (by * cx - bx * cy) / static_cast<float>(cx - bx);

    for(int y = by; y <= cy; y++)
    {
        int x1 = std::round(static_cast<float>(y - b1) / k1);
        int x2 = std::round(static_cast<float>(y - b2) / k2);

        if (x1 > x2) { std::swap(x1, x2); }

        for(int x = x1; x <= x2; x++)
        {
            framebuffer.set(x, y, color);
        }
    }

    // fill the gap line (cx, cy), (ax, ay) and (ax, ay), (bx, by)
    float k3 = (ay - by) / static_cast<float>(ax - bx);
    float b3 = (by * ax - bx * ay) / static_cast<float>(ax - bx);

    for(int y = ay; y <= by; y++)
    {
        int x1 = std::round(static_cast<float>(y - b1) / k1);
        int x2 = std::round(static_cast<float>(y - b3) / k3);

        if (x1 > x2) { std::swap(x1, x2); }

        for(int x = x1; x <= x2; x++)
        {
            framebuffer.set(x, y, color);
        }
    }
}

double signed_triangle_area(int ax, int ay, int bx, int by, int cx, int cy) {
    return .5*((by-ay)*(bx+ax) + (cy-by)*(cx+bx) + (ay-cy)*(ax+cx));
}

void draw_triangle(int ax, int ay, int bx, int by, int cx, int cy, TGAImage &framebuffer, TGAColor color)
{
    int bbminx = std::min(std::min(ax, bx), cx); // bounding box for the triangle
    int bbminy = std::min(std::min(ay, by), cy); // defined by its top left and bottom right corners
    int bbmaxx = std::max(std::max(ax, bx), cx);
    int bbmaxy = std::max(std::max(ay, by), cy);
    double total_area = signed_triangle_area(ax, ay, bx, by, cx, cy);
    if (total_area<1) return; // backface culling + discarding triangles that cover less than a pixel

#pragma omp parallel for
    for (int x=bbminx; x<=bbmaxx; x++) {
        for (int y=bbminy; y<=bbmaxy; y++) {
            double alpha = signed_triangle_area(x, y, bx, by, cx, cy) / total_area;
            double beta  = signed_triangle_area(x, y, cx, cy, ax, ay) / total_area;
            double gamma = signed_triangle_area(x, y, ax, ay, bx, by) / total_area;
            if (alpha<0 || beta<0 || gamma<0) continue; // negative barycentric coordinate => the pixel is outside the triangle
            framebuffer.set(x, y, color);
        }
    }
}

std::tuple<int,int> project(vec3 v) { // First of all, (x,y) is an orthogonal projection of the vector (x,y,z).
    return { (v.x + 1.) *  width/2,   // Second, since the input models are scaled to have fit in the [-1,1]^3 world coordinates,
             (v.y + 1.) * height/2 }; // we want to shift the vector (x,y) and then scale it to span the entire screen.
}

int main(int argc, char** argv) {
    std::mt19937 rng{std::random_device{}()};
    std::uniform_int_distribution<int> dist(0, 255);

    auto random_color = [&]() {
        return TGAColor{
            static_cast<std::uint8_t>(dist(rng)), // B
            static_cast<std::uint8_t>(dist(rng)), // G
            static_cast<std::uint8_t>(dist(rng)), // R
            255                                   // A
        };
    };

    if(std::string(argv[1]) == "-wireframe")
    {
        Model model(argv[2]); 
        TGAImage framebuffer_model(width, height, TGAImage::RGB);
        printf("num of verts %d\n", model.nverts());
        printf("num of facet %d\n", model.nfaces());

        for (int i = 0; i < model.nfaces(); i++)
        {
            auto [ax, ay] = project(model.vert(i, 0));
            auto [bx, by] = project(model.vert(i, 1));
            auto [cx, cy] = project(model.vert(i, 2));
            draw_line(ax, ay, bx, by, framebuffer_model, red);
            draw_line(ax, ay, cx, cy, framebuffer_model, red);
            draw_line(bx, by, cx, cy, framebuffer_model, red);
        }

        for (int i = 0; i < model.nverts(); i++)
        {
            vec3 v = model.vert(i);
            auto [x, y] = project(v);
            framebuffer_model.set(x, y, white);
        }

        framebuffer_model.write_tga_file("framebuffer_model.tga");
    } else if (std::string(argv[1]) == "-r")
    {
        // int ax =  7, ay =  3;
        // int bx = 12, by = 37;
        // int cx = 62, cy = 53;
        // TGAImage framebuffer(width, height, TGAImage::RGB);
        // draw_triangle_slope(ax, ay, bx, by, cx, cy, framebuffer, red);
        // framebuffer.write_tga_file("framebuffer_triangle.tga");

        Model model(argv[2]); 
        TGAImage framebuffer_model(width, height, TGAImage::RGB);
        printf("num of verts %d\n", model.nverts());
        printf("num of facet %d\n", model.nfaces());

        for (int i = 0; i < model.nfaces(); i++)
        {
            auto [ax, ay] = project(model.vert(i, 0));
            auto [bx, by] = project(model.vert(i, 1));
            auto [cx, cy] = project(model.vert(i, 2));
            // draw_line(ax, ay, bx, by, framebuffer_model, red);
            // draw_line(ax, ay, cx, cy, framebuffer_model, red);
            // draw_line(bx, by, cx, cy, framebuffer_model, red);
            draw_triangle(ax, ay, bx, by, cx, cy, framebuffer_model, random_color());
            printf("progress: %d/%d\n", i, model.nfaces());
        }

        framebuffer_model.write_tga_file("framebuffer_model.tga");
    }

    return 0;
}