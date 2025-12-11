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
//  This function runs in parallel threads with different input grids
void process_grids(GridRGB& grid)
{
    const int W  = grid.width;
    const int H  = grid.height;
    const int PW = grid.padded_w;   // W + 2*HALO
    const int PH = grid.padded_h;   // H + 2*HALO

    uint8_t* __restrict R = grid.r.data();
    uint8_t* __restrict G = grid.g.data();
    uint8_t* __restrict B = grid.b.data();

    // ------------------------------------------------------------
    // 1. Gray conversion (write into padded buffer)
    // ------------------------------------------------------------
    std::vector<uint8_t> gray(PW * PH);

    for (int y = 0; y < PH; ++y)
    {
        size_t row = size_t(y) * PW;
        for (int x = 0; x < PW; ++x)
        {
            size_t i = row + x;
            gray[i] = uint8_t(
                0.299f * R[i] +
                0.587f * G[i] +
                0.114f * B[i]
            );
        }
    }

    // Wrap padded gray buffer into cv::Mat
    cv::Mat mGray(PH, PW, CV_8UC1, gray.data());
    assert(mGray.isContinuous());

    // ------------------------------------------------------------
    // 2. Gaussian blur (still padded)
    // ------------------------------------------------------------
    cv::Mat blurred;
    cv::GaussianBlur(mGray, blurred, cv::Size(5,5), 1.0, 1.0);
    assert(blurred.isContinuous());

    // ------------------------------------------------------------
    // 3. Sobel gradients
    // ------------------------------------------------------------
    cv::Mat gx, gy;
    cv::Sobel(blurred, gx, CV_32F, 1, 0, 3);
    cv::Sobel(blurred, gy, CV_32F, 0, 1, 3);
    assert(gx.isContinuous() && gy.isContinuous());

    float* Gx = gx.ptr<float>(0);
    float* Gy = gy.ptr<float>(0);

    // ------------------------------------------------------------
    // 4. Gradient magnitude + direction quantization
    // ------------------------------------------------------------
    std::vector<float> mag(PW * PH);
    std::vector<uint8_t> dir(PW * PH);

    for (int i = 0; i < PW * PH; ++i)
    {
        float dx = Gx[i];
        float dy = Gy[i];
        mag[i] = std::sqrt(dx*dx + dy*dy);

        // quantize without atan2
        uint8_t d;
        dx = std::abs(dx);
        dy = std::abs(dy);

        if (dy <= 0.4142f * dx)         d = 0;    // 0°
        else if (dy >= 2.4142f * dx)    d = 90;   // 90°
        else if ((Gx[i] > 0 && Gy[i] > 0) || (Gx[i] < 0 && Gy[i] < 0))
            d = 45;
        else
            d = 135;

        dir[i] = d;
    }

    // ------------------------------------------------------------
    // 5. Non-maximum suppression (still padded)
    // ------------------------------------------------------------
    std::vector<uint8_t> nms(PW * PH, 0);

    auto at = [&](int yy, int xx) -> float {
        return mag[size_t(yy) * PW + xx];
    };

    for (int y = 1; y < PH - 1; ++y)
    {
        for (int x = 1; x < PW - 1; ++x)
        {
            size_t i = size_t(y) * PW + x;
            float m = mag[i];
            uint8_t d = dir[i];

            float m1, m2;

            if (d == 0)
            { m1 = at(y, x - 1); m2 = at(y, x + 1); }
            else if (d == 45)
            { m1 = at(y - 1, x + 1); m2 = at(y + 1, x - 1); }
            else if (d == 90)
            { m1 = at(y - 1, x); m2 = at(y + 1, x); }
            else // 135
            { m1 = at(y - 1, x - 1); m2 = at(y + 1, x + 1); }

            nms[i] = (m >= m1 && m >= m2) ? uint8_t(m) : 0;
        }
    }

    // ------------------------------------------------------------
    // 6. Double-threshold + hysteresis
    // ------------------------------------------------------------
    const uint8_t HIGH = 50;
    const uint8_t LOW  = 20;

    std::vector<uint8_t> edge(PW * PH, 0);

    // first pass: thresholding
    for (int i = 0; i < PW * PH; ++i)
    {
        uint8_t v = nms[i];
        edge[i] = (v >= HIGH ? 255 : (v >= LOW ? 128 : 0));
    }

    // hysteresis: floodfill weak edges connected to strong edges
    bool changed = true;
    while (changed)
    {
        changed = false;
        for (int y = 1; y < PH - 1; ++y)
        {
            for (int x = 1; x < PW - 1; ++x)
            {
                size_t i = size_t(y) * PW + x;
                if (edge[i] == 128)  // weak
                {
                    if (edge[i - PW] == 255 || edge[i + PW] == 255 ||
                        edge[i - 1]  == 255 || edge[i + 1]  == 255 ||
                        edge[i - PW - 1] == 255 || edge[i - PW + 1] == 255 ||
                        edge[i + PW - 1] == 255 || edge[i + PW + 1] == 255)
                    {
                        edge[i] = 255;
                        changed = true;
                    }
                }
            }
        }
    }

    // remaining weak edges become 0
    for (int i = 0; i < PW * PH; ++i)
        if (edge[i] == 128)
            edge[i] = 0;

    // ------------------------------------------------------------
    // 7. Write ONLY interior (no halo) back into grid
    // ------------------------------------------------------------
    for (int y = 0; y < H; ++y)
    {
        size_t dst_row = size_t((y + HALO) * PW + HALO);
        size_t out_row = size_t((y + HALO) * PW + HALO);

        for (int x = 0; x < W; ++x)
        {
            uint8_t v = edge[out_row + x];
            R[out_row + x] = v;
            G[out_row + x] = v;
            B[out_row + x] = v;
        }
    }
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
        std::cout << "Unable to read image at path: " << IMAGE_PATH << std::endl;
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
        for (int i = 0; i < (int)grids.size(); ++i)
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
        std::cout << "Unable to convert to cv::Mat" << std::endl;
        return remove_main(logger, 1);
    }

    bool ret = cv::imwrite(output_path, new_img);
    if (ret == false)
    {
        logger.log(ERROR, "Unable to write image at path: {}", output_path);
        std::cout << "Unable to write image at path: " << output_path << std::endl;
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
