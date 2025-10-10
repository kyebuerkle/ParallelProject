#       Parallel Processing Project

This repo is for me to do my Parallel Processing Project for EELE 565

The project proposal is in the PDF: [Parallel_Process_Project](./assets/Parallel_Process_Project.pdf)

##      General Overview

The main point of this project is to create a parallel process for image processing. And easily have it accessible for Python and C++.
The final version of this project will be a C++ library with macros to Python. This library will take a an image, split it into grid sections determined by the user, and process each grid section in parallel.

For this project in particular, I will be utilizing OpenCV (and set the threads to 1) to perform simple image augmentations and edge detection. This process will run through each grid in parallel and share data of certain edge parameters that could help in with the edge detection algorithm. At the end of this project I will be experimentally determining what the ideal amount of grids (parallel threads) that should be used to optimize this process, and if it is even helpful or not to run more than one.

#       Version Info

Author: Kye Buerkle

Start Date: 08-10-2025
Last Update: 08-10-2025

Version: v 0.01

##      Notes

08-10-2025 Kye Buerkle
Just created the repo and README.md, uploaded the pdf, and started configuring the first Make files.

Currently just trying to organize. The project proposal is due this Friday 10/10, and the proposal presentation is due next week sometime. 

I'd like to get this repo set up, maybe with some basic logging features (must save to files for EACH and EVERY thread, so I can't use the normal command line stuff). And a framework set up to add files easily.

The first step after organizing is making a simple 1 thread test with a simple algorithm. Must be able to read .png files and it must get simple data to share (like black and white image or something).