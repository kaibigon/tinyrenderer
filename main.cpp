#include <cmath>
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

void draw_line_slope_transpose(int ax, int ay, int bx, int by, TGAImage &framebuffer, TGAColor color)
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

std::tuple<int,int> project(vec3 v) { // First of all, (x,y) is an orthogonal projection of the vector (x,y,z).
    return { (v.x + 1.) *  width/2,   // Second, since the input models are scaled to have fit in the [-1,1]^3 world coordinates,
             (v.y + 1.) * height/2 }; // we want to shift the vector (x,y) and then scale it to span the entire screen.
}

int main(int argc, char** argv) {
    TGAImage framebuffer_simple(width, height, TGAImage::RGB);

    int ax =  7, ay =  3;
    int bx = 12, by = 37;
    int cx = 62, cy = 53;

    draw_line_simple(ax, ay, bx, by, framebuffer_simple, red);
    draw_line_simple(ax, ay, cx, cy, framebuffer_simple, green);
    draw_line_simple(bx, by, cx, cy, framebuffer_simple, blue);

    framebuffer_simple.set(ax, ay, white);
    framebuffer_simple.set(bx, by, white);
    framebuffer_simple.set(cx, cy, white);
    framebuffer_simple.write_tga_file("framebuffer_simple.tga");

    TGAImage framebuffer_slope(width, height, TGAImage::RGB);

    draw_line_slope(ax, ay, bx, by, framebuffer_slope, red);
    draw_line_slope(ax, ay, cx, cy, framebuffer_slope, green);
    draw_line_slope(bx, by, cx, cy, framebuffer_slope, blue);

    framebuffer_slope.set(ax, ay, white);
    framebuffer_slope.set(bx, by, white);
    framebuffer_slope.set(cx, cy, white);
    framebuffer_slope.write_tga_file("framebuffer_slope.tga");

    TGAImage framebuffer_slope_transpose(width, height, TGAImage::RGB);

    draw_line_slope_transpose(ax, ay, bx, by, framebuffer_slope_transpose, red);
    draw_line_slope_transpose(ax, ay, cx, cy, framebuffer_slope_transpose, green);
    draw_line_slope_transpose(bx, by, cx, cy, framebuffer_slope_transpose, blue);

    framebuffer_slope_transpose.set(ax, ay, white);
    framebuffer_slope_transpose.set(bx, by, white);
    framebuffer_slope_transpose.set(cx, cy, white);
    framebuffer_slope_transpose.write_tga_file("framebuffer_slope_transpose.tga");

    Model model("./obj/african_head/african_head.obj"); 
    TGAImage framebuffer_model(width, height, TGAImage::RGB);
    printf("num of verts %d\n", model.nverts());
    printf("num of facet %d\n", model.nfaces());

    for (int i = 0; i < model.nfaces(); i++)
    {
        auto [ax, ay] = project(model.vert(i, 0));
        auto [bx, by] = project(model.vert(i, 1));
        auto [cx, cy] = project(model.vert(i, 2));
        draw_line_slope_transpose(ax, ay, bx, by, framebuffer_model, red);
        draw_line_slope_transpose(ax, ay, cx, cy, framebuffer_model, red);
        draw_line_slope_transpose(bx, by, cx, cy, framebuffer_model, red);
    }

    for (int i = 0; i < model.nverts(); i++)
    {
        vec3 v = model.vert(i);
        auto [x, y] = project(v);
        framebuffer_model.set(x, y, white);
    }

    framebuffer_model.write_tga_file("framebuffer_model.tga");
    return 0;
}

