#ifndef IMAGESOA_H
#define IMAGESOA_H

#include <opencv2/opencv.hpp>
#include <immintrin.h>
#include "logger_chat.h"

/**
 * ImageSoA - Image Structure of Arrays
 * @R: red vector of pixels
 * @G: green vector of pixels
 * @B: blue vector of pixels
 * @width: width, in pixels, of the image
 * @height: height, in pixels, of the image
 */
struct ImageSoA {
	std::vector<uint8_t> R, G, B;
	int width, height;
};

/**
 * to_soa_avx - Uses AVX SIMD opperations to generate an ImageSoA
 * 				from a cv::Mat image file
 * @img: cv::Mat image reference
 * 
 * @return: ImageSoA with RGB, width and height
 */
ImageSoA to_soa_avx(const cv::Mat& img, Logger* logger = nullptr);

/**
 * to_mat_avx - Uses AVX SIMD opperations to convert from ImageSoA
 * 				back to a cv::Mat file for saving
 * @soa: ImageSoA reference
 * 
 * @return: cv::Mat object
 */
cv::Mat to_mat_avx(const ImageSoA& soa, Logger* logger = nullptr);

/**
 * to_soa_scalar & to_mat_scalar - These are the same as teh _avx versions, 
 * 									However, they are scalar apperations not
 * 									SIMD
 * 
 * I couldn't get the SIMD to work properly and it didn't even make the opperations
 * faster, so just use these _scalar methods for now
 */
ImageSoA to_soa_scalar(const cv::Mat& img, Logger* logger);
cv::Mat to_mat_scalar(const ImageSoA& soa, Logger* logger);

#endif // IMAGESOA_H