/* Kye Buerkle, 10/08/2025
    main.cpp

    Main program
*/

#include <stdio.h>
#include <cstdlib>
#include <ctime>
#include <string>
#include <opencv2/opencv.hpp>
#include <omp.h>
#include "logger_chat.h"
#include "imagesoa.h"
#include "gridsoa.hpp"

#define IMAGE_PATH "./assets/images/alexandra.jpg"
#define OUTPUT_PATH "./assets/images/alaxandra4.jpg"

long remove_main(Logger& logger, const int error_code = 0);
void process_grids(GridRGB& grid)
{
	// this tells the compiler that this vector is not used anywhere else
	// and it won't overlap with other vals, or read/writes
	uint8_t* __restrict r = grid.r.data();
	uint8_t* __restrict g = grid.g.data();
	uint8_t* __restrict b = grid.b.data();
	size_t n = grid.r.size();
	int* __restrict width = &grid.width;
	int* __restrict height = &grid.height;

	cv::Mat gray(*height, *width, CV_8UC1);

	for (int y = 0; y < *height; ++y) {
		for (int x = 0; x < *width; ++x) {
			int ind = y * *width + x;

			gray.at<uint8_t>(y, x) = uint8_t(0.299f * r[ind] + 0.587f * g[ind] + 0.114f * b[ind]);
		}
	}

	cv::Mat canny(*height, *width, CV_8UC3);
	cv::Canny(gray, canny, 50, 150, 3);

	// convert back to grid
	size_t idx = 0;
	for (int y = 0; y < *height; y++) {
        const uint8_t* row = canny.ptr<uint8_t>(y);
        for (int x = 0; x < *width; x++, idx++) {
			// [b0, g0, r0, b1,, g1, r1, ...]
            b[idx] = row[x];
            g[idx] = row[x];
            r[idx] = row[x];

			if (y >= *height-2 || y <= 2)
			{
				r[idx] = 255;
				b[idx] = 255;
			}
			if (x >= *width-2 || x <= 2)
			{
				r[idx] = 255;
				b[idx] = 255;
			}
        }
    }
}

long main_func(std::string output_path, int grids_w = 10, int grids_h = 15) 
{
	// cv is stuck using 1 thread so that I do the parallel processes
	cv::setNumThreads(1);
	// initializing logger and timer
	Logger logger("app.log");

	// ------ Convert to SOA
	cv::Mat raw_img = imread(IMAGE_PATH, cv::IMREAD_COLOR);
	if (raw_img.empty())
	{
		logger.log(ERROR, "Unable to read image at path: {}", IMAGE_PATH);
		std::cout << "Unable to read image at path: " << IMAGE_PATH << endl;
		return remove_main(logger, 1);
	}
	logger.log(DEBUG, "Read image at path: {}", IMAGE_PATH);
	logger.log(INFO, "Converting to SoA");
	struct ImageRGB rgb_img;
	rgb_img = to_soa_scalar(raw_img, &logger);
	logger.log(DEBUG, "Image height {}, width {}", rgb_img.height, rgb_img.width);

	std::string clk_start_str = logger.clk_start_show();
	logger.log(INFO, "Process started at: {}", clk_start_str);
	// ----- Convert to Grids ------
	int grid_width = rgb_img.width / grids_w;
	int grid_height = rgb_img.height / grids_h;
	auto grids = split_into_grids(rgb_img, grid_width, grid_height);
	logger.log(DEBUG, "Grid height {}, width {}", grid_height, grid_width);

	// ----- Partition to threads ----------
	#pragma omp parallel
	{
		#pragma omp for schedule(static)
		for (int i = 0; i < grids.size(); ++i) 
		{
			process_grids(grids[i]);
		}
	}

	// ------ Convert back to image -------
	struct ImageRGB rgb_img2 = merge_grids(grids, rgb_img.width, rgb_img.height);

	logger.log(INFO, "Converting back to SoA");
	cv::Mat new_img = to_mat_scalar(rgb_img2, &logger);
	if (new_img.empty())
	{
		logger.log(ERROR, "Unable to convert back to cv::Mat");
		std::cout << "Unable to convert to cv::Mat" << endl;
		return remove_main(logger, 1);
	}

	bool ret = cv::imwrite(output_path, new_img);
	if (ret == false)
	{
		logger.log(ERROR, "Unable to write image at path: {}", output_path);
		std::cout << "Unable to write image at path: " << output_path << endl;
		return remove_main(logger, 1);
	}

	return remove_main(logger);
}

long remove_main(Logger& logger, const int error_code)
{
	// Closing application
	const std::string clk_total_str = logger.clk_end_show();
	const std::string clk_now_str = logger.clk_now_show();
	logger.log(INFO, "Application ended, process time: {}, total time: {}", clk_total_str, clk_now_str);
	const long process_time = (long)(logger.clk_end - logger.clk_start);
	if (error_code == 0)
		return process_time;
	else
		return (long)error_code;
}

int main2()
{
	long temp = main_func(OUTPUT_PATH);
	if (temp == 1)
		return 1;
	else
		return 0;
}