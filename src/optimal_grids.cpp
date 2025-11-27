/**
 * this script will run through the main_func form main.cpp
 * and determine the optimal amount of grids, by running the script 
 * at an array amount of values
 * 
 */
#include <string.h>
#include <stdio.h>
#include "logger_chat.h"
#include <format>

extern long main_func(std::string output_path, int grids_w, int grids_h);

int main()
{
	Logger logger("optimal_grids.log");
	logger.log(INFO, "Starting optimal_grids.cpp");

	// alaxandra.jpg -> 4000 X 2252 (h x w)
	int grids_w[8] = {1, 1, 2, 5, 14, 7, 3, 10};
	int grids_h[8] = {1, 2, 1, 1, 25, 12, 5, 10};
	long main_times[8];
	long shortest = 0;
	size_t shortest_ind = 0;

	for (size_t i = 0; i < 8; i++)
	{
		std::string output_file = std::format("./assets/images/alaxandra_out{}.jpg", i);
		int grid_w = grids_w[i];
		int grid_h = grids_h[i];
		std::string start_clk = logger.clk_start_show();
		logger.log(INFO, "Testing index {} grids_w: {}, grids_h: {}\nStarting at {}", i, grid_w, grid_h, start_clk);
		main_times[i] = main_func(output_file, grid_w, grid_h);
	
		std::string end_clk = logger.clk_end_show();
		logger.log(INFO, "Finished at {}", end_clk);
		if ((shortest > main_times[i]) || (i == 0))
		{
			shortest = main_times[i];
			shortest_ind = i;
		}
	}

	logger.log(INFO, "Shortest process is index {}, with grids: w {}, h {}", shortest_ind, grids_w[shortest_ind], grids_h[shortest_ind]);

	return 0;
}