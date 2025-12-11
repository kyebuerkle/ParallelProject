/**	gridsoa.hpp
 * 	This script will convert from the ImageSoA struct to Grid SoA
 * 
 * These grids can be used in parallel threads to process seperatly
 * 
 */

#ifndef GRIDSOA_HPP
#define GRIDSOA_HPP

#include <opencv2/opencv.hpp>
#include "imagesoa.h"

// this is the overlap region
static constexpr int HALO = 2; // enough for 5x5 Gaussian + Sobel + NMS

struct GridRGB {
    std::vector<uint8_t> r, g, b;
    int width;      // grid width
    int height;     // grid height
    int padded_w;   // width + 2*HALO
    int padded_h;   // height + 2*HALO
    int x_offset;
    int y_offset;

    alignas(64) char padding[64];
	};

	//	Splits the ImageRGB into the grids, outputs the vector
std::vector<GridRGB> split_into_grids(const ImageRGB& img, int grid_w, int grid_h)
{
    std::vector<GridRGB> grids;
    grids.reserve((img.width / grid_w + 1) * (img.height / grid_h + 1));

    for (int ty = 0; ty < img.height; ty += grid_h)
    {
        for (int tx = 0; tx < img.width; tx += grid_w)
        {
            int tw = std::min(grid_w, img.width  - tx);
            int th = std::min(grid_h, img.height - ty);

            GridRGB grid;
            grid.width  = tw;
            grid.height = th;

            grid.padded_w = tw + 2 * HALO;
            grid.padded_h = th + 2 * HALO;

            grid.x_offset = tx;
            grid.y_offset = ty;

            const size_t total = size_t(grid.padded_w) * grid.padded_h;
            grid.r.resize(total);
            grid.g.resize(total);
            grid.b.resize(total);

            // Fill padded region
            for (int py = 0; py < grid.padded_h; ++py)
            {
                int iy = ty + (py - HALO);

                // clamp to valid image boundaries
                iy = std::clamp(iy, 0, img.height - 1);

                for (int px = 0; px < grid.padded_w; ++px)
                {
                    int ix = tx + (px - HALO);
                    ix = std::clamp(ix, 0, img.width - 1);

                    size_t src = size_t(iy) * img.width + ix;
                    size_t dst = size_t(py) * grid.padded_w + px;

                    grid.r[dst] = img.R[src];
                    grid.g[dst] = img.G[src];
                    grid.b[dst] = img.B[src];
                }
            }

            grids.push_back(std::move(grid));
        }
    }
    return grids;
}

// merges the grids back into an ImageRGB
ImageRGB merge_grids(const std::vector<GridRGB>& grids, int full_w, int full_h)
{
    ImageRGB img;
    img.width  = full_w;
    img.height = full_h;

    img.R.resize(size_t(full_w) * full_h);
    img.G.resize(size_t(full_w) * full_h);
    img.B.resize(size_t(full_w) * full_h);

    for (auto& g : grids)
    {
        for (int y = 0; y < g.height; ++y)
        {
            size_t dst = size_t(full_w) * (g.y_offset + y) + g.x_offset;
            size_t src = size_t((y + HALO) * g.padded_w + HALO);

            std::copy_n(&g.r[src], g.width, &img.R[dst]);
            std::copy_n(&g.g[src], g.width, &img.G[dst]);
            std::copy_n(&g.b[src], g.width, &img.B[dst]);
        }
    }
    return img;
}

/*
cv::Mat grid_to_mat(const GridRGB& grid)
{
	uint8_t* __restrict r = grid.r.data();
	uint8_t* __restrict g = grid.g.data();
	uint8_t* __restrict b = grid.b.data();
	size_t n = grid.r.size();

	cv::Mat mat(img.height, img.width, CV_8UC3);
	for (int y = 0; y < img.height; y++) {
		for (int x = 0; x < img.width; x++) {
			int idx = y * img.width + x;
			mat.at<cv::Vec3b>(y, x)[0] = b[idx];
			mat.at<cv::Vec3b>(y, x)[1] = g[idx];
			mat.at<cv::Vec3b>(y, x)[2] = r[idx];
		}
	}
	return mat;
}*/
#endif // GRIDSOA_HPP