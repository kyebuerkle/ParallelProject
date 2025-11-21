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
#define OUTPUT_PATH "./assets/images/alaxandra2.jpg"

int remove_main(Logger& logger, const int error_code = 0);

int main() 
{
	// cv is stuck using 1 thread so that I do the parallel processes
	cv::setNumThreads(1);
	int grids_w = 3;
	int grids_h = 3;
	// initializing logger and timer
	Logger logger("app.log");
	std::string clk_start_str = logger.clk_start_show();
	logger.log(INFO, "Application started at: {}", clk_start_str);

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

	// ----- Convert to Grids ------
	int grid_width = rgb_img.width / grids_w;
	int grid_height = rgb_img.height / grids_h;
	auto tiles = split_into_grids(rgb_img, grid_width, grid_height);

	// ----- Partition to threads ----------
	#pragma omp parallel for
	for (int i = 0; i < tiles.size(); ++i) 
	{
		struct GridRGB& t = tiles[i];
		for (size_t p = 0; p < t.r.size(); ++p) 
		{
			// inversion filter
			t.r[p] = 255 - t.r[p];
			t.g[p] = 255 - t.g[p];
			t.b[p] = 255 - t.b[p];
		}
	}

	// ------ Convert back to image -------
	struct ImageRGB rgb_img2 = merge_grids(tiles, rgb_img.width, rgb_img.height);

	logger.log(INFO, "Converting back to SoA");
	cv::Mat new_img = to_mat_scalar(rgb_img2, &logger);
	if (new_img.empty())
	{
		logger.log(ERROR, "Unable to convert back to cv::Mat");
		std::cout << "Unable to convert to cv::Mat" << endl;
		return remove_main(logger, 1);
	}

	bool ret = cv::imwrite(OUTPUT_PATH, new_img);
	if (ret == false)
	{
		logger.log(ERROR, "Unable to write image at path: {}", OUTPUT_PATH);
		std::cout << "Unable to write image at path: " << OUTPUT_PATH << endl;
		return remove_main(logger, 1);
	}

	return remove_main(logger);
}

int remove_main(Logger& logger, const int error_code)
{
	// Closing application
	const std::string clk_total_str = logger.clk_end_show();
	logger.log(INFO, "Application ended, total time: {}", clk_total_str);
	return 0;
}