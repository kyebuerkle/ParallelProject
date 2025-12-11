/**
 * This script runs the process on a single thread, without paralizing
 */

#include <stdio.h>
#include <cstdlib>
#include <ctime>
#include <string>
#include <opencv2/opencv.hpp>
#include "logger_chat.h"
#include "imagesoa.h"

#define IMAGE_PATH "./assets/images/alexandra.jpg"
#define OUTPUT_PATH "./assets/images/alaxandra3.jpg"

int remove_main(Logger& logger, const int error_code = 0);

int main() 
{
	// cv is stuck using 1 thread so that I do the parallel processes
	cv::setNumThreads(1);
	int grids_w = 3;
	int grids_h = 3;
	// initializing logger and timer
	Logger logger("app_s.log");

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

	// ----- main script ----------
	for (size_t p = 0; p < rgb_img.R.size(); ++p)
	{
		// inversion filter
		rgb_img.R[p] = 255 - rgb_img.R[p];
		rgb_img.G[p] = 255 - rgb_img.G[p];
		rgb_img.B[p] = 255 - rgb_img.B[p];
	}

	// ------ Convert back to image -------
	logger.log(INFO, "Converting back to SoA");
	cv::Mat new_img = to_mat_scalar(rgb_img, &logger);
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
	const std::string clk_now_str = logger.clk_now_show();
	logger.log(INFO, "Application ended, process time: {}, total time: {}", clk_total_str, clk_now_str);
	return 0;
}