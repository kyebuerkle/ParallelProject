/**	gridsoa.hpp
 * 	This script will convert from the ImageSoA struct to Grid SoA
 * 	TODO: convert straight from image into GridSoA
 * 
 * These grids can be used in parallel threads to process seperatly
 * 
 */

#ifndef GRIDSOA_HPP
#define GRIDSOA_HPP

#include <opencv2/opencv.hpp>
#include "imagesoa.h"

struct GridRGB {
	std::vector<uint8_t> r, g, b;
	int width;
	int height;
	int x_offset;
	int y_offset;
	};

std::vector<GridRGB> split_into_grids(const ImageRGB& img, int grid_w, int grid_h)
{
	std::vector<GridRGB> grids;

	for (int ty = 0; ty < img.height; ty += grid_h)
	{
		for (int tx = 0; tx < img.width; tx += grid_w)
		{
			int tw = std::min(grid_w, img.width  - tx);
			int th = std::min(grid_h, img.height - ty);

			GridRGB grid;
			grid.width  = tw;
			grid.height = th;
			grid.x_offset = tx;
			grid.y_offset = ty;

			grid.r.reserve(tw * th);
			grid.g.reserve(tw * th);
			grid.b.reserve(tw * th);

			// copy from original SoA
			for (int y = 0; y < th; ++y)
			{
				size_t src_row_start = (size_t(img.width) * (ty + y)) + tx;
				size_t count = size_t(tw);

				grid.r.insert(grid.r.end(), img.R.begin() + src_row_start, img.R.begin() + src_row_start + count);
				grid.g.insert(grid.g.end(), img.G.begin() + src_row_start, img.G.begin() + src_row_start + count);
				grid.b.insert(grid.b.end(), img.B.begin() + src_row_start, img.B.begin() + src_row_start + count);
			}

			grids.push_back(std::move(grid));
		}
	}
return grids;
}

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
			size_t dst_start = (size_t(full_w) * (g.y_offset + y)) + g.x_offset;
			size_t src_start = size_t(y * g.width);
			size_t count = size_t(g.width);

			std::copy_n(g.r.begin() + src_start, count, img.R.begin() + dst_start);
			std::copy_n(g.g.begin() + src_start, count, img.G.begin() + dst_start);
			std::copy_n(g.b.begin() + src_start, count, img.B.begin() + dst_start);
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