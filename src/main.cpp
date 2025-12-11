/* Kye Buerkle, 10/08/2025
    main.cpp

    Main program

	process_grids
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

// these were just used for testing
#define IMAGE_PATH "./assets/images/dom_eiffel.jpg"
#define OUTPUT_PATH "./assets/images/dom_eiffel2.jpg"

// clean up function, prototype
long remove_main(Logger& logger, const int error_code = 0);

// process_grids
//	This function runs in parallel threads with different input grids
void process_grids(GridRGB& grid)
{
	// this tells the compiler that this vector is not used anywhere else
	// and it won't overlap with other vals, or read/writes
	uint8_t* __restrict r = grid.r.data();
	uint8_t* __restrict g = grid.g.data();
	uint8_t* __restrict b = grid.b.data();
	size_t n = grid.r.size();
	int width = grid.width;
	int height = grid.height;

	// checking if my vecotrs are the right size (core dumped)
	const size_t expected = (size_t)width * height;
	if (grid.r.size() != expected ||
		grid.g.size() != expected ||
		grid.b.size() != expected) 
	{
		std::cerr << "Fatal: grid buffer size wrong\n";
		std::abort(); // better than silent corruption
	}

	// allocating memory, and restricting it for single thread use
	// using Mat to store values
	cv::Mat gray(height, width, CV_8UC1);
	uint8_t* __restrict gy = gray.data;

	// RGB → Gray
	for (size_t i = 0; i < n; ++i)
		gy[i] = uint8_t(0.299f * r[i] + 0.587f * g[i] + 0.114f * b[i]);

    // -------------------------------------------------------------
    // STEP 1: RGB → GRAYSCALE
    // -------------------------------------------------------------
    for (size_t i = 0; i < n; ++i)
        gy[i] = uint8_t(0.299f * r[i] + 0.587f * g[i] + 0.114f * b[i]);

    // -------------------------------------------------------------
    // STEP 2: NOISE REDUCTION (Gaussian Blur)
    // -------------------------------------------------------------
    cv::Mat blurred(height, width, CV_8UC1);

    // 5x5 Gaussian kernel (standard canny choice)
    const float G[5][5] =
    {
        { 2,  4,  5,  4, 2 },
        { 4,  9, 12,  9, 4 },
        { 5, 12, 15, 12, 5 },
        { 4,  9, 12,  9, 4 },
        { 2,  4,  5,  4, 2 }
    };
    const float Gsum = 159.0f; // sum of kernel

    for (int y = 2; y < height - 2; ++y)
    {
        for (int x = 2; x < width - 2; ++x)
        {
            float acc = 0.0f;
            for (int ky = -2; ky <= 2; ++ky)
                for (int kx = -2; kx <= 2; ++kx)
                    acc += gy[(y + ky) * width + (x + kx)] * G[ky + 2][kx + 2];

            blurred.at<uint8_t>(y, x) = uint8_t(acc / Gsum);
        }
    }

    // -------------------------------------------------------------
    // STEP 3: SOBEL GRADIENTS (Intensity + Direction)
    // -------------------------------------------------------------
    cv::Mat Gx(height, width, CV_32F);
    cv::Mat Gy(height, width, CV_32F);
    cv::Mat magnitude(height, width, CV_32F);
    cv::Mat angle(height, width, CV_32F);

    const int sx[3][3] =
    {
        { -1, 0, 1 },
        { -2, 0, 2 },
        { -1, 0, 1 }
    };

    const int sy[3][3] =
    {
        { -1,-2,-1 },
        {  0, 0, 0 },
        {  1, 2, 1 }
    };

    for (int y = 1; y < height - 1; ++y)
    {
        for (int x = 1; x < width - 1; ++x)
        {
            float gx = 0, gy_ = 0;

            for (int ky = -1; ky <= 1; ++ky)
                for (int kx = -1; kx <= 1; ++kx)
                {
                    float v = blurred.at<uint8_t>(y + ky, x + kx);
                    gx += v * sx[ky + 1][kx + 1];
                    gy_ += v * sy[ky + 1][kx + 1];
                }

            Gx.at<float>(y, x) = gx;
            Gy.at<float>(y, x) = gy_;

			// this is a long opperation, so i will use approximate
            //float mag = std::sqrt(gx * gx + gy_ * gy_);
			float ax = std::fabs(gx);
			float ay = std::fabs(gy_);
            magnitude.at<float>(y, x) = ax + ay;

			// this is a long operation, so I won't use it
            //float ang = std::atan2(gy_, gx) * 180.0 / CV_PI;
            //if (ang < 0) ang += 180; // [0,180)

			// Returns one of:
			//   0, 45, 90, 135, 180, -45, -90, -135
			float ang;
			// dominant horizontally
			if (ay <= 0.4142f * ax)    // tan(22.5°)
			{
				ang = gx >= 0 ? 0 : 180;
			}
			// dominant vertically
			else if (ax <= 0.4142f * ay)
			{
				ang = gy_ >= 0 ? 90 : -90;
			}
			// diagonal group
			else
			{
				if (gx >= 0 && gy_ >= 0)  ang = 45;
				if (gx <  0 && gy_ >= 0)  ang = 135;
				if (gx <  0 && gy_ <  0)  ang = -135;
				else ang = -45;
			}

            angle.at<float>(y, x) = ang;
        }
    }

    // -------------------------------------------------------------
    // STEP 4: NON-MAXIMUM SUPPRESSION (thin the edges)
    // -------------------------------------------------------------
    cv::Mat nms(height, width, CV_32F, cv::Scalar(0));

    for (int y = 1; y < height - 1; ++y)
    {
        for (int x = 1; x < width - 1; ++x)
        {
            float ang = angle.at<float>(y, x);
            float mag = magnitude.at<float>(y, x);

            float q = 0, r2 = 0;

            // Quantize direction to 0°, 45°, 90°, 135°
            if ((ang >= 0 && ang < 22.5) || (ang >= 157.5 && ang < 180))
            {   // 0° → compare left/right
                q = magnitude.at<float>(y, x + 1);
                r2 = magnitude.at<float>(y, x - 1);
            }
            else if (ang >= 22.5 && ang < 67.5)
            {   // 45° → compare diagonals
                q = magnitude.at<float>(y + 1, x - 1);
                r2 = magnitude.at<float>(y - 1, x + 1);
            }
            else if (ang >= 67.5 && ang < 112.5)
            {   // 90° → compare up/down
                q = magnitude.at<float>(y + 1, x);
                r2 = magnitude.at<float>(y - 1, x);
            }
            else if (ang >= 112.5 && ang < 157.5)
            {   // 135° → other diagonal
                q = magnitude.at<float>(y - 1, x - 1);
                r2 = magnitude.at<float>(y + 1, x + 1);
            }

            // keep only if strict maximum
            if (mag >= q && mag >= r2)
                nms.at<float>(y, x) = mag;
            else
                nms.at<float>(y, x) = 0;
        }
    }

    // -------------------------------------------------------------
    // STEP 5: DOUBLE THRESHOLD (low/high)
    // -------------------------------------------------------------
    const float highThresh = 50.0f;
    const float lowThresh  = 20.0f;

    cv::Mat edges(height, width, CV_8UC1, cv::Scalar(0));

    const uint8_t STRONG = 255;
    const uint8_t WEAK   = 50;

    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; ++x)
        {
            float v = nms.at<float>(y, x);

            if (v >= highThresh)      edges.at<uint8_t>(y, x) = STRONG;
            else if (v >= lowThresh) edges.at<uint8_t>(y, x) = WEAK;
            else                     edges.at<uint8_t>(y, x) = 0;
        }
    }

    // -------------------------------------------------------------
    // STEP 6: HYSTERESIS (connect weak edges)
	// This processes uses the angle that was calculated, which takes a long time to process
    // -------------------------------------------------------------
    /*
	bool changed = true;
    while (changed)
    {
        changed = false;

        for (int y = 1; y < height - 1; ++y)
        {
            for (int x = 1; x < width - 1; ++x)
            {
                if (edges.at<uint8_t>(y, x) == WEAK)
                {
                    bool strongNearby = false;

                    for (int ky = -1; ky <= 1; ++ky)
                        for (int kx = -1; kx <= 1; ++kx)
                            if (edges.at<uint8_t>(y + ky, x + kx) == STRONG)
                                strongNearby = true;

                    if (strongNearby)
                    {
                        edges.at<uint8_t>(y, x) = STRONG;
                        changed = true;
                    }
                    else
                    {
                        edges.at<uint8_t>(y, x) = 0;
                    }
                }
            }
        }
    }
		*/

	// -------------------------------------------------------------
    // FINAL STEP: Write edges back into RGB grid
    // -------------------------------------------------------------
	const uint8_t* __restrict ed = edges.data;
	for (size_t i = 0; i < n; ++i) 
	{
		uint8_t v = ed[i];
		r[i] = v;
		g[i] = v;
		b[i] = v;
	}

	/*
	// marking the edges of each grid (purple)
	size_t idx = 0;
	for (size_t h = 0; h < height; ++h)
	{
		for (size_t w = 0; w < width; ++w, ++idx)
		{
			if (h >= height-2 || h <= 2)
			{
				r[idx] = 255;
				b[idx] = 255;
			}
			if (w >= width-2 || w <= 2)
			{
				r[idx] = 255;
				b[idx] = 255;
			}
		}
	}
		*/
}

// This is the main function, however as i developed I wanted to run it multiple times
// the long return is so that I can compare the time values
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