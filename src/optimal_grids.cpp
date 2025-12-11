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
#include <fstream>
#include <iostream>

extern long main_func(std::string output_path, int grids_w, int grids_h);

int main()
{
	Logger logger("optimal_grids.log");
	logger.log(INFO, "Starting optimal_grids.cpp");

	// alaxandra.jpg -> 4000 X 2252 (h x w)
	// dom_eiffel.jpg -> 1225 X 1225
	int grids_w[52] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 45, 50, 55, 60, 65, 70, 75, 80, 85, 90, 95, 100};
	int grids_h[52] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
	long main_times[52];
	long shortest = 0;
	size_t shortest_ind = 0;

	for (size_t i = 0; i < 52; i++)
	{
		std::string output_file = std::format("./assets/images/dom_eiffel_out{}.jpg", i);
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

	// saving to csv
	ofstream csv_file("optimal_out.csv");
	if (!csv_file.is_open())
	{
		std::cerr << "optimal_out.csv cannot open" << std::endl;
		return 1;
	}
	csv_file << "rows,columns,time\n";
	for (int i = 0; i < 52; i++)
	{
		csv_file << grids_w[i] << ','
			<< grids_h[i] << ','
			<< main_times[i] << "\n";
	}
	csv_file.close();

	return 0;
}