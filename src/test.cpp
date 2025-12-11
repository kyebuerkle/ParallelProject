// create grids
auto grids = split_into_grids(rgb_img, grid_width, grid_height);

// merge immediately
ImageRGB merged = merge_grids(grids, rgb_img.width, rgb_img.height);

// compare pixel-wise
bool identical = true;
size_t total = size_t(rgb_img.width) * rgb_img.height;
for (size_t i = 0; i < total; ++i) {
    if (rgb_img.R[i] != merged.R[i] || rgb_img.G[i] != merged.G[i] || rgb_img.B[i] != merged.B[i]) {
        identical = false;
        std::cout << "Mismatch at index " << i << "\n";
        break;
    }
}
std::cout << "Split+Merge identical? " << (identical ? "YES" : "NO") << std::endl;
