#include "altair/image_loader.hpp"

#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

namespace altair {

std::vector<std::uint8_t> loadImage(const std::string &path,
                                    std::size_t maxSize) {
  std::ifstream input(path, std::ios::binary);
  if (!input) {
    throw std::runtime_error("cannot open image: " + path);
  }

  std::vector<std::uint8_t> image{std::istreambuf_iterator<char>(input),
                                  std::istreambuf_iterator<char>()};

  if (image.empty()) {
    throw std::runtime_error("binary image is empty: " + path);
  }

  if (image.size() > maxSize) {
    throw std::runtime_error("image exceeds maximum supported size: " + path);
  }

  return image;
}

} // namespace altair
