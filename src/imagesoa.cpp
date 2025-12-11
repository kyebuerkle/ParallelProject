/**	imagesoa.cpp
 * 	This script holds the ImageRGB struct that contains the RGB, width and height values of an image
 * 
 * This is derived from ChatGPT
 */
#include <opencv2/opencv.hpp>
#include <immintrin.h>
#include "logger_chat.h"
#include "imagesoa.h"

ImageRGB to_soa_avx(const cv::Mat& img, Logger* logger)
{
	CV_Assert(img.type() == CV_8UC3); // making sure it is RGB values of image

	ImageRGB out;
	out.width = img.cols;
	out.height = img.rows;
	const size_t total = img.total();

	out.R.resize(total);
	out.G.resize(total);
	out.B.resize(total);

	const uint8_t* src = img.ptr<uint8_t>();
	uint8_t* dstR = out.R.data();
	uint8_t* dstG = out.G.data();
	uint8_t* dstB = out.B.data();

	const size_t pixels_per_iter = 8;
	const size_t step_bytes = pixels_per_iter * 3;

	if (logger != nullptr)
		logger->log(DEBUG, "Starting SIMD process in to_soa_avx");

	size_t i = 0;
	for (; i + pixels_per_iter <= total; i += pixels_per_iter)
	{
		// Load 48 bytes = 8 * 3 BGR pixels
		__m256i v0 = _mm256_loadu_si256((__m256i const*)(src));       // first 32 bytes
		__m128i rem = _mm_loadu_si128((__m128i const*)(src + 32));   // remaining 16 bytes

		__m256i v1 = _mm256_castsi128_si256(rem);                    // expand to 256-bit
		v1 = _mm256_permute4x64_epi64(v1, 0x00);                     // place in lower 16B

		// Interleave: now we have 48 bytes in [v0 | v1], we unpack to SoA

		// Shuffle masks
		const __m256i shufB = _mm256_setr_epi8(
			0,3,6,9,12,15,18,21, 24,0,0,0,0,0,0,0,
			0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0
		);
		const __m256i shufG = _mm256_setr_epi8(
			1,4,7,10,13,16,19,22, 25,0,0,0,0,0,0,0,
			0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0
		);
		const __m256i shufR = _mm256_setr_epi8(
			2,5,8,11,14,17,20,23, 26,0,0,0,0,0,0,0,
			0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0
		);

		// Select channels
		__m256i B = _mm256_shuffle_epi8(v0, shufB);
		__m256i G = _mm256_shuffle_epi8(v0, shufG);
		__m256i R = _mm256_shuffle_epi8(v0, shufR);

		// Write 8-byte results to SoA (only lowest 64 bits used)
		//*reinterpret_cast<uint64_t*>(dstB + i) = _mm256_cvtsi256_si64(B);
		//*reinterpret_cast<uint64_t*>(dstG + i) = _mm256_cvtsi256_si64(G);
		//*reinterpret_cast<uint64_t*>(dstR + i) = _mm256_cvtsi256_si64(R);

		// for some reason si64() doesn't exist, but 32 and 128 do??
		// this reads 128 bytes and then saves the bottom 64
		uint64_t b = _mm_cvtsi128_si64(_mm256_castsi256_si128(B));
		uint64_t g = _mm_cvtsi128_si64(_mm256_castsi256_si128(G));
		uint64_t r = _mm_cvtsi128_si64(_mm256_castsi256_si128(R));

		*reinterpret_cast<uint64_t*>(dstB + i) = b;
		*reinterpret_cast<uint64_t*>(dstG + i) = g;
		*reinterpret_cast<uint64_t*>(dstR + i) = r;

		src += step_bytes;
	}

	// Tail pixels (scalar)
	// TODO: this doesn't work well with cache line management, might have to edit
	for (; i < total; i++) {
		dstB[i] = src[0];
		dstG[i] = src[1];
		dstR[i] = src[2];
		src += 3;
	}

	return out;
}

cv::Mat to_mat_avx(const ImageRGB& soa, Logger* logger)
{
	//cv::Mat img(soa.height, soa.width, CV_8UC3, cv::Scalar(0));
	cv::Mat img = cv::Mat::zeros(soa.height, soa.width, CV_8UC3);
	uint8_t* dst = img.ptr<uint8_t>();

	const uint8_t* R = soa.R.data();
	const uint8_t* G = soa.G.data();
	const uint8_t* B = soa.B.data();
	const size_t total = soa.width * soa.height;

	size_t i = 0;
	const size_t step = 8;   // 8 pixels per SIMD iteration

	// Shuffle masks build BGR
	/*
	const __m256i shufR = _mm256_setr_epi8(
		0,9,18,27, 1,10,19,28, 2,11,20,29, 3,12,21,30,
		4,13,22,31, 5,14,23,0, 6,15,24,0, 7,16,25,0
	);
	const __m256i shufG = _mm256_setr_epi8(
		0,8,16,24, 1,9,17,25, 2,10,18,26, 3,11,19,27,
		4,12,20,28, 5,13,21,29, 6,14,22,30, 7,15,23,31
	);
	const __m256i shufB = shufG; // same pattern but applied to B register
	*/
	const __m256i shufB = _mm256_setr_epi8(
		0,3,6,9,12,15,18,21, 24,0,0,0,0,0,0,0,
		0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0
	);
	const __m256i shufG = _mm256_setr_epi8(
		1,4,7,10,13,16,19,22, 25,0,0,0,0,0,0,0,
		0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0
	);
	const __m256i shufR = _mm256_setr_epi8(
		2,5,8,11,14,17,20,23, 26,0,0,0,0,0,0,0,
		0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0
	);

	if (logger != nullptr)
		logger->log(DEBUG, "Starting SIMD opperation in to_mat_avx");

	for (; i + step <= total; i += step)
	{
		__m256i r = _mm256_loadu_si256((__m256i const*)(R + i));
		__m256i g = _mm256_loadu_si256((__m256i const*)(G + i));
		__m256i b = _mm256_loadu_si256((__m256i const*)(B + i));

		// rearrange bytes to R0,R1,... / G0,G1,... / B0,B1,...
		__m256i rr = _mm256_shuffle_epi8(r, shufR);
		__m256i gg = _mm256_shuffle_epi8(g, shufG);
		__m256i bb = _mm256_shuffle_epi8(b, shufB);

		// Combine channels: [B,G,R] triplets packed in one register
		__m256i br = _mm256_or_si256(bb, rr);
		__m256i bgr = _mm256_or_si256(br, gg);

		// Write 8 × BGR pixels = 24 bytes (only low 24B are meaningful)
		_mm256_storeu_si256((__m256i*)dst, bgr);
		dst += 24; // 8 pixels * 3 bytes
	}

	// scalar tail
	for (; i < total; i++) {
		*dst++ = B[i];
		*dst++ = G[i];
		*dst++ = R[i];
	}

	return img;
}

ImageRGB to_soa_scalar(const cv::Mat& img, Logger* logger)
{
	CV_Assert(img.type() == CV_8UC3); // ensure 8-bit, 3-channel image

    ImageRGB result;
    result.width  = img.cols;
    result.height = img.rows;

    size_t total = img.rows * img.cols;
    result.R.resize(total);
    result.G.resize(total);
    result.B.resize(total);

    const uint8_t* pixelPtr = img.ptr<uint8_t>(0);
    size_t idx = 0;

    for (int y = 0; y < img.rows; y++) {
        const uint8_t* row = img.ptr<uint8_t>(y);
        for (int x = 0; x < img.cols; x++, idx++) {
			// [b0, g0, r0, b1,, g1, r1, ...]
            result.B[idx] = row[x * 3 + 0]; // OpenCV stores BGR
            result.G[idx] = row[x * 3 + 1];
            result.R[idx] = row[x * 3 + 2];
        }
    }

    return result;
}

cv::Mat to_mat_scalar(const ImageRGB& soa, Logger* logger)
{
    cv::Mat img = cv::Mat::zeros(soa.height, soa.width, CV_8UC3);
    const int rows = img.rows, cols = img.cols;
    for (int r = 0; r < rows; ++r) {
        uint8_t* rowp = img.ptr<uint8_t>(r);
        for (int c = 0; c < cols; ++c) {
            size_t idx = static_cast<size_t>(r) * cols + c;
            rowp[c*3 + 0] = soa.B[idx];
            rowp[c*3 + 1] = soa.G[idx];
            rowp[c*3 + 2] = soa.R[idx];
        }
    }
    return img;
}